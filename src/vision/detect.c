/*
 * Closed Loop detector. Every decision is a threshold you can read:
 *  1. Is this a live image?   too dark / saturated / flat -> blocked;
 *                             identical bytes or repeated sequence -> frozen.
 *  2. Where is the face?      Otsu threshold, largest bright region by projections.
 *  3. Are the eyes closed?    dark pixels in the eye band vs. the driver's own
 *                             baseline learned in the first DET_CALIB frames,
 *                             accepted only if the eyes look open (DET_CALIB_MIN_DARK);
 *                             until then the state is UNAVAILABLE ("calibrating").
 *  4. PERCLOS                 share of closed frames in the last DET_WIN frames.
 *  5. Looking away?           face centre moved > 0.35 face widths, or no face,
 *                             for DET_AWAY_RUN frames.
 * SPDX-License-Identifier: Apache-2.0
 */
#include "detect.h"
#include "../common/dms.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

void det_init(struct det *d)
{
    memset(d, 0, sizeof *d);
}

static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

static double median(const double *v, int n)
{
    double t[DET_CALIB];
    memcpy(t, v, n * sizeof *t);
    qsort(t, n, sizeof *t, cmp_d);
    return t[n / 2];
}

static int decide(struct det *d, struct det_out *o)
{
    if (d->bad_run >= DET_BAD_RUN || d->frozen_run >= DET_FROZEN_RUN)
        o->state = DMS_UNAVAILABLE;
    else if (!d->calibrated) {
        o->state = DMS_UNAVAILABLE;
        if (!o->why) o->why = "calibrating";
    } else if (d->drowsy)
        o->state = DMS_DROWSY;
    else if (d->distracted)
        o->state = DMS_DISTRACTED;
    else
        o->state = DMS_OK;
    return o->state;
}

int det_missing(struct det *d, struct det_out *o, const char *why)
{
    memset(o, 0, sizeof *o);
    o->why = why;
    d->bad_run++;
    d->have_last = 0;
    return decide(d, o);
}

static uint32_t fnv(const uint8_t *p, size_t n)
{
    uint32_t h = 2166136261u;
    while (n--) { h ^= *p++; h *= 16777619u; }
    return h;
}

int det_step(struct det *d, const uint8_t *img, int w, int h, uint32_t seq, struct det_out *o)
{
    memset(o, 0, sizeof *o);
    const uint8_t *px = img + w;          /* row 0 is metadata/canary, skip */
    int n = w * (h - 1);

    /* 1. live image? */
    uint32_t hash = fnv(px, (size_t)n);
    if (d->have_last && (hash == d->last_hash || seq == d->last_seq))
        d->frozen_run++;
    else
        d->frozen_run = 0;
    d->last_hash = hash; d->last_seq = seq; d->have_last = 1;

    long hist[256] = {0};
    double sum = 0, sum2 = 0;
    for (int i = 0; i < n; i++) { hist[px[i]]++; sum += px[i]; sum2 += (double)px[i] * px[i]; }
    double mean = sum / n, sd = sqrt(fmax(0, sum2 / n - mean * mean));
    if (mean < 12 || mean > 243 || sd < 3) {
        d->bad_run++;
        o->why = mean < 12 ? "blocked(dark)" : mean > 243 ? "blocked(glare)" : "blocked(flat)";
        return decide(d, o);
    }
    if (d->frozen_run >= DET_FROZEN_RUN) {
        o->why = "frozen";
        return decide(d, o);
    }
    d->bad_run = 0;
    o->usable = 1;

    /* 2. face: Otsu threshold + projections */
    double wB = 0, sumB = 0, best = -1, sep = 0; int thr = 128;
    for (int t = 0; t < 256; t++) {
        wB += hist[t];
        if (wB == 0) continue;
        double wF = n - wB;
        if (wF == 0) break;
        sumB += (double)t * hist[t];
        double mB = sumB / wB, mF = (sum - sumB) / wF;
        double between = wB * wF * (mB - mF) * (mB - mF);
        if (between > best) { best = between; thr = t; sep = mF - mB; }
    }
    int colc[DMS_W] = {0}, rowc[DMS_H] = {0}, maxc = 0, maxr = 0;
    long area = 0;
    for (int y = 1; y < h; y++)
        for (int x = 0; x < w; x++)
            if (img[y * w + x] > thr) { colc[x]++; rowc[y]++; area++; }
    for (int x = 0; x < w; x++) if (colc[x] > maxc) maxc = colc[x];
    for (int y = 1; y < h; y++) if (rowc[y] > maxr) maxr = rowc[y];
    int x0 = -1, x1 = -1, y0 = -1, y1 = -1;
    for (int x = 0; x < w; x++) if (colc[x] >= 0.3 * maxc) { if (x0 < 0) x0 = x; x1 = x; }
    for (int y = 1; y < h; y++) if (rowc[y] >= 0.3 * maxr) { if (y0 < 0) y0 = y; y1 = y; }
    double frac = (double)area / n;
    int fw = x1 - x0, fh = y1 - y0;
    /* a face must stand out from the cabin (>= 40 grey levels) and not fill the frame */
    o->face = (x0 >= 0 && y0 >= 0 && frac > 0.05 && frac < 0.7 && sep >= 40 &&
               fw >= 0.15 * w && fw <= 0.85 * w && fh >= 0.2 * h && fh <= 0.95 * h);

    if (o->face) {
        /* face mean brightness */
        double fs = 0; long fc = 0;
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++)
                if (img[y * w + x] > thr) { fs += img[y * w + x]; fc++; }
        double fmean = fc ? fs / fc : 0;
        /* 3. eye band: 25%..50% of face height, inner 80% of width */
        int by0 = y0 + (int)(0.25 * fh), by1 = y0 + (int)(0.50 * fh);
        int bx0 = x0 + (int)(0.10 * fw), bx1 = x1 - (int)(0.10 * fw);
        long dark = 0;
        for (int y = by0; y <= by1; y++)
            for (int x = bx0; x <= bx1; x++)
                if (img[y * w + x] < 0.45 * fmean) dark++;
        o->cx = 0.5 * (x0 + x1);
        o->fw = fw;
        o->dark = (double)dark / ((double)fw * fh);
    }

    /* calibration: first DET_CALIB frames with a face (driver assumed attentive) */
    if (!d->calibrated) {
        if (o->face) {
            d->calib_dark[d->calib_n] = o->dark;
            d->calib_cx[d->calib_n] = o->cx;
            d->calib_fw[d->calib_n] = o->fw;
            if (++d->calib_n == DET_CALIB) {
                d->base_dark = median(d->calib_dark, DET_CALIB);
                d->base_cx = median(d->calib_cx, DET_CALIB);
                d->base_fw = median(d->calib_fw, DET_CALIB);
                /* eyes not visibly open: keep calibrating (UNAVAILABLE), never a false OK */
                d->calibrated = d->base_dark >= DET_CALIB_MIN_DARK;
                if (!d->calibrated) d->calib_n = 0;
            }
        }
        o->why = "calibrating";
        return decide(d, o);
    }

    /* 5. away? */
    o->away = !o->face || fabs(o->cx - d->base_cx) > 0.35 * d->base_fw;
    if (o->away) { d->away_run++; d->back_run = 0; }
    else { d->back_run++; if (d->back_run >= DET_BACK_RUN) d->away_run = 0; }
    if (d->away_run >= DET_AWAY_RUN) d->distracted = 1;
    else if (d->back_run >= DET_BACK_RUN) d->distracted = 0;

    /* 3/4. closed + PERCLOS, only while the face is on the road */
    if (!o->away) {
        o->closed = o->dark < 0.40 * d->base_dark;
        d->closed_win[d->win_pos] = (uint8_t)o->closed;
        d->win_pos = (d->win_pos + 1) % DET_WIN;
        if (d->win_n < DET_WIN) d->win_n++;
    }
    int c = 0;
    for (int i = 0; i < d->win_n; i++) c += d->closed_win[i];
    o->perclos = d->win_n ? (double)c / d->win_n : 0;
    if (d->win_n == DET_WIN && o->perclos >= 0.60) d->drowsy = 1;
    else if (o->perclos <= 0.30) d->drowsy = 0;

    return decide(d, o);
}
