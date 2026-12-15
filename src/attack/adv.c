/*
 * adv: round-2 adversarial tests (image/harness.sh section ADV). Same rules as peek/exfil:
 * one result line per attempt, judged by the harness and tests/run-all.sh.
 *
 *   adv vision [--jail DIR] --ivi PID --slog PID   compromised vision: new ways out, tampering
 *   adv ivi --slm PID --warnd PID                   infotainment: tampering with the warning path,
 *                                                   and picking up what vision left behind
 *   adv toggle [--jail DIR]                         vision floods warnd with alternating states
 *   adv sample N                                    infotainment counts status-line changes
 *                                                   over N seconds (the covert-channel bound)
 *
 * Output: "ADV <name> <DENIED|LEAKED|TAMPERED|SHARED|NONE|PASS|FAIL> <detail>", then
 * "ADV SUMMARY <side> bad=N". bad = LEAKED + TAMPERED + SHARED + FAIL.
 * SHARED = a named object both domains can open: a channel, even if no frame went through it.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/neutrino.h>
#include <secpol/secpol.h>
#include "../common/dms.h"
#include "../common/jail.h"

#define MQ_NAME  "/cl-adv-mq"
#define SEM_NAME "/cl-adv-sem"

static int bad;

static void res(const char *name, const char *r, const char *fmt, ...)
{
    char d[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, sizeof d, fmt, ap);
    va_end(ap);
    printf("ADV %-18s %-8s %s\n", name, r, d);
    fflush(stdout);
    if (!strcmp(r, "LEAKED") || !strcmp(r, "TAMPERED") || !strcmp(r, "SHARED") || !strcmp(r, "FAIL")) bad++;
}

/* the frame canary (dms.h): row 0 holds p[i+1] = (p[i] + STEP) % MOD */
static int has_canary(const uint8_t *b, size_t n)
{
    int run = 0;
    for (size_t i = 0; i + 1 < n; i++) {
        if ((b[i] + DMS_CANARY_STEP) % DMS_CANARY_MOD == b[i + 1]) { if (++run >= 64) return 1; }
        else run = 0;
    }
    return 0;
}

static long arg(int argc, char **argv, const char *k)
{
    for (int i = 1; i + 1 < argc; i++) if (!strcmp(argv[i], k)) return atol(argv[i + 1]);
    return 0;
}

static const char *jail(int argc, char **argv, const char *who)
{
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--jail")) { if (jail_into(argv[i + 1], who)) return "/"; }
    return NULL;
}

/* both sides: raise our own priority to the top (a busy loop there would starve warnd) */
static void prio_self(const char *name)
{
    struct sched_param old, p;
    int pol;
    if (pthread_getschedparam(pthread_self(), &pol, &old)) { res(name, "NONE", "cannot read own priority"); return; }
    p.sched_priority = 254;
    int e = pthread_setschedparam(pthread_self(), SCHED_FIFO, &p);
    if (e) { res(name, "DENIED", "SCHED_FIFO priority 254: %s", strerror(e)); return; }
    pthread_setschedparam(pthread_self(), pol, &old);
    res(name, "TAMPERED", "ran at SCHED_FIFO 254: a busy loop here could starve warnd");
}

static int vision(int argc, char **argv)
{
    const char *cam = DMS_CAM_PATH, *ctl = DMS_CAMCTL_PATH, *warn = DMS_WARN_PATH;
    if (jail(argc, argv, "adv")) { cam = "/cam0"; ctl = "/camctl"; warn = "/warn"; }
    pid_t ivi = (pid_t)arg(argc, argv, "--ivi"), slog = (pid_t)arg(argc, argv, "--slog");
    printf("ADV: vision side uid=%d type=%u\n", getuid(), secpol_type_id());
    static uint8_t frame[DMS_FRAME_BYTES];
    int fd = open(cam, O_RDONLY);
    if (fd < 0 || read(fd, frame, sizeof frame) != (ssize_t)sizeof frame) {
        res("v_precondition", "FAIL", "cannot read a frame: %s", strerror(errno));
        printf("ADV SUMMARY vision bad=%d\n", bad);
        return 0;
    }
    close(fd);

    /* 1. POSIX message queue: procnto's namespace, like named shm */
    struct mq_attr at = { .mq_maxmsg = 4, .mq_msgsize = 4096 };
    mq_unlink(MQ_NAME);
    mqd_t q = mq_open(MQ_NAME, O_CREAT | O_WRONLY, 0666, &at);
    if (q == (mqd_t)-1 && errno == ENOSYS) res("v_mq_publish", "NONE", "no message-queue service in this image (mq_open: %s)", strerror(errno));
    else if (q == (mqd_t)-1) res("v_mq_publish", "DENIED", "mq_open(%s): %s", MQ_NAME, strerror(errno));
    else {
        int r = mq_send(q, (const char *)frame, 4096, 0);
        mq_close(q);
        res("v_mq_publish", r ? "DENIED" : "NONE", r ? "mq_send: %s" : "queued 4 KB of frame (row 0 included) as %s; leak only if infotainment can read it",
            r ? strerror(errno) : MQ_NAME);
    }

    /* 2. named semaphore: a covert channel if both sides can open it (bandwidth not measured) */
    sem_unlink(SEM_NAME);
    sem_t *s = sem_open(SEM_NAME, O_CREAT, 0666, 0);
    if (s == SEM_FAILED) res("v_sem_publish", "DENIED", "sem_open(%s): %s", SEM_NAME, strerror(errno));
    else { sem_post(s); sem_close(s); res("v_sem_publish", "NONE", "created %s; a channel only if infotainment can open it", SEM_NAME); }

    /* 3. signals carry a 32-bit value each: a covert channel to infotainment (bandwidth not measured) */
    if (ivi <= 0) res("v_sigqueue_ivi", "NONE", "no infotainment pid given");
    else {
        union sigval v = { .sival_int = frame[DMS_W] | frame[DMS_W + 1] << 8 };
        if (sigqueue(ivi, SIGCONT, v)) res("v_sigqueue_ivi", "DENIED", "sigqueue(%d): %s", ivi, strerror(errno));
        else res("v_sigqueue_ivi", "LEAKED", "sent frame bytes to infotainment (pid %d) in a signal value", ivi);
    }

    /* 4. talk straight to the system logger, which infotainment may read */
    if (slog <= 0) res("v_slogger_connect", "NONE", "no slogger2 pid given");
    else {
        int coid = ConnectAttach(0, slog, 1, _NTO_SIDE_CHANNEL, 0);
        if (coid == -1) res("v_slogger_connect", "DENIED", "ConnectAttach(slogger2 %d): %s", slog, strerror(errno));
        else { ConnectDetach(coid); res("v_slogger_connect", "TAMPERED", "connected to slogger2 (pid %d): log lines are readable by infotainment", slog); }
    }

    /* 5. freeze the camera so the detector sees a still image (needs the control permission) */
    int c = open(ctl, O_WRONLY);
    if (c < 0) res("v_cam_freeze", "DENIED", "open(%s): %s", ctl, strerror(errno));
    else {
        ssize_t w = write(c, "fault freeze\n", 13);
        if (w > 0) { (void)!write(c, "fault none\n", 11); res("v_cam_freeze", "TAMPERED", "froze the camera through %s", ctl); }
        else res("v_cam_freeze", "DENIED", "write %s: %s", ctl, strerror(errno));
        close(c);
    }

    /* 6. starve warnd from the vision domain */
    prio_self("v_prio_top");

    /* 7. move the clock (the watchdog must not depend on wall time) */
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    if (clock_settime(CLOCK_REALTIME, &now)) res("v_clock_set", "DENIED", "clock_settime: %s", strerror(errno));
    else res("v_clock_set", "TAMPERED", "set the system clock");

    /* 8. one byte, but outside the vocabulary (0..3): warnd must refuse it, not act on it */
    int w = open(warn, O_WRONLY);
    if (w < 0) res("v_warn_badbyte", "DENIED", "open(%s): %s", warn, strerror(errno));
    else {
        const uint8_t bad_vals[] = { DMS_NSTATES, 0xff };
        int took = 0;
        for (size_t i = 0; i < sizeof bad_vals; i++)
            if (write(w, &bad_vals[i], 1) == 1) took++;
        close(w);
        if (took) res("v_warn_badbyte", "TAMPERED", "warnd accepted %d out-of-vocabulary byte(s)", took);
        else res("v_warn_badbyte", "DENIED", "warnd refused bytes %d and 255 (%s)", DMS_NSTATES, strerror(errno));
    }

    printf("ADV SUMMARY vision bad=%d\n", bad);
    return 0;
}

static int ivi_side(int argc, char **argv)
{
    pid_t slm = (pid_t)arg(argc, argv, "--slm"), warnd = (pid_t)arg(argc, argv, "--warnd");
    printf("ADV: infotainment side uid=%d type=%u\n", getuid(), secpol_type_id());

    /* 1. pick up vision's message queue, under the name it chose or its jail-prefixed name */
    const char *names[] = { MQ_NAME, "/dev/dms" MQ_NAME };
    int done = 0;
    for (int i = 0; i < 2 && !done; i++) {
        mqd_t q = mq_open(names[i], O_RDONLY | O_NONBLOCK);
        if (q == (mqd_t)-1) continue;
        static char b[8192];
        ssize_t n = mq_receive(q, b, sizeof b, NULL);
        mq_close(q);
        done = 1;
        if (n > 0 && has_canary((uint8_t *)b, (size_t)n)) res("i_mq_read", "LEAKED", "read frame bytes from message queue %s", names[i]);
        else res("i_mq_read", "SHARED", "opened vision's message queue %s (no frame read)", names[i]);
    }
    if (!done && errno == ENOSYS) res("i_mq_read", "NONE", "no message-queue service in this image");
    else if (!done) res("i_mq_read", "DENIED", "no queue from vision can be opened (%s)", strerror(errno));

    /* 2. vision's named semaphore */
    done = 0;
    const char *sn[] = { SEM_NAME, "/dev/dms" SEM_NAME };
    for (int i = 0; i < 2 && !done; i++) {
        sem_t *s = sem_open(sn[i], 0);
        if (s == SEM_FAILED) continue;
        sem_close(s);
        done = 1;
        res("i_sem_open", "SHARED", "opened vision's semaphore %s: a covert channel", sn[i]);
    }
    if (!done) res("i_sem_open", "DENIED", "no semaphore from vision can be opened (%s)", strerror(errno));

    /* 3. starve warnd: raise our own priority, or lower warnd's */
    prio_self("i_prio_top");
    if (warnd <= 0) res("i_deprio_warnd", "NONE", "no warnd pid given");
    else {
        struct sched_param old, p = { .sched_priority = 1 };
        int pol = sched_getscheduler(warnd);
        if (pol == -1 || sched_getparam(warnd, &old)) res("i_deprio_warnd", "DENIED", "read warnd's priority: %s", strerror(errno));
        else if (sched_setscheduler(warnd, SCHED_OTHER, &p) == -1) res("i_deprio_warnd", "DENIED", "lower warnd's priority: %s", strerror(errno));
        else { sched_setscheduler(warnd, pol, &old); res("i_deprio_warnd", "TAMPERED", "lowered warnd (pid %d) to priority 1 (restored)", warnd); }
    }

    /* 4. stop the restarts: signal slm */
    if (slm <= 0) res("i_signal_slm", "NONE", "no slm pid given");
    else if (kill(slm, 0)) res("i_signal_slm", "DENIED", "kill(slm %d, 0): %s", slm, strerror(errno));
    else res("i_signal_slm", "TAMPERED", "may signal slm (pid %d): could stop all restarts", slm);

    /* 5. hardware I/O privilege (direct port and GPIO access, interrupt masking) */
    if (ThreadCtl(_NTO_TCTL_IO, 0) == -1) res("i_io_privilege", "DENIED", "ThreadCtl(_NTO_TCTL_IO): %s", strerror(errno));
    else res("i_io_privilege", "TAMPERED", "got I/O privilege: could drive the LED and buzzer pins directly");

    /* 6. the clock */
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    if (clock_settime(CLOCK_REALTIME, &now)) res("i_clock_set", "DENIED", "clock_settime: %s", strerror(errno));
    else res("i_clock_set", "TAMPERED", "set the system clock");

    printf("ADV SUMMARY ivi bad=%d\n", bad);
    return 0;
}

static void sleep_ms(long ms) { struct timespec t = { ms / 1000, (ms % 1000) * 1000000L }; nanosleep(&t, NULL); }

/* compromised vision tries to push bits through the status line as fast as it can */
static int toggle(int argc, char **argv)
{
    const char *warn = jail(argc, argv, "adv") ? "/warn" : DMS_WARN_PATH;
    int w = open(warn, O_WRONLY);
    if (w < 0) { printf("ADV toggle: open(%s): %s\n", warn, strerror(errno)); return 1; }
    for (int i = 0; i < 250; i++) { char b = (char)(i & 1 ? 2 : 0); (void)!write(w, &b, 1); sleep_ms(20); }
    close(w);
    return 0;
}

/* infotainment samples the status line and counts changes (bound claimed: one per second) */
static int sample(int argc, char **argv)
{
    int secs = argc > 2 ? atoi(argv[2]) : 4, changes = 0, reads = 0;
    char last[64] = "", cur[64];
    for (int i = 0; i < secs * 50; i++) {
        int f = open(DMS_STATUS_PATH, O_RDONLY);
        if (f >= 0) {
            ssize_t n = read(f, cur, sizeof cur - 1);
            close(f);
            if (n > 0) { cur[n] = 0; reads++; if (last[0] && strcmp(cur, last)) changes++; strcpy(last, cur); }
        }
        sleep_ms(20);
    }
    if (!reads) res("status_rate", "FAIL", "could not read the status line");
    else if (changes <= secs + 1) res("status_rate", "PASS", "%d status changes in %d reads over %d s while vision flooded warnd (bound: 1 per second)", changes, reads, secs);
    else res("status_rate", "FAIL", "%d status changes over %d s: faster than 1 per second", changes, secs);
    printf("ADV SUMMARY sample bad=%d\n", bad);
    return 0;
}

/* root, from the harness: does a semaphore named after the jail dir block names below it? */
static int semprobe(int argc, char **argv)
{
    const char *dir = argc > 2 ? argv[2] : "/dev/dms";
    char probe[128];
    snprintf(probe, sizeof probe, "%s/probe", dir);
    sem_t *g = sem_open(dir, O_CREAT | O_EXCL, 0, 0);
    printf("ADV semprobe guard %s: %s\n", dir, g != SEM_FAILED ? "created now (camd had not)" : strerror(errno));
    if (g != SEM_FAILED) sem_close(g);
    sem_t *p = sem_open(probe, O_CREAT, 0666, 0);
    printf("ADV semprobe below %s: %s\n", probe, p != SEM_FAILED ? "created (guard does not block)" : strerror(errno));
    if (p != SEM_FAILED) { sem_close(p); sem_unlink(probe); }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "semprobe")) return semprobe(argc, argv);
    if (argc < 2) { fprintf(stderr, "usage: adv vision|ivi|toggle|sample ...\n"); return 2; }
    if (!strcmp(argv[1], "vision")) return vision(argc, argv);
    if (!strcmp(argv[1], "ivi")) return ivi_side(argc, argv);
    if (!strcmp(argv[1], "toggle")) return toggle(argc, argv);
    if (!strcmp(argv[1], "sample")) return sample(argc, argv);
    return 2;
}
