/*
 * Labelled-clip test for the detector (host build, also cross-builds for QNX).
 *
 * Each clip is a timeline of scene segments written BEFORE looking at detector
 * output. The labels come from the scene timeline, never from the detector.
 * Each clip runs with N random faces/lighting/blink timings (seeds the
 * detector never sees). Output: pass/fail counts only, no accuracy claims.
 * These clips test the state logic and plumbing on synthetic images; they say
 * nothing about real faces (see HARDWARE-BRINGUP.md for the real-camera clips).
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "../src/common/dms.h"
#include "../src/common/scene.h"
#include "../src/vision/detect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FPS 10
#define FRZ 100   /* pseudo-kind: freeze (repeat last frame + seq) */
#define MISS 101  /* pseudo-kind: no frame delivered               */
#define RPTB 102  /* pseudo-kind: same bytes again, new sequence number (replayed/stuck sensor) */
#define RPTS 103  /* pseudo-kind: new image, same sequence number (stuck counter)             */
#define FLAT 104  /* pseudo-kind: flat mid-grey frame (fogged lens, constant sensor output)   */
#define LOWC 105  /* pseudo-kind: attentive face at 15% contrast (too dim to find a face)      */

struct seg { int kind; double dur; };
/* expectation: from t0 to t1 the state must (must=1) or must not (must=0) be `state` at every frame;
   with any=1, it must equal `state` at least once in [t0,t1] */
struct expect { double t0, t1; int state; int mode; };
enum { ALWAYS = 0, NEVER = 1, SOMETIME = 2 };

struct clip {
    const char *name;
    struct seg segs[6];
    struct expect ex[4];
};

static const struct clip clips[] = {
    { "alert_20s",        {{SC_OPEN, 20}},
      {{3, 20, DMS_OK, ALWAYS}} },
    { "eyes_closed",      {{SC_OPEN, 5}, {SC_CLOSED, 6}},
      {{3, 5, DMS_OK, ALWAYS}, {5, 9, DMS_DROWSY, SOMETIME}, {9, 11, DMS_DROWSY, ALWAYS}} },
    { "slow_blinks",      {{SC_OPEN, 5}, {SC_DROWSY, 10}},
      {{3, 5, DMS_OK, ALWAYS}, {5, 15, DMS_DROWSY, SOMETIME}} },
    { "recover_after_drowsy", {{SC_OPEN, 5}, {SC_CLOSED, 5}, {SC_OPEN, 8}},
      {{5, 10, DMS_DROWSY, SOMETIME}, {15, 18, DMS_OK, ALWAYS}} },
    { "glance_1s",        {{SC_OPEN, 5}, {SC_AWAY, 1}, {SC_OPEN, 5}},
      {{3, 11, DMS_DISTRACTED, NEVER}, {3, 11, DMS_DROWSY, NEVER}} },
    { "look_away_4s",     {{SC_OPEN, 5}, {SC_AWAY, 4}, {SC_OPEN, 4}},
      {{3, 5, DMS_OK, ALWAYS}, {5, 9, DMS_DISTRACTED, SOMETIME}, {11, 13, DMS_OK, ALWAYS}} },
    { "no_face_4s",       {{SC_OPEN, 5}, {SC_NOFACE, 4}},
      {{5, 9, DMS_DISTRACTED, SOMETIME}} },
    { "lens_covered",     {{SC_OPEN, 5}, {SC_COVER, 3}, {SC_OPEN, 3}},
      {{5.5, 7.9, DMS_UNAVAILABLE, ALWAYS}, {9, 11, DMS_UNAVAILABLE, NEVER}} },
    { "glare",            {{SC_OPEN, 5}, {SC_GLARE, 3}},
      {{5.5, 7.9, DMS_UNAVAILABLE, ALWAYS}} },
    { "frozen_feed",      {{SC_OPEN, 5}, {FRZ, 3}, {SC_OPEN, 3}},
      {{5.8, 7.9, DMS_UNAVAILABLE, ALWAYS}, {9, 11, DMS_UNAVAILABLE, NEVER}} },
    { "frames_stop",      {{SC_OPEN, 5}, {MISS, 2}, {SC_OPEN, 3}},
      {{5.5, 6.9, DMS_UNAVAILABLE, ALWAYS}, {8, 10, DMS_UNAVAILABLE, NEVER}} },
    { "frozen_while_closed", {{SC_OPEN, 5}, {SC_CLOSED, 1}, {FRZ, 3}},
      {{6.8, 9, DMS_UNAVAILABLE, ALWAYS}, {6.8, 9, DMS_OK, NEVER}} },
    /* edges added in round 3 (labels written before the first run) */
    { "closed_1s",        {{SC_OPEN, 5}, {SC_CLOSED, 1}, {SC_OPEN, 5}},          /* one long blink is not drowsiness */
      {{3, 11, DMS_DROWSY, NEVER}, {3, 11, DMS_UNAVAILABLE, NEVER}} },
    { "away_then_closed", {{SC_OPEN, 5}, {SC_AWAY, 4}, {SC_CLOSED, 6}},          /* one warning hands over to the other */
      {{5, 9, DMS_DISTRACTED, SOMETIME}, {9, 15, DMS_DROWSY, SOMETIME}, {13, 15, DMS_DROWSY, ALWAYS}} },
    { "noface_then_back", {{SC_OPEN, 5}, {SC_NOFACE, 4}, {SC_OPEN, 5}},         /* recovers when the driver is back */
      {{5, 9, DMS_DISTRACTED, SOMETIME}, {12, 14, DMS_OK, ALWAYS}} },
    { "cover_while_closed", {{SC_OPEN, 5}, {SC_CLOSED, 5}, {SC_COVER, 3}},       /* camera loss beats a stale warning */
      {{5, 10, DMS_DROWSY, SOMETIME}, {10.5, 12.9, DMS_UNAVAILABLE, ALWAYS}} },
    { "glare_recover",    {{SC_OPEN, 5}, {SC_GLARE, 3}, {SC_OPEN, 4}},
      {{5.5, 7.9, DMS_UNAVAILABLE, ALWAYS}, {9.5, 12, DMS_UNAVAILABLE, NEVER}, {9.5, 12, DMS_OK, SOMETIME}} },
    { "start_with_eyes_closed", {{SC_CLOSED, 6}, {SC_OPEN, 6}},                  /* detector (re)starts mid-drowsiness */
      {{0, 6, DMS_OK, NEVER}, {9, 12, DMS_OK, ALWAYS}} },
    /* detector branches found untaken by gcov (round 4); labels written before the first run */
    { "replayed_bytes",   {{SC_OPEN, 5}, {RPTB, 3}, {SC_OPEN, 4}},              /* same image, counter moving */
      {{5.8, 7.9, DMS_UNAVAILABLE, ALWAYS}, {10, 12, DMS_OK, ALWAYS}} },
    { "stuck_counter",    {{SC_OPEN, 5}, {RPTS, 3}, {SC_OPEN, 4}},              /* new images, counter stuck */
      {{5.8, 7.9, DMS_UNAVAILABLE, ALWAYS}, {10, 12, DMS_OK, ALWAYS}} },
    { "flat_grey",        {{SC_OPEN, 5}, {FLAT, 3}, {SC_OPEN, 4}},              /* fogged lens */
      {{5.5, 7.9, DMS_UNAVAILABLE, ALWAYS}, {10, 12, DMS_OK, ALWAYS}} },
    /* first label said "never OK from 6 s"; that contradicted the designed glance tolerance
       (DET_AWAY_RUN, see glance_1s). Corrected to "no OK once the tolerance has passed"; the warning
       is DISTRACTED (no face found) or, on some faces, UNAVAILABLE (image unusable): both are warnings. */
    { "low_contrast",     {{SC_OPEN, 5}, {LOWC, 4}},                            /* can't find the face */
      {{7.5, 9, DMS_OK, NEVER}} },
    { "empty_seat_first", {{SC_NOFACE, 5}, {SC_OPEN, 6}},                       /* nobody to calibrate on yet */
      {{0, 5, DMS_UNAVAILABLE, ALWAYS}, {8, 11, DMS_OK, ALWAYS}} },
    { "away_right_after_calibration", {{SC_OPEN, 1.5}, {SC_AWAY, 4}, {SC_OPEN, 4}},
      {{2, 5.5, DMS_DISTRACTED, SOMETIME}, {7.5, 9.5, DMS_OK, ALWAYS}} },
    { "frames_stop_10s",  {{SC_OPEN, 5}, {MISS, 10}},                           /* a long outage never flips back to OK */
      {{5.5, 14.9, DMS_UNAVAILABLE, ALWAYS}} },
};

static int run_clip(const struct clip *c, uint32_t seed, int verbose)
{
    struct scene_params p;
    struct det d;
    struct det_out o;
    static uint8_t img[DMS_W * DMS_H];
    uint32_t rng = seed ^ 0xa5a5a5a5u, seq = 0;
    int states[4096], nf = 0;
    double ts[4096];
    scene_random_params(&p, seed);
    det_init(&d);
    double t = 0;
    for (int s = 0; s < 6 && c->segs[s].dur > 0; s++) {
        int frames = (int)(c->segs[s].dur * FPS + 0.5);
        for (int f = 0; f < frames; f++, t += 1.0 / FPS) {
            int st;
            if (c->segs[s].kind == MISS)
                st = det_missing(&d, &o, "no frame");
            else if (c->segs[s].kind == FRZ)
                st = det_step(&d, img, DMS_W, DMS_H, seq, &o);
            else if (c->segs[s].kind == RPTB)
                st = det_step(&d, img, DMS_W, DMS_H, ++seq, &o);
            else if (c->segs[s].kind == RPTS) {
                scene_render(img, DMS_W, DMS_H, SC_OPEN, t, seq, &p, &rng);
                st = det_step(&d, img, DMS_W, DMS_H, seq, &o);
            } else if (c->segs[s].kind == FLAT) {
                memset(img, 128, sizeof img);
                st = det_step(&d, img, DMS_W, DMS_H, ++seq, &o);
            } else if (c->segs[s].kind == LOWC) {
                scene_render(img, DMS_W, DMS_H, SC_OPEN, t, ++seq, &p, &rng);
                for (size_t i = 0; i < sizeof img; i++) img[i] = (uint8_t)(110 + (img[i] - 110) * 15 / 100);
                st = det_step(&d, img, DMS_W, DMS_H, seq, &o);
            }
            else {
                seq++;
                scene_render(img, DMS_W, DMS_H, c->segs[s].kind, t, seq, &p, &rng);
                st = det_step(&d, img, DMS_W, DMS_H, seq, &o);
            }
            ts[nf] = t; states[nf++] = st;
        }
    }
    int ok = 1;
    for (int e = 0; e < 4 && (c->ex[e].t1 > 0); e++) {
        const struct expect *x = &c->ex[e];
        int seen = 0, bad = 0;
        for (int i = 0; i < nf; i++) {
            if (ts[i] < x->t0 - 1e-9 || ts[i] > x->t1 + 1e-9) continue;
            if (states[i] == x->state) seen = 1;
            if (x->mode == ALWAYS && states[i] != x->state) bad = 1;
            if (x->mode == NEVER && states[i] == x->state) bad = 1;
        }
        if (x->mode == SOMETIME && !seen) bad = 1;
        if (bad) {
            ok = 0;
            if (verbose)
                printf("    expectation %d failed (%s %s in [%.1f,%.1f])\n", e,
                       x->mode == ALWAYS ? "always" : x->mode == NEVER ? "never" : "sometime",
                       dms_state_name(x->state), x->t0, x->t1);
        }
    }
    if (!ok && verbose) {
        printf("    timeline:");
        int prev = -1;
        for (int i = 0; i < nf; i++)
            if (states[i] != prev) { printf(" %.1f:%s", ts[i], dms_state_name(states[i])); prev = states[i]; }
        printf("\n");
    }
    return ok;
}

int main(int argc, char **argv)
{
    int seeds = argc > 1 ? atoi(argv[1]) : 25;
    int total = 0, pass = 0;
    for (size_t c = 0; c < sizeof clips / sizeof clips[0]; c++) {
        int cp = 0;
        for (int s = 1; s <= seeds; s++) {
            int ok = run_clip(&clips[c], (uint32_t)(s * 7919 + c), 0);
            if (!ok && cp == s - 1) { printf("  %s seed %d FAILED:\n", clips[c].name, s); run_clip(&clips[c], (uint32_t)(s * 7919 + c), 1); }
            cp += ok;
        }
        printf("CLIP %-22s %d/%d\n", clips[c].name, cp, seeds);
        total += seeds; pass += cp;
    }
    printf("CLIPS TOTAL %d/%d %s\n", pass, total, pass == total ? "PASS" : "FAIL");
    return pass == total ? 0 : 1;
}
