/*
 * Closed Loop eye-closure (PERCLOS-style) and gaze-away detector.
 * Deliberately simple and explainable; portable C (host tests use it too).
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef CLOSED_LOOP_DETECT_H
#define CLOSED_LOOP_DETECT_H

#include <stdint.h>

#define DET_WIN        30  /* PERCLOS window, frames (3 s at 10 fps)          */
#define DET_CALIB      15  /* frames with a face used to learn the baseline   */
/* A baseline is accepted only if the eye band looks open: on the synthetic faces an open-eye
   baseline is >= 0.049 and a closed-eye one <= 0.0064 (2000 seeds each). Without this floor, a
   detector restarted while the driver's eyes are closed learned "closed" as normal and said OK.
   Synthetic tuning: re-check on real faces (HARDWARE-BRINGUP.md step 5). */
#define DET_CALIB_MIN_DARK 0.02
#define DET_BAD_RUN     3  /* consecutive unusable frames -> UNAVAILABLE      */
#define DET_FROZEN_RUN  5  /* identical frames in a row -> sensor stuck       */
#define DET_AWAY_RUN   20  /* frames away/no face -> DISTRACTED (2 s)         */
#define DET_BACK_RUN    5  /* frames back on road to clear DISTRACTED         */

struct det {
    /* calibration */
    int    calib_n;
    double calib_dark[DET_CALIB], calib_cx[DET_CALIB], calib_fw[DET_CALIB];
    double base_dark, base_cx, base_fw;
    int    calibrated;
    /* history */
    uint8_t closed_win[DET_WIN];
    int    win_n, win_pos;
    int    bad_run, frozen_run, away_run, back_run;
    uint32_t last_hash, last_seq;
    int    have_last;
    int    drowsy, distracted;
};

struct det_out {
    int    usable;      /* frame is a real, live image                 */
    const char *why;    /* reason when not usable / unavailable        */
    int    face;
    double cx, fw, dark;
    int    closed, away;
    double perclos;
    int    state;       /* enum dms_state                              */
};

void det_init(struct det *d);
/* Frame lost entirely (read error, timeout): counts as unusable. */
int  det_missing(struct det *d, struct det_out *o, const char *why);
int  det_step(struct det *d, const uint8_t *img, int w, int h, uint32_t seq, struct det_out *o);

#endif
