/* Synthetic driver scene. SPDX-License-Identifier: Apache-2.0 */
#include "scene.h"
#include "dms.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

static const char *names[SC_NKINDS] = {
    "open", "closed", "drowsy", "away", "noface", "cover", "glare"
};

const char *scene_kind_name(int k)
{
    return (k >= 0 && k < SC_NKINDS) ? names[k] : "?";
}

int scene_kind_parse(const char *s)
{
    for (int i = 0; i < SC_NKINDS; i++) {
        size_t n = strlen(names[i]);
        if (strncmp(s, names[i], n) == 0 && (s[n] == 0 || s[n] == '\n' || s[n] == ' '))
            return i;
    }
    return -1;
}

void scene_default_params(struct scene_params *p)
{
    p->face_cx = DMS_W / 2;
    p->face_cy = DMS_H / 2 + 4;
    p->face_rx = 34;
    p->face_ry = 44;
    p->skin = 175;
    p->bg = 55;
    p->noise = 6;
    p->blink_period_s = 3.7;
    p->blink_len_s = 0.15;
    p->blink_phase_s = 0.9;
}

static uint32_t xs(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}

void scene_random_params(struct scene_params *p, uint32_t seed)
{
    uint32_t r = seed * 2654435761u + 1;
    scene_default_params(p);
    p->face_cx += (int)(xs(&r) % 31) - 15;
    p->face_cy += (int)(xs(&r) % 17) - 8;
    double sc = 0.85 + (xs(&r) % 31) / 100.0;           /* 0.85 .. 1.15 */
    p->face_rx = (int)(p->face_rx * sc);
    p->face_ry = (int)(p->face_ry * sc);
    p->skin = 140 + (int)(xs(&r) % 61);                  /* 140 .. 200 */
    p->bg = 30 + (int)(xs(&r) % 51);                     /* 30 .. 80 */
    p->noise = 3 + (int)(xs(&r) % 8);                    /* 3 .. 10 */
    p->blink_period_s = 2.5 + (xs(&r) % 26) / 10.0;      /* 2.5 .. 5.0 s */
    p->blink_len_s = 0.10 + (xs(&r) % 16) / 100.0;       /* 0.10 .. 0.25 s */
    p->blink_phase_s = (xs(&r) % 100) / 30.0;
}

double scene_openness(int kind, double t, const struct scene_params *p)
{
    switch (kind) {
    case SC_OPEN:
    case SC_AWAY: {
        double ph = fmod(t + p->blink_phase_s, p->blink_period_s);
        return ph < p->blink_len_s ? 0.05 : 1.0;
    }
    case SC_CLOSED:
        return 0.05;
    case SC_DROWSY: { /* 1.6 s cycle, eyes closed for 1.2 s of it */
        double ph = fmod(t, 1.6);
        return ph < 1.2 ? 0.05 : 0.9;
    }
    default:
        return 1.0;
    }
}

static int clamp8(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

void scene_render(uint8_t *img, int w, int h, int kind, double t, uint32_t seq,
                  const struct scene_params *p, uint32_t *rng)
{
    int cx = p->face_cx, cy = p->face_cy;
    int face = (kind != SC_NOFACE && kind != SC_COVER && kind != SC_GLARE);
    if (kind == SC_AWAY)
        cx += (int)(w * 0.30); /* head turned towards the side window */
    double open = scene_openness(kind, t, p);

    double erx = 0.22 * p->face_rx, ery = 0.13 * p->face_ry * open;
    if (ery < 0.6) ery = 0.6;
    double ex[2] = { cx - 0.40 * p->face_rx, cx + 0.40 * p->face_rx };
    if (kind == SC_AWAY) ex[0] = cx - 0.15 * p->face_rx; /* far eye hidden by profile */
    double ey = cy - 0.20 * p->face_ry;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int v;
            int n = (int)(xs(rng) % (unsigned)(2 * p->noise + 1)) - p->noise;
            if (kind == SC_COVER) { img[y * w + x] = (uint8_t)clamp8(4 + n / 3); continue; }
            if (kind == SC_GLARE) { img[y * w + x] = (uint8_t)clamp8(251 + n / 3); continue; }
            v = p->bg + (y * 20) / h;
            if (face) {
                double dx = (x - cx) / (double)p->face_rx, dy = (y - cy) / (double)p->face_ry;
                double r2 = dx * dx + dy * dy;
                if (r2 <= 1.0) {
                    v = (int)(p->skin * (1.0 - 0.12 * r2));
                    /* eyes */
                    for (int e = 0; e < 2; e++) {
                        if (kind == SC_AWAY && e == 1) continue;
                        double ddx = (x - ex[e]) / erx, ddy = (y - ey) / ery;
                        if (ddx * ddx + ddy * ddy <= 1.0) v = 35;
                    }
                    /* brows (lighter than eyes), mouth */
                    if (fabs(y - (ey - 0.17 * p->face_ry)) < 1.5 &&
                        (fabs(x - ex[0]) < erx * 1.1 || (kind != SC_AWAY && fabs(x - ex[1]) < erx * 1.1)))
                        v = (int)(p->skin * 0.72);
                    if (fabs(y - (cy + 0.48 * p->face_ry)) < 1.2 && abs(x - cx) < 0.3 * p->face_rx)
                        v = (int)(p->skin * 0.6);
                }
            }
            img[y * w + x] = (uint8_t)clamp8(v + n);
        }
    }
    /* privacy canary in row 0 (see dms.h) */
    for (int x = 0; x < w; x++)
        img[x] = (uint8_t)((seq * 13u + (uint32_t)DMS_CANARY_STEP * (uint32_t)x) % DMS_CANARY_MOD);
}
