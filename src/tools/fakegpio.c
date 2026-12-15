/*
 * fakegpio: a stand-in for the Pi's rpi_gpio resource manager, for QEMU.
 * Serves /dev/gpio/msg with the same _IO_MSG protocol (SET_SELECT, WRITE)
 * and /dev/gpio/state, a read-only text line "gpio16=1 gpio20=0 ..." listing
 * every pin configured as an output. The harness reads /dev/gpio/state to
 * check that the LED really lights during a warning, independently of warnd.
 * Test equipment only; never part of the Pi image.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/iomsg.h>
#include <sys/iomgr.h>
#include <sys/neutrino.h>

#define GPIO_MGRID      (_IOMGR_PRIVATE_BASE + 35)
#define GPIO_SET_SELECT 0
#define GPIO_WRITE      2
#define NPINS 28

struct gpio_msg { struct _io_msg hdr; unsigned gpio; unsigned value; };

static int is_out[NPINS], level[NPINS], verbose;
static iofunc_attr_t a_msg, a_state;

static int io_msg(resmgr_context_t *ctp, io_msg_t *msg, RESMGR_OCB_T *ocb)
{
    (void)ocb;
    struct gpio_msg m;
    if (ctp->info.msglen < (ssize_t)sizeof m) return EINVAL;
    if (MsgRead(ctp->rcvid, &m, sizeof m, 0) != (ssize_t)sizeof m) return EIO;
    (void)msg;
    if (m.hdr.mgrid != GPIO_MGRID || m.gpio >= NPINS) return EINVAL;
    switch (m.hdr.subtype) {
    case GPIO_SET_SELECT: is_out[m.gpio] = (m.value == 1); break;
    case GPIO_WRITE:
        if (!is_out[m.gpio]) return EINVAL;
        if (level[m.gpio] != (int)(m.value != 0)) {
            level[m.gpio] = (m.value != 0);
            if (verbose) { printf("fakegpio: gpio%u=%d\n", m.gpio, level[m.gpio]); fflush(stdout); }
        }
        break;
    default: return ENOSYS;
    }
    MsgReply(ctp->rcvid, EOK, NULL, 0);
    return _RESMGR_NOREPLY;
}

static int io_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int st = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (st != EOK) return st;
    if (ocb->attr != &a_state) return EBADF;
    char buf[NPINS * 12 + 2];
    size_t n = 0;
    for (int i = 0; i < NPINS; i++)
        if (is_out[i]) n += (size_t)snprintf(buf + n, sizeof buf - n, "%sgpio%d=%d", n ? " " : "", i, level[i]);
    n += (size_t)snprintf(buf + n, sizeof buf - n, "\n");
    off_t off = ocb->offset;
    size_t left = off < (off_t)n ? n - (size_t)off : 0;
    size_t give = left < (size_t)msg->i.nbytes ? left : (size_t)msg->i.nbytes;
    ocb->offset += (off_t)give;
    _IO_SET_READ_NBYTES(ctp, give);
    return _RESMGR_PTR(ctp, buf + off, give);
}

int main(int argc, char **argv)
{
    verbose = (argc > 1 && !strcmp(argv[1], "-v"));
    dispatch_t *dpp = dispatch_create();
    static resmgr_connect_funcs_t cf;
    static resmgr_io_funcs_t iof;
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &cf, _RESMGR_IO_NFUNCS, &iof);
    iof.msg = io_msg;
    iof.read = io_read;
    iofunc_attr_init(&a_msg, S_IFCHR | 0666, NULL, NULL);
    iofunc_attr_init(&a_state, S_IFCHR | 0444, NULL, NULL);
    if (resmgr_attach(dpp, NULL, "/dev/gpio/msg", _FTYPE_ANY, 0, &cf, &iof, &a_msg) == -1 ||
        resmgr_attach(dpp, NULL, "/dev/gpio/state", _FTYPE_ANY, 0, &cf, &iof, &a_state) == -1) {
        perror("fakegpio: resmgr_attach");
        return 1;
    }
    printf("fakegpio: serving /dev/gpio/msg and /dev/gpio/state\n");
    fflush(stdout);
    dispatch_context_t *ctp = dispatch_context_alloc(dpp);
    for (;;) {
        if (!(ctp = dispatch_block(ctp))) return 1;
        dispatch_handler(ctp);
    }
}
