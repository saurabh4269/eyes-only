/*
 * warnd: the warning domain (type warn_t). Owns the driver-facing warning
 * output and nothing else.
 *
 *   /dev/dms/warn    write(1 byte = enum dms_state). Only vision_t (policy:
 *                    channel connect + dms_warn:report).
 *   /dev/dms/status  read-only text for infotainment (dms_warn:status). The
 *                    state shown there changes at most once per second, so even
 *                    a compromised vision process could signal at most
 *                    log2(4) = 2 bits per second to infotainment through it.
 *
 * Safety rules implemented here:
 *   - Starts in UNAVAILABLE. Never shows "OK" without a live report.
 *   - Watchdog: no report for WATCHDOG_S seconds -> UNAVAILABLE (never silence).
 *   - The driver-facing output does not go through infotainment, so killing
 *     infotainment cannot stop a new warning from appearing.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#define THREAD_POOL_PARAM_T dispatch_context_t
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/stat.h>
#include "../common/dms.h"
#include "../common/perm.h"
#include "out.h"

#define WATCHDOG_S 1.0
#define PUBLISH_MIN_S 1.0

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_reported = DMS_UNAVAILABLE;
static double g_last_report = -1e9;
static unsigned long g_reports, g_rejects;
static int g_published = DMS_UNAVAILABLE;
static double g_published_t;
static int g_episode;

static iofunc_attr_t attr_warn, attr_status;
static secpol_permission_t *perm_report, *perm_status;

static const struct out_backend *backends[4];
static int nbackends;

static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static int w_open(resmgr_context_t *ctp, io_open_t *msg, RESMGR_HANDLE_T *handle, void *extra)
{
    int is_warn = (handle == &attr_warn);
    int r = perm_check(&ctp->info, is_warn ? perm_report : perm_status);
    if (r != 0) {
        fprintf(stderr, "warnd: open of %s refused by policy (pid %d)\n",
                is_warn ? "warn" : "status", ctp->info.pid);
        return r;
    }
    int wr = (msg->connect.ioflag & _IO_FLAG_WR) != 0, rd = (msg->connect.ioflag & _IO_FLAG_RD) != 0;
    if (is_warn && rd) return EACCES;   /* nobody reads the vision channel back */
    if (!is_warn && wr) return EACCES;  /* status is read-only */
    return iofunc_open_default(ctp, msg, handle, extra);
}

static int w_write(resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb)
{
    int st = iofunc_write_verify(ctp, msg, ocb, NULL);
    if (st != EOK) return st;
    if (ocb->attr != &attr_warn) return EBADF;
    uint8_t b;
    if (msg->i.nbytes != 1 || resmgr_msgget(ctp, &b, 1, sizeof msg->i) != 1 || b >= DMS_NSTATES) {
        pthread_mutex_lock(&g_lock); g_rejects++; pthread_mutex_unlock(&g_lock);
        return EINVAL; /* the vocabulary is one byte, 0..3; anything else is refused */
    }
    pthread_mutex_lock(&g_lock);
    g_reported = b;
    g_last_report = now_s();
    g_reports++;
    pthread_mutex_unlock(&g_lock);
    _IO_SET_WRITE_NBYTES(ctp, 1);
    return EOK;
}

static int w_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int st = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (st != EOK) return st;
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) return ENOSYS;
    if (ocb->attr != &attr_status) return EBADF;
    char txt[64];
    pthread_mutex_lock(&g_lock);
    int n = snprintf(txt, sizeof txt, "DMS %s\n", dms_state_name(g_published));
    pthread_mutex_unlock(&g_lock);
    if (ocb->offset >= n) { _IO_SET_READ_NBYTES(ctp, 0); return _RESMGR_NPARTS(0); }
    int len = n - (int)ocb->offset;
    if ((size_t)len > msg->i.nbytes) len = (int)msg->i.nbytes;
    MsgReply(ctp->rcvid, len, txt + ocb->offset, len);
    ocb->offset += len;
    return _RESMGR_NOREPLY;
}

/* The decision loop: watchdog, episodes, outputs, rate-limited publication. */
static void *output_loop(void *arg)
{
    (void)arg;
    int shown = -1;
    double t0 = now_s();
    for (;;) {
        double t = now_s();
        pthread_mutex_lock(&g_lock);
        int eff = (t - g_last_report > WATCHDOG_S) ? DMS_UNAVAILABLE : g_reported;
        if (eff != shown) {
            if (eff != DMS_OK) g_episode++;
            for (int i = 0; i < nbackends; i++) backends[i]->show(eff, g_episode, t - t0);
            printf("warnd: CLUSTER %s episode=%d%s\n", dms_state_name(eff), g_episode,
                   (eff == DMS_UNAVAILABLE && t - g_last_report > WATCHDOG_S && g_reports) ?
                   " (vision silent)" : "");
            fflush(stdout);
            shown = eff;
        }
        if (g_published != eff && t - g_published_t >= PUBLISH_MIN_S) {
            g_published = eff;
            g_published_t = t;
        }
        int ep = g_episode;
        pthread_mutex_unlock(&g_lock);
        for (int i = 0; i < nbackends; i++)
            if (backends[i]->tick) backends[i]->tick(eff, ep, t - t0);
        usleep(50 * 1000);
    }
    return NULL;
}

static void usage(void)
{
    fprintf(stderr, "usage: warnd [-l line-device] [-g gpio-spec] [-S] [-U uid:gid]\n");
    exit(2);
}

int main(int argc, char **argv)
{
    int opt;
    int drop_uid = -1, drop_gid = -1;
    while ((opt = getopt(argc, argv, "l:g:SU:")) != -1) {
        const struct out_backend *b = NULL;
        const char *arg = optarg;
        switch (opt) {
        case 'U': if (sscanf(optarg, "%d:%d", &drop_uid, &drop_gid) != 2) usage(); continue;
        case 'l': b = &out_line; break;
        case 'g': b = &out_gpio; break;
        case 'S': b = &out_screen; arg = NULL; break;
        default: usage();
        }
        if (b->init(arg) == 0 && nbackends < 4) backends[nbackends++] = b;
        else fprintf(stderr, "warnd: backend %s failed to start; continuing\n", b->name);
    }

    perm_report = perm_get("dms_warn", "report");
    perm_status = perm_get("dms_warn", "status");

    dispatch_t *dpp = dispatch_create();
    if (!dpp) { perror("warnd: dispatch_create"); return 1; }
    static resmgr_connect_funcs_t cf;
    static resmgr_io_funcs_t iof;
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &cf, _RESMGR_IO_NFUNCS, &iof);
    cf.open = w_open;
    iof.write = w_write;
    iof.read = w_read;
    iofunc_attr_init(&attr_warn, S_IFCHR | 0220, NULL, NULL);   /* vision group (102) may report */
    attr_warn.uid = 103; attr_warn.gid = 102;
    iofunc_attr_init(&attr_status, S_IFCHR | 0444, NULL, NULL); /* anyone may read the status line */
    attr_status.uid = 103; attr_status.gid = 103;
    resmgr_attr_t ra;
    memset(&ra, 0, sizeof ra);
    ra.nparts_max = 1;
    ra.msg_max_size = 512;
    if (resmgr_attach(dpp, &ra, DMS_WARN_PATH, _FTYPE_ANY, 0, &cf, &iof, &attr_warn) == -1 ||
        resmgr_attach(dpp, &ra, DMS_STATUS_PATH, _FTYPE_ANY, 0, &cf, &iof, &attr_status) == -1) {
        perror("warnd: resmgr_attach");
        return 1;
    }
    secpol_transition_type(NULL, NULL, 0);
    /* outputs are open and paths attached: drop root for good */
    if (drop_gid >= 0 && setgid((gid_t)drop_gid) != 0) { perror("warnd: setgid"); return 1; }
    if (drop_uid >= 0 && setuid((uid_t)drop_uid) != 0) { perror("warnd: setuid"); return 1; }

    printf("warnd: serving %s and %s, %d output(s), uid %d, policy %s\n", DMS_WARN_PATH, DMS_STATUS_PATH,
           nbackends, (int)getuid(), perm_policy_active ? "ACTIVE" : "none");
    fflush(stdout);

    pthread_t th;
    pthread_create(&th, NULL, output_loop, NULL);

    thread_pool_attr_t tpa;
    memset(&tpa, 0, sizeof tpa);
    tpa.handle = dpp;
    tpa.context_alloc = dispatch_context_alloc;
    tpa.block_func = dispatch_block;
    tpa.unblock_func = dispatch_unblock;
    tpa.handler_func = dispatch_handler;
    tpa.context_free = dispatch_context_free;
    tpa.lo_water = 1;
    tpa.hi_water = 3;
    tpa.increment = 1;
    tpa.maximum = 4;
    thread_pool_t *tp = thread_pool_create(&tpa, POOL_FLAG_EXIT_SELF);
    if (!tp) { perror("warnd: thread_pool_create"); return 1; }
    thread_pool_start(tp);
    return 0;
}
