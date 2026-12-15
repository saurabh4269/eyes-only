/*
 * warnd output backends: the independent warning path. None of them goes
 * through infotainment. SPDX-License-Identifier: Apache-2.0
 */
#ifndef CLOSED_LOOP_OUT_H
#define CLOSED_LOOP_OUT_H

struct out_backend {
    const char *name;
    int  (*init)(const char *arg);                 /* 0 ok */
    void (*show)(int state, int episode, double t); /* on every state change */
    void (*tick)(int state, int episode, double t); /* ~20 Hz: blink, beep, refresh */
};

extern const struct out_backend out_line;   /* text lines to a device (QEMU: /dev/ser2 -> host mirror) */
extern const struct out_backend out_gpio;   /* LED + buzzer (Pi 5) */
extern const struct out_backend out_screen; /* full-screen overlay on its own Screen window (Pi 5 HDMI) */

/* the words on the cluster, shared by every backend */
static inline const char *out_message(int s)
{
    switch (s) {
    case 0:  return "DRIVER MONITOR ACTIVE";
    case 1:  return "DROWSINESS DETECTED - TAKE A BREAK";
    case 2:  return "EYES ON THE ROAD";
    default: return "DRIVER MONITOR UNAVAILABLE";
    }
}

#endif
