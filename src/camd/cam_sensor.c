/*
 * Real-sensor backend for camd (Raspberry Pi 5 + Camera Module 3, IMX708),
 * through the QNX Sensor Framework's camera library (libcamapi). Built only
 * with `make CAMAPI=1` on a host that has the Sensor Framework SDP package
 * (com.qnx.qnx800.target.sf.base.group); see HARDWARE-BRINGUP.md.
 *
 * Event mode, no callbacks, no Screen viewfinder window (CREATEWINDOW=0), so
 * the only processes that ever hold pixels are the `sensor` service, camd and
 * visiond. Each NV12 frame is reduced right here to the 160x120 grey image
 * visiond expects: centre 4:3 crop of the Y plane, box-averaged. The UV plane
 * is never read. Nothing is stored beyond the latest reduced frame.
 *
 * API follows QNX's camera samples (camera_example2_events,
 * camera-dump-frame-no-screen); see research/PI5-CAMERA.md section B.
 * SPDX-License-Identifier: Apache-2.0
 */
#ifdef HAVE_CAMAPI
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sys/neutrino.h>
#include <sys/siginfo.h>
#include <camera/camera_api.h>
#include "../common/dms.h"
#include "cam_sensor.h"

#define PC_DATA   (_PULSE_CODE_MINAVAIL + 1)
#define PC_STATUS (_PULSE_CODE_MINAVAIL + 2)

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv;  /* CLOCK_MONOTONIC, set up in cam_sensor_start */
static uint8_t latest[DMS_W * DMS_H];
static uint32_t latest_seq;
static uint64_t latest_t;
static int failed;           /* viewfinder error / disconnect seen */
static camera_handle_t h = CAMERA_HANDLE_INVALID;
static camera_eventkey_t dkey, skey;
static int chid = -1;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/* centre 4:3 crop of the luma plane, box-averaged down to DMS_W x DMS_H */
static void reduce(const uint8_t *y, int w, int hgt, int stride, uint8_t *out)
{
    int cw = hgt * 4 / 3, x0 = 0;
    if (cw > w) cw = w; else x0 = (w - cw) / 2;
    for (int oy = 0; oy < DMS_H; oy++) {
        int ya = oy * hgt / DMS_H, yb = (oy + 1) * hgt / DMS_H;
        for (int ox = 0; ox < DMS_W; ox++) {
            int xa = x0 + ox * cw / DMS_W, xb = x0 + (ox + 1) * cw / DMS_W;
            uint32_t s = 0, n = 0;
            for (int j = ya; j < yb; j++) {
                const uint8_t *row = y + (size_t)j * (size_t)stride;
                for (int i = xa; i < xb; i++) s += row[i];
                n += (uint32_t)(xb - xa);
            }
            out[oy * DMS_W + ox] = (uint8_t)(n ? s / n : 0);
        }
    }
}

static void *capture_loop(void *arg)
{
    (void)arg;
    static uint8_t tmp[DMS_W * DMS_H];
    struct _pulse p;
    for (;;) {
        uint64_t to = 1000000000ull;
        TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, NULL, &to, NULL);
        if (MsgReceivePulse(chid, &p, sizeof p, NULL) == -1)
            continue; /* timeout: readers notice the stale frame on their own */
        if (p.code == PC_DATA) {
            camera_buffer_t b;
            if (camera_get_viewfinder_buffers(h, dkey, &b, NULL) != CAMERA_EOK)
                continue;
            if (b.frametype == CAMERA_FRAMETYPE_NV12)
                reduce(b.framebuf, (int)b.framedesc.nv12.width, (int)b.framedesc.nv12.height,
                       (int)b.framedesc.nv12.stride, tmp);
            camera_return_buffer(h, &b); /* always hand the buffer back */
            if (b.frametype != CAMERA_FRAMETYPE_NV12)
                continue;
            pthread_mutex_lock(&mu);
            memcpy(latest, tmp, sizeof latest);
            latest_seq++;
            latest_t = now_ns();
            failed = 0;
            pthread_cond_broadcast(&cv);
            pthread_mutex_unlock(&mu);
        } else if (p.code == PC_STATUS) {
            camera_devstatus_t st;
            uint16_t extra;
            if (camera_get_status_details(h, p.value, &st, &extra) == CAMERA_EOK &&
                st == CAMERA_STATUS_VIEWFINDER_ERROR) {
                pthread_mutex_lock(&mu);
                failed = 1;
                pthread_cond_broadcast(&cv);
                pthread_mutex_unlock(&mu);
                fprintf(stderr, "camd: sensor status %d (extra %u)\n", (int)st, (unsigned)extra);
            }
        }
    }
    return NULL;
}

int cam_sensor_start(int unit)
{
    pthread_condattr_t ca;
    pthread_condattr_init(&ca);
    pthread_condattr_setclock(&ca, CLOCK_MONOTONIC);
    pthread_cond_init(&cv, &ca);
    /* PWRITE is needed to switch the viewfinder window off */
    camera_error_t e = camera_open((camera_unit_t)unit, CAMERA_MODE_DREAD | CAMERA_MODE_PREAD | CAMERA_MODE_PWRITE, &h);
    if (e != CAMERA_EOK) { fprintf(stderr, "camd: camera_open(unit %d): error %d\n", unit, (int)e); return -1; }
    /* keep frames out of Screen: the Sensor service makes a viewfinder window by default */
    camera_set_vf_property(h, CAMERA_IMGPROP_CREATEWINDOW, 0);

    chid = ChannelCreate(_NTO_CHF_PRIVATE);
    int coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);
    struct sigevent dev, sev;
    SIGEV_PULSE_INIT(&dev, coid, SIGEV_PULSE_PRIO_INHERIT, PC_DATA, 0);
    SIGEV_PULSE_INIT(&sev, coid, SIGEV_PULSE_PRIO_INHERIT, PC_STATUS, 0);
    if (camera_enable_viewfinder_event(h, CAMERA_EVENTMODE_READONLY, &dkey, &dev) != CAMERA_EOK ||
        camera_enable_status_event(h, &skey, &sev) != CAMERA_EOK) {
        fprintf(stderr, "camd: camera events could not be enabled\n");
        return -1;
    }
    e = camera_start_viewfinder(h, NULL, NULL, NULL);
    if (e != CAMERA_EOK) { fprintf(stderr, "camd: camera_start_viewfinder: error %d\n", (int)e); return -1; }

    pthread_t t;
    if (pthread_create(&t, NULL, capture_loop, NULL) != 0) return -1;
    printf("camd: real sensor, camera unit %d, NV12 -> %dx%d grey\n", unit, DMS_W, DMS_H);
    return 0;
}

int cam_sensor_get(uint8_t *out, uint32_t *seq, uint64_t *t_ns, uint32_t after_seq, int timeout_ms)
{
    struct timespec dl;
    clock_gettime(CLOCK_MONOTONIC, &dl);
    dl.tv_sec += timeout_ms / 1000;
    dl.tv_nsec += (long)(timeout_ms % 1000) * 1000000L;
    if (dl.tv_nsec >= 1000000000L) { dl.tv_sec++; dl.tv_nsec -= 1000000000L; }
    pthread_mutex_lock(&mu);
    int r = 0;
    while (!failed && latest_seq == after_seq && r != ETIMEDOUT)
        r = pthread_cond_timedwait(&cv, &mu, &dl);
    int err = failed ? EIO : (latest_seq == after_seq ? ETIMEDOUT : 0);
    if (!err) { memcpy(out, latest, sizeof latest); *seq = latest_seq; *t_ns = latest_t; }
    pthread_mutex_unlock(&mu);
    return err;
}
#endif
