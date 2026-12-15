/*
 * Synthetic driver scene for the mock camera (QEMU has no camera).
 * Portable C: also compiled on the host for the labelled-clip tests.
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef CLOSED_LOOP_SCENE_H
#define CLOSED_LOOP_SCENE_H

#include <stdint.h>

enum scene_kind {
    SC_OPEN = 0,  /* attentive, normal short blinks          */
    SC_CLOSED,    /* eyes closed                              */
    SC_DROWSY,    /* slow, long blinks (eyes mostly closed)   */
    SC_AWAY,      /* head turned: face shifted to the side    */
    SC_NOFACE,    /* nobody / face out of view                */
    SC_COVER,     /* lens covered: near-black                 */
    SC_GLARE,     /* saturated                                */
    SC_NKINDS
};

struct scene_params {
    int    face_cx, face_cy;  /* face centre, pixels */
    int    face_rx, face_ry;  /* face semi-axes      */
    int    skin;              /* face brightness     */
    int    bg;                /* background level    */
    int    noise;             /* +/- uniform noise   */
    double blink_period_s;    /* attentive blink interval */
    double blink_len_s;       /* attentive blink length   */
    double blink_phase_s;
};

const char *scene_kind_name(int k);
int scene_kind_parse(const char *s); /* -1 if unknown */
void scene_default_params(struct scene_params *p);
/* Randomise geometry/lighting from a seed (used by the clip tests). */
void scene_random_params(struct scene_params *p, uint32_t seed);
/* Eye openness 0..1 the scene shows at time t. */
double scene_openness(int kind, double t, const struct scene_params *p);
/* Render one w*h grey frame. Row 0 carries the privacy canary for seq. */
void scene_render(uint8_t *img, int w, int h, int kind, double t, uint32_t seq,
                  const struct scene_params *p, uint32_t *rng);

#endif
