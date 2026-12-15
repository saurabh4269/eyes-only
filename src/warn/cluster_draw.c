/*
 * Cluster drawing for warnd's own Screen window (Pi 5 HDMI). Same design as
 * the host mirror (host/cluster.html): dark and calm, a row of tell-tales, one
 * warning at a time with a big state word, and the privacy ring.
 * Colours follow the ISO 2575 convention: red = act now, amber = caution,
 * green = fine. No GPU, no font files: primitives and a 5x7 bitmap font.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <math.h>
#include <string.h>
#include "cluster_draw.h"

#define C_BG     0x0b0d10u
#define C_DIAL   0x1d222au
#define C_DIM    0x2b3038u
#define C_CARD   0x0e1115u
#define C_TEXT   0xd8dde3u
#define C_MUTED  0x7d8590u
#define C_GREEN  0x2fbf71u
#define C_GREEN2 0x1f6b47u   /* the calm, dimmed green of the OK state */
#define C_AMBER  0xf2a531u
#define C_RED    0xe5484du

static uint32_t *px;
static int W, H, S;

static void put(int x, int y, uint32_t c) { if (x >= 0 && x < W && y >= 0 && y < H) px[y * S + x] = c; }

static void rect(int x, int y, int w, int h, uint32_t c)
{
    for (int j = y < 0 ? 0 : y; j < y + h && j < H; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < W; i++)
            px[j * S + i] = c;
}

static void frame(int x, int y, int w, int h, int t, uint32_t c)
{
    rect(x, y, w, t, c); rect(x, y + h - t, w, t, c);
    rect(x, y, t, h, c); rect(x + w - t, y, t, h, c);
}

/* disc (r_in = 0) or ring r_in..r_out; dashed: 12 segments, every other one drawn */
static void ring(int cx, int cy, double r_out, double r_in, uint32_t c, int dash)
{
    int R = (int)r_out + 1;
    for (int j = -R; j <= R; j++)
        for (int i = -R; i <= R; i++) {
            double d = sqrt((double)i * i + (double)j * j);
            if (d > r_out || d < r_in) continue;
            if (dash && ((int)((atan2(j, i) + M_PI) / (M_PI / 6))) % 2) continue;
            put(cx + i, cy + j, c);
        }
}

/* ellipse outline of half-axes a, b and stroke t */
static void oval(int cx, int cy, double a, double b, double t, uint32_t c)
{
    for (int j = -(int)b - 1; j <= (int)b + 1; j++)
        for (int i = -(int)a - 1; i <= (int)a + 1; i++) {
            double o = (i * i) / (a * a) + (j * j) / (b * b);
            double n = (i * i) / ((a - t) * (a - t)) + (j * j) / ((b - t) * (b - t));
            if (o <= 1.0 && n >= 1.0) put(cx + i, cy + j, c);
        }
}

/* thick line segment */
static void line(double x0, double y0, double x1, double y1, double t, uint32_t c)
{
    int xa = (int)fmin(x0, x1) - (int)t, xb = (int)fmax(x0, x1) + (int)t;
    int ya = (int)fmin(y0, y1) - (int)t, yb = (int)fmax(y0, y1) + (int)t;
    double dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
    for (int y = ya; y <= yb; y++)
        for (int x = xa; x <= xb; x++) {
            double k = L2 > 0 ? ((x - x0) * dx + (y - y0) * dy) / L2 : 0;
            k = k < 0 ? 0 : k > 1 ? 1 : k;
            double ex = x0 + k * dx - x, ey = y0 + k * dy - y;
            if (ex * ex + ey * ey <= t * t / 4) put(x, y, c);
        }
}

/* ---- 5x7 font, bit 4 = leftmost column; unknown characters advance blank ---- */
static const struct { char c; uint8_t r[7]; } font[] = {
    {'A',{0x0e,0x11,0x11,0x1f,0x11,0x11,0x11}}, {'B',{0x1e,0x11,0x11,0x1e,0x11,0x11,0x1e}},
    {'C',{0x0e,0x11,0x10,0x10,0x10,0x11,0x0e}}, {'D',{0x1e,0x11,0x11,0x11,0x11,0x11,0x1e}},
    {'E',{0x1f,0x10,0x10,0x1e,0x10,0x10,0x1f}}, {'F',{0x1f,0x10,0x10,0x1e,0x10,0x10,0x10}},
    {'G',{0x0e,0x11,0x10,0x17,0x11,0x11,0x0f}}, {'H',{0x11,0x11,0x11,0x1f,0x11,0x11,0x11}},
    {'I',{0x0e,0x04,0x04,0x04,0x04,0x04,0x0e}}, {'J',{0x07,0x02,0x02,0x02,0x02,0x12,0x0c}},
    {'K',{0x11,0x12,0x14,0x18,0x14,0x12,0x11}}, {'L',{0x10,0x10,0x10,0x10,0x10,0x10,0x1f}},
    {'M',{0x11,0x1b,0x15,0x15,0x11,0x11,0x11}}, {'N',{0x11,0x11,0x19,0x15,0x13,0x11,0x11}},
    {'O',{0x0e,0x11,0x11,0x11,0x11,0x11,0x0e}}, {'P',{0x1e,0x11,0x11,0x1e,0x10,0x10,0x10}},
    {'Q',{0x0e,0x11,0x11,0x11,0x15,0x12,0x0d}}, {'R',{0x1e,0x11,0x11,0x1e,0x14,0x12,0x11}},
    {'S',{0x0f,0x10,0x10,0x0e,0x01,0x01,0x1e}}, {'T',{0x1f,0x04,0x04,0x04,0x04,0x04,0x04}},
    {'U',{0x11,0x11,0x11,0x11,0x11,0x11,0x0e}}, {'V',{0x11,0x11,0x11,0x11,0x11,0x0a,0x04}},
    {'W',{0x11,0x11,0x11,0x15,0x15,0x15,0x0a}}, {'X',{0x11,0x11,0x0a,0x04,0x0a,0x11,0x11}},
    {'Y',{0x11,0x11,0x0a,0x04,0x04,0x04,0x04}}, {'Z',{0x1f,0x01,0x02,0x04,0x08,0x10,0x1f}},
    {'-',{0x00,0x00,0x00,0x1f,0x00,0x00,0x00}}, {'.',{0x00,0x00,0x00,0x00,0x00,0x0c,0x0c}},
    {'0',{0x0e,0x11,0x13,0x15,0x19,0x11,0x0e}}, {'5',{0x1f,0x10,0x1e,0x01,0x01,0x11,0x0e}},
    {'8',{0x0e,0x11,0x11,0x0e,0x11,0x11,0x0e}}, {':',{0x00,0x0c,0x0c,0x00,0x0c,0x0c,0x00}},
};

static int text_w(const char *s, int sc) { return (int)strlen(s) * 6 * sc - sc; }

static void text(int x, int y, const char *s, int sc, uint32_t c)
{
    for (; *s; s++, x += 6 * sc)
        for (size_t k = 0; k < sizeof font / sizeof font[0]; k++) {
            if (font[k].c != *s) continue;
            for (int r = 0; r < 7; r++)
                for (int b = 0; b < 5; b++)
                    if (font[k].r[r] & (0x10 >> b)) rect(x + b * sc, y + r * sc, sc, sc, c);
            break;
        }
}

static void text_c(int cx, int y, const char *s, int sc, uint32_t c) { text(cx - text_w(s, sc) / 2, y, s, sc, c); }

/* largest scale <= want at which s fits in width w */
static int fit(const char *s, int want, int w)
{
    while (want > 1 && text_w(s, want) > w) want--;
    return want;
}

/* ---- tell-tale icons in a box of size s centred on (cx, cy) ---- */
enum { IC_EYE, IC_CUP, IC_AWAY, IC_NOCAM };

static void icon(int kind, int cx, int cy, double s, uint32_t c)
{
    double t = s / 11;
    switch (kind) {
    case IC_EYE:
        oval(cx, cy, s * 0.46, s * 0.26, t, c);
        ring(cx, cy, s * 0.12, 0, c, 0);
        break;
    case IC_CUP: {
        double l = cx - s * 0.32, r = cx + s * 0.18, top = cy - s * 0.06, bot = cy + s * 0.34;
        line(l, top, l, bot - s * 0.08, t, c);
        line(r, top, r, bot - s * 0.08, t, c);
        line(l + s * 0.08, bot, r - s * 0.08, bot, t, c);
        line(l, bot - s * 0.08, l + s * 0.08, bot, t, c);
        line(r, bot - s * 0.08, r - s * 0.08, bot, t, c);
        line(l, top, r, top, t, c);
        ring((int)(r + s * 0.1), (int)(cy + s * 0.1), s * 0.13, s * 0.13 - t, c, 0);
        line(cx - s * 0.17, cy - s * 0.42, cx - s * 0.17, cy - s * 0.2, t, c);  /* steam */
        line(cx + s * 0.03, cy - s * 0.42, cx + s * 0.03, cy - s * 0.2, t, c);
        break; }
    case IC_AWAY: /* an eye looking aside, over a road */
        oval(cx, (int)(cy - s * 0.16), s * 0.36, s * 0.18, t, c);
        ring((int)(cx + s * 0.2), (int)(cy - s * 0.16), s * 0.08, 0, c, 0);
        line(cx - s * 0.08, cy + s * 0.12, cx - s * 0.2, cy + s * 0.42, t, c);
        line(cx + s * 0.08, cy + s * 0.12, cx + s * 0.2, cy + s * 0.42, t, c);
        break;
    case IC_NOCAM: {
        double l = cx - s * 0.42, r = cx + s * 0.1, top = cy - s * 0.2, bot = cy + s * 0.2;
        line(l, top, r, top, t, c); line(l, bot, r, bot, t, c);
        line(l, top, l, bot, t, c); line(r, top, r, bot, t, c);
        line(r, cy - s * 0.04, cx + s * 0.42, cy - s * 0.2, t, c);
        line(r, cy + s * 0.04, cx + s * 0.42, cy + s * 0.2, t, c);
        line(cx + s * 0.42, cy - s * 0.2, cx + s * 0.42, cy + s * 0.2, t, c);
        line(cx - s * 0.44, cy - s * 0.42, cx + s * 0.44, cy + s * 0.42, t * 1.2, c);
        break; }
    }
}

void cluster_draw(const struct canvas *cv, int state, int policy_on)
{
    px = cv->px; W = cv->w; H = cv->h; S = cv->stride;
    double u = H / 120.0;                         /* layout unit: 9 px at 1080p */
    int cx = W / 2;

    rect(0, 0, W, H, C_BG);
    /* two quiet dial outlines, as on a real cluster */
    ring((int)(W * 0.11), (int)(H * 0.42), 26 * u, 26 * u - 1.5, C_DIAL, 0);
    ring((int)(W * 0.89), (int)(H * 0.42), 26 * u, 26 * u - 1.5, C_DIAL, 0);

    /* tell-tale row: exactly one lit */
    static const int kinds[4] = { IC_EYE, IC_CUP, IC_AWAY, IC_NOCAM };
    static const uint32_t lit[4] = { C_GREEN, C_AMBER, C_RED, C_AMBER };
    for (int k = 0; k < 4; k++)
        icon(kinds[k], (int)(cx + (k - 1.5) * 9 * u), (int)(6 * u), 7 * u, k == state ? lit[k] : C_DIM);

    /* one card, one state word */
    static const char *word[4] = { "DRIVER MONITOR ACTIVE", "DROWSY", "EYES ON ROAD", "MONITOR UNAVAILABLE" };
    static const char *sub[4]  = { "", "TAKE A BREAK", "LOOK AT THE ROAD", "CAMERA NOT AVAILABLE - DRIVE WITH CARE" };
    int cw = (int)(W * 0.46), ch = (int)(46 * u), x0 = cx - cw / 2, y0 = (int)(H * 0.42 - ch / 2.0);
    if (state == 0) {
        icon(IC_EYE, cx, (int)(H * 0.42 - 2 * u), 14 * u, C_GREEN2);
        int sc = fit(word[0], (int)(u * 0.45), cw);
        text_c(cx, (int)(H * 0.42 + 12 * u), word[0], sc, C_MUTED);
    } else {
        uint32_t c = lit[state];
        rect(x0, y0, cw, ch, C_CARD);
        frame(x0, y0, cw, ch, (int)fmax(2, u / 3), c);
        icon(kinds[state], cx, (int)(y0 + 14 * u), 14 * u, c);
        int sc = fit(word[state], (int)u, cw - (int)(6 * u));
        text_c(cx, (int)(y0 + 26 * u), word[state], sc, C_TEXT);
        int ss = fit(sub[state], (int)fmax(1, u * 0.34), cw - (int)(6 * u));
        text_c(cx, (int)(y0 + 26 * u + 7 * sc + 3 * u), sub[state], ss, state == 2 ? C_RED : C_MUTED);
    }

    /* privacy ring, bottom left: solid green = camera data stays in car */
    int rx = (int)(9 * u), ry = (int)(H - 9 * u);
    uint32_t rc = policy_on ? C_GREEN : C_RED;
    ring(rx, ry, 4.4 * u, 3.6 * u, rc, !policy_on);
    rect((int)(rx - 2 * u), (int)(ry - 1.1 * u), (int)(2.8 * u), (int)(2.2 * u), rc);        /* camera body */
    line(rx + 0.8 * u, ry, rx + 2 * u, ry - 1.1 * u, u * 0.5, rc);                           /* lens */
    line(rx + 0.8 * u, ry, rx + 2 * u, ry + 1.1 * u, u * 0.5, rc);
    int ts = (int)fmax(1, u * 0.34);
    text((int)(rx + 6 * u), (int)(ry - 2.6 * u), policy_on ? "CAMERA DATA STAYS IN CAR" : "CAMERA DATA NOT CONFINED", ts,
         policy_on ? C_TEXT : C_RED);
    text((int)(rx + 6 * u), (int)(ry + 0.8 * u), policy_on ? "QNX SECURITY POLICY ENFORCED" : "NO SECURITY POLICY LOADED",
         (int)fmax(1, u * 0.25), C_MUTED);

    /* footer */
    text_c(cx, (int)(H - 3 * u), "QNX 8.0 - CLOSED LOOP - WARNINGS ONLY", (int)fmax(1, u * 0.22), C_DIM + 0x101010u);
}
