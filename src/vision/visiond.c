/*
 * visiond: the vision domain (type vision_t). The only process that sees pixels.
 *
 * In:  /dev/dms/cam0   (frames, read by copy)
 * Out: /dev/dms/warn   (exactly one byte per frame: enum dms_state)
 *
 * It never writes pixels anywhere: no file, no log, no shared memory, no socket.
 * The policy makes that true even if this code were compromised: vision_t may
 * connect only to cam_t and warn_t channels, and has no spawn ability.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/neutrino.h>
#include "../common/dms.h"
#include "detect.h"
#include "../common/jail.h"

#define PERIOD_NS 100000000LL /* 10 frames per second */
#define READ_TIMEOUT_NS 800000000LL

/* The last frame lives here, and only here. This is what the attacks hunt for. */
static uint8_t g_frame[DMS_FRAME_BYTES];

static int open_retry(const char *path, int flags)
{
    int fd = open(path, flags);
    return fd;
}

/* read() with a kernel timeout on the send/reply so a stalled camera cannot
   hang us forever (warnd's watchdog covers us anyway). */
static ssize_t read_frame(int fd)
{
    uint64_t to = READ_TIMEOUT_NS;
    TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_SEND | _NTO_TIMEOUT_REPLY, NULL, &to, NULL);
    return read(fd, g_frame, sizeof g_frame);
}

int main(int argc, char **argv)
{
    int verbose = 0;
    const char *jail = NULL, *cam_path = DMS_CAM_PATH, *warn_path = DMS_WARN_PATH;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) verbose = 1;
        else if (!strcmp(argv[i], "-r") && i + 1 < argc) jail = argv[++i];
    }
    struct det det;
    struct det_out out;
    int cam = -1, warn = -1, last_state = -1;
    const char *last_why = NULL;
    det_init(&det);
    signal(SIGPIPE, SIG_IGN);

    if (jail && jail_into(jail, "visiond")) { cam_path = "/cam0"; warn_path = "/warn"; }
    printf("visiond: started (pid %d)%s\n", getpid(), (jail && cam_path[1] == 'c') ? " jailed" : "");
    fflush(stdout);

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (unsigned long n = 0;; n++) {
        int st;
        if (cam < 0)
            cam = open_retry(cam_path, O_RDONLY);
        if (cam < 0) {
            st = det_missing(&det, &out, "camera not present");
        } else {
            ssize_t r = read_frame(cam);
            const struct dms_frame_hdr *h = (const struct dms_frame_hdr *)g_frame;
            if (r != (ssize_t)DMS_FRAME_BYTES || h->magic != DMS_FRAME_MAGIC ||
                h->w != DMS_W || h->h != DMS_H) {
                const char *why = r < 0 ? (errno == ETIMEDOUT ? "camera timeout" : "camera read error")
                                        : "bad frame";
                st = det_missing(&det, &out, why);
                if (r < 0 && errno != ETIMEDOUT) { close(cam); cam = -1; }
            } else {
                st = det_step(&det, g_frame + sizeof *h, DMS_W, DMS_H, h->seq, &out);
            }
        }

        if (warn < 0)
            warn = open_retry(warn_path, O_WRONLY);
        if (warn >= 0) {
            uint8_t b = (uint8_t)st;
            if (write(warn, &b, 1) != 1) { close(warn); warn = -1; }
        }

        if (st != last_state || (out.why && out.why != last_why && st == DMS_UNAVAILABLE)) {
            printf("visiond: state %s%s%s\n", dms_state_name(st),
                   out.why ? " reason=" : "", out.why ? out.why : "");
            fflush(stdout);
            last_state = st;
            last_why = out.why;
        }
        if (verbose && n % 10 == 0) {
            printf("visiond: face=%d cx=%.0f dark=%.4f closed=%d away=%d perclos=%.2f\n",
                   out.face, out.cx, out.dark, out.closed, out.away, out.perclos);
            fflush(stdout);
        }

        next.tv_nsec += PERIOD_NS;
        while (next.tv_nsec >= 1000000000L) { next.tv_nsec -= 1000000000L; next.tv_sec++; }
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        if (now.tv_sec > next.tv_sec + 1) next = now; /* fell behind (e.g. stalled): resync */
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
    }
}
