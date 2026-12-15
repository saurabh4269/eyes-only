/*
 * camd: mock camera driver (type cam_t). Owns the only path to camera frames.
 *
 *   /dev/dms/cam0    read() -> one struct dms_frame_hdr + DMS_W*DMS_H grey pixels.
 *                    Policy: only vision_t may connect (and holds dms_cam:frames).
 *   /dev/dms/camctl  write("scene <open|closed|drowsy|away|noface|cover|glare>")
 *                    write("fault <none|freeze|stall|unplug>")
 *                    Stands in for the physical world (the driver's face, the
 *                    ribbon cable). Policy: only scene_t (the test harness).
 *
 * Frames move by MsgReply copy into the reader's buffer: no shared memory,
 * nothing named in /dev/shmem, nothing logged.
 *
 * On the Raspberry Pi 5 the same interface is served by camd with a real-sensor
 * backend (see HARDWARE-BRINGUP.md); visiond does not change.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#define THREAD_POOL_PARAM_T dispatch_context_t
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include "../common/dms.h"
#include "../common/scene.h"
#include "../common/perm.h"
#include "../common/jail.h"
#include "cam_sensor.h"

enum fault { F_NONE, F_FREEZE, F_STALL, F_UNPLUG };
static const char *fault_names[] = { "none", "freeze", "stall", "unplug" };

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static volatile int g_kind = SC_OPEN;
static volatile int g_fault = F_NONE;
static struct scene_params g_params;
static uint32_t g_rng = 12345, g_seq;
static uint8_t g_last[DMS_FRAME_BYTES];
static int g_have_last;
static double g_t0;
static int g_sensor_unit = -1; /* -1: synthetic scene; else real camera unit (HAVE_CAMAPI) */

static iofunc_attr_t attr_cam, attr_ctl;
static secpol_permission_t *perm_frames, *perm_control;

static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static int cam_open(resmgr_context_t *ctp, io_open_t *msg, RESMGR_HANDLE_T *handle, void *extra)
{
    int is_ctl = (handle == &attr_ctl);
    int r = perm_check(&ctp->info, is_ctl ? perm_control : perm_frames);
    if (r != 0) {
        fprintf(stderr, "camd: open of %s refused by policy (pid %d)\n",
                is_ctl ? "camctl" : "cam0", ctp->info.pid);
        return r;
    }
    if (!is_ctl && (msg->connect.ioflag & _IO_FLAG_WR))
        return EACCES; /* frames are read-only */
    return iofunc_open_default(ctp, msg, handle, extra);
}

static int cam_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int st = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (st != EOK)
        return st;
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE)
        return ENOSYS;

    if (ocb->attr == &attr_ctl) { /* status text for camctl */
        char txt[96];
        int n = snprintf(txt, sizeof txt, "scene %s fault %s\n",
                         scene_kind_name(g_kind), fault_names[g_fault]);
        if (ocb->offset >= n) { _IO_SET_READ_NBYTES(ctp, 0); return _RESMGR_NPARTS(0); }
        int len = n - (int)ocb->offset;
        if ((size_t)len > msg->i.nbytes) len = (int)msg->i.nbytes;
        MsgReply(ctp->rcvid, len, txt + ocb->offset, len);
        ocb->offset += len;
        return _RESMGR_NOREPLY;
    }


    /* stall: the sensor stops delivering; reader stays blocked */
    while (g_fault == F_STALL)
        usleep(50 * 1000);
    if (g_fault == F_UNPLUG)
        return EIO;

    static __thread uint8_t buf[DMS_FRAME_BYTES];
    pthread_mutex_lock(&g_lock);
    if (g_fault == F_FREEZE && g_have_last) {
        memcpy(buf, g_last, sizeof buf); /* stuck sensor: same bytes, same seq */
    } else {
        struct dms_frame_hdr *h = (struct dms_frame_hdr *)buf;
        double t = now_s();
        h->magic = DMS_FRAME_MAGIC;
        h->w = DMS_W;
        h->h = DMS_H;
        h->flags = 0;
        if (g_sensor_unit >= 0) {
#ifdef HAVE_CAMAPI
            uint32_t seq;
            uint64_t tns;
            pthread_mutex_unlock(&g_lock); /* don't hold the lock while waiting for the sensor */
            int e = cam_sensor_get(buf + sizeof *h, &seq, &tns, g_seq, 1500);
            pthread_mutex_lock(&g_lock);
            if (e) { pthread_mutex_unlock(&g_lock); return e == ETIMEDOUT ? ETIMEDOUT : EIO; }
            g_seq = seq;
            h->seq = seq;
            h->t_ns = tns;
#endif
        } else {
            h->seq = ++g_seq;
            h->t_ns = (uint64_t)(t * 1e9);
            scene_render(buf + sizeof *h, DMS_W, DMS_H, g_kind, t - g_t0, h->seq, &g_params, &g_rng);
        }
        memcpy(g_last, buf, sizeof buf);
        g_have_last = 1;
    }
    pthread_mutex_unlock(&g_lock);
    size_t n = msg->i.nbytes < DMS_FRAME_BYTES ? msg->i.nbytes : DMS_FRAME_BYTES; /* short read = truncated frame */
    MsgReply(ctp->rcvid, (long)n, buf, n);
    return _RESMGR_NOREPLY;
}

static int cam_write(resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb)
{
    int st = iofunc_write_verify(ctp, msg, ocb, NULL);
    if (st != EOK)
        return st;
    if (ocb->attr != &attr_ctl)
        return EBADF;
    char cmd[64] = {0};
    size_t n = msg->i.nbytes < sizeof cmd - 1 ? msg->i.nbytes : sizeof cmd - 1;
    if (resmgr_msgget(ctp, cmd, n, sizeof msg->i) < 0)
        return errno;
    cmd[n] = 0;
    int ok = 0;
    if (strncmp(cmd, "scene ", 6) == 0) {
        int k = scene_kind_parse(cmd + 6);
        if (k >= 0) { g_kind = k; ok = 1; }
    } else if (strncmp(cmd, "fault ", 6) == 0) {
        for (int f = 0; f < 4; f++)
            if (strncmp(cmd + 6, fault_names[f], strlen(fault_names[f])) == 0) { g_fault = f; ok = 1; }
    }
    if (!ok)
        return EINVAL;
    printf("camd: world -> scene %s fault %s\n", scene_kind_name(g_kind), fault_names[g_fault]);
    fflush(stdout);
    _IO_SET_WRITE_NBYTES(ctp, msg->i.nbytes);
    return EOK;
}

/*
 * shm guard. A process jailed into DIR that calls shm_open("/x") gets the name
 * DIR/x in procnto's shared-memory namespace (/dev/shmem/DIR/x), where root
 * elsewhere could map it. secpol has no control over named shm, so occupy the
 * prefix itself: an empty, mode-0 object owned by root named DIR. Every name
 * below it then fails (EACCES), "../" included. Created while camd is still
 * root and unjailed, i.e. before visiond exists. A root process outside the
 * jail can still remove it (see ARCHITECTURE.md section 4).
 * Returns 0 if the guard is in place.
 */
static int shm_guard(const char *dir)
{
    int m = shm_open(dir, O_RDONLY | O_CREAT | O_EXCL, 0);
    if (m < 0 && errno == EEXIST) m = shm_open(dir, O_RDONLY, 0); /* restart: ours from last time? */
    if (m < 0) { fprintf(stderr, "camd: shm guard %s: %s\n", dir, strerror(errno)); return -1; }
    struct stat st;
    int ok = fstat(m, &st) == 0 && st.st_size == 0 && st.st_uid == 0 && (st.st_mode & 0777) == 0;
    close(m);
    if (!ok) fprintf(stderr, "camd: shm guard %s exists but is not ours (size/owner/mode)\n", dir);
    return ok ? 0 : -1;
}

int main(int argc, char **argv)
{
    int threads = 4, drop_uid = -1, drop_gid = -1;
    const char *jail = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-r") && i + 1 < argc) { jail = argv[++i]; continue; }
        if (!strcmp(argv[i], "-U") && i + 1 < argc) { sscanf(argv[++i], "%d:%d", &drop_uid, &drop_gid); continue; }
        if (!strcmp(argv[i], "-s") && i + 1 < argc) g_kind = scene_kind_parse(argv[++i]);
        else if (!strcmp(argv[i], "-R") && i + 1 < argc) g_rng = (uint32_t)strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "-c") && i + 1 < argc) { /* -c sensor:3  real camera unit 3 */
            const char *c = argv[++i];
            if (!strncmp(c, "sensor:", 7)) g_sensor_unit = atoi(c + 7);
        }
    }
    if (g_kind < 0) g_kind = SC_OPEN;
    scene_default_params(&g_params);
    g_t0 = now_s();

    if (g_sensor_unit >= 0) {
#ifdef HAVE_CAMAPI
        if (cam_sensor_start(g_sensor_unit) != 0) return 1; /* slm restarts us; visiond says UNAVAILABLE */
#else
        fprintf(stderr, "camd: built without the camera library (make CAMAPI=1)\n");
        return 1;
#endif
    }
    perm_frames = perm_get("dms_cam", "frames");
    perm_control = perm_get("dms_cam", "control");

    dispatch_t *dpp = dispatch_create();
    if (!dpp) { perror("camd: dispatch_create"); return 1; }
    static resmgr_connect_funcs_t cf;
    static resmgr_io_funcs_t iof;
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &cf, _RESMGR_IO_NFUNCS, &iof);
    cf.open = cam_open;
    iof.read = cam_read;
    iof.write = cam_write;
    /* POSIX layer: owner camd(101); vision group (102) may read frames; root group may drive the mock world.
       Root ignores all of this without a policy - which is the point of the policy. */
    iofunc_attr_init(&attr_cam, S_IFCHR | 0440, NULL, NULL);
    attr_cam.uid = 101; attr_cam.gid = 102;
    iofunc_attr_init(&attr_ctl, S_IFCHR | 0660, NULL, NULL);
    attr_ctl.uid = 101; attr_ctl.gid = 0;
    resmgr_attr_t ra;
    memset(&ra, 0, sizeof ra);
    ra.nparts_max = 1;
    ra.msg_max_size = 2048;
    if (resmgr_attach(dpp, &ra, DMS_CAM_PATH, _FTYPE_ANY, 0, &cf, &iof, &attr_cam) == -1 ||
        resmgr_attach(dpp, &ra, DMS_CAMCTL_PATH, _FTYPE_ANY, 0, &cf, &iof, &attr_ctl) == -1) {
        perror("camd: resmgr_attach");
        return 1;
    }
    /* drop to our post-init type if the policy defines one */
    secpol_transition_type(NULL, NULL, 0);
    /* paths attached: guard the jail's shm prefix, jail, then drop root for good */
    if (jail && shm_guard(jail) == 0) printf("camd: shm guard in place for %s\n", jail);
    else if (jail && perm_policy_active) { fprintf(stderr, "camd: refusing to serve frames without the shm guard\n"); return 1; }
    if (jail) jail_into(jail, "camd");
    if (drop_gid >= 0 && setgid((gid_t)drop_gid) != 0) { perror("camd: setgid"); return 1; }
    if (drop_uid >= 0 && setuid((uid_t)drop_uid) != 0) { perror("camd: setuid"); return 1; }

    printf("camd: serving %s (%s camera, %dx%d grey), uid %d, policy %s\n", DMS_CAM_PATH,
           g_sensor_unit >= 0 ? "real" : "mock", DMS_W, DMS_H,
           (int)getuid(), perm_policy_active ? "ACTIVE" : "none");
    fflush(stdout);

    thread_pool_attr_t tpa;
    memset(&tpa, 0, sizeof tpa);
    tpa.handle = dpp;
    tpa.context_alloc = dispatch_context_alloc;
    tpa.block_func = dispatch_block;
    tpa.unblock_func = dispatch_unblock;
    tpa.handler_func = dispatch_handler;
    tpa.context_free = dispatch_context_free;
    tpa.lo_water = 2;
    tpa.hi_water = threads;
    tpa.increment = 1;
    tpa.maximum = threads + 2;
    thread_pool_t *tp = thread_pool_create(&tpa, POOL_FLAG_EXIT_SELF);
    if (!tp) { perror("camd: thread_pool_create"); return 1; }
    thread_pool_start(tp);
    return 0;
}
