/*
 * The driver-facing cluster, drawn in software into a 32-bit 0x00RRGGBB buffer
 * (QNX Screen SCREEN_FORMAT_RGBX8888 on the Pi). Pure C, no Screen calls, so
 * the very same code is rendered on the host for screenshots and tests
 * (tests/render_cluster.c). Inputs are only the 1-byte state and whether a
 * policy is loaded: warnd never has pixels to draw.
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef CLOSED_LOOP_CLUSTER_DRAW_H
#define CLOSED_LOOP_CLUSTER_DRAW_H
#include <stdint.h>

struct canvas {
    uint32_t *px;
    int w, h;
    int stride;   /* in pixels */
};

/* state: 0 OK, 1 DROWSY, 2 DISTRACTED, 3 UNAVAILABLE */
void cluster_draw(const struct canvas *c, int state, int policy_on);

#endif
