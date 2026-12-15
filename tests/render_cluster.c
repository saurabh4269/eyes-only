/*
 * Render warnd's Pi 5 HDMI cluster (src/warn/cluster_draw.c, the exact code the
 * Screen backend calls) into PNG files on the host, for every state, with and
 * without a policy. Also checks a few pixels so a broken layout fails the test.
 *   render_cluster OUTDIR [W H]
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../src/warn/cluster_draw.h"

static void be32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

static void chunk(FILE *f, const char *type, const uint8_t *d, uint32_t n)
{
    uint8_t h[8];
    be32(h, n); memcpy(h + 4, type, 4);
    fwrite(h, 1, 8, f);
    if (n) fwrite(d, 1, n, f);
    uLong crc = crc32(0, (const Bytef *)type, 4);
    if (n) crc = crc32(crc, d, n);
    be32(h, (uint32_t)crc);
    fwrite(h, 1, 4, f);
}

static int write_png(const char *path, const uint32_t *px, int w, int h)
{
    size_t raw_n = (size_t)h * (1 + 3 * (size_t)w);
    uint8_t *raw = malloc(raw_n), *z = malloc(compressBound(raw_n));
    for (int y = 0; y < h; y++) {
        uint8_t *r = raw + (size_t)y * (1 + 3 * (size_t)w);
        r[0] = 0;
        for (int x = 0; x < w; x++) {
            uint32_t c = px[y * w + x];
            r[1 + 3 * x] = c >> 16; r[2 + 3 * x] = c >> 8; r[3 + 3 * x] = c;
        }
    }
    uLongf zn = compressBound(raw_n);
    if (compress2(z, &zn, raw, raw_n, 9) != Z_OK) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    uint8_t ihdr[13];
    be32(ihdr, w); be32(ihdr + 4, h);
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = ihdr[11] = ihdr[12] = 0;
    chunk(f, "IHDR", ihdr, 13);
    chunk(f, "IDAT", z, (uint32_t)zn);
    chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(raw); free(z);
    return 0;
}

/* how many pixels of exactly colour c in the box */
static long count(const uint32_t *px, int w, int x0, int y0, int x1, int y1, uint32_t c)
{
    long n = 0;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) n += px[y * w + x] == c;
    return n;
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : ".";
    int w = argc > 3 ? atoi(argv[2]) : 1920, h = argc > 3 ? atoi(argv[3]) : 1080;
    uint32_t *px = calloc((size_t)w * h, 4);
    struct canvas cv = { px, w, h, w };
    static const char *names[4] = { "ok", "drowsy", "distracted", "unavailable" };
    static const uint32_t lamp[4] = { 0x2fbf71u, 0xf2a531u, 0xe5484du, 0xf2a531u };
    int fail = 0;
    for (int pol = 1; pol >= 0; pol--)
        for (int s = 0; s < 4; s++) {
            cluster_draw(&cv, s, pol);
            /* the state's own colour is in the tell-tale row, and the ring is green iff a policy is loaded */
            long top = count(px, w, 0, 0, w, h / 8, lamp[s]);
            long ring_g = count(px, w, 0, h * 3 / 4, w / 8, h, 0x2fbf71u);
            long ring_r = count(px, w, 0, h * 3 / 4, w / 8, h, 0xe5484du);
            int ok = top > 50 && (pol ? ring_g > 50 && ring_r == 0 : ring_r > 50 && ring_g == 0);
            printf("RENDER %-11s policy=%d %dx%d tell-tale px=%ld ring green=%ld red=%ld %s\n",
                   names[s], pol, w, h, top, ring_g, ring_r, ok ? "PASS" : "FAIL");
            fail |= !ok;
            char path[512];
            snprintf(path, sizeof path, "%s/pi-screen-%s%s.png", out, pol ? "" : "nopolicy-", names[s]);
            if (pol || s == 0) if (write_png(path, px, w, h)) { perror(path); fail = 1; }
        }
    free(px);
    return fail;
}
