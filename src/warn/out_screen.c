/*
 * Screen backend (Pi 5 HDMI): warnd owns its own full-screen window, above
 * infotainment, and draws the cluster: one tell-tale lamp, one message, and
 * the privacy ring. Infotainment owns nothing here, so its death cannot take
 * the warning with it. No camera pixels ever reach this window: warnd has
 * only the 1-byte state.
 *
 * Built only with `make SCREEN=1` (links libscreen). Software rendering into
 * the window buffer (src/warn/cluster_draw.c): no GPU, no font files.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include "out.h"

#ifndef HAVE_SCREEN
static int scr_init(const char *arg) { (void)arg; fprintf(stderr, "warnd: built without Screen (make SCREEN=1)\n"); return -1; }
static void scr_show(int s, int e, double t) { (void)s; (void)e; (void)t; }
const struct out_backend out_screen = { "screen", scr_init, scr_show, NULL };
#else

#include <stdint.h>
#include <screen/screen.h>
#include <secpol/secpol.h>
#include "cluster_draw.h"

static screen_context_t ctx;
static screen_window_t win;
static int W, H;
static int policy_on;
static int last_state = -1;
static double last_draw;

/* the drawing itself lives in cluster_draw.c (also rendered on the host by tests/render_cluster.c) */
static void draw(int state, int episode)
{
    (void)episode;
    screen_buffer_t buf[2];
    if (screen_get_window_property_pv(win, SCREEN_PROPERTY_RENDER_BUFFERS, (void **)buf)) return;
    void *p = NULL;
    int stride = 0;
    screen_get_buffer_property_pv(buf[0], SCREEN_PROPERTY_POINTER, &p);
    screen_get_buffer_property_iv(buf[0], SCREEN_PROPERTY_STRIDE, &stride);
    if (!p) return;
    struct canvas cv = { p, W, H, stride / 4 };
    cluster_draw(&cv, state, policy_on);
    int r[4] = { 0, 0, W, H };
    screen_post_window(win, buf[0], 1, r, 0);
}

static int scr_init(const char *arg)
{
    (void)arg;
    uint32_t id = 0;
    policy_on = (secpol_get_policy_id(&id) == 0 && id != SECPOL_POLICY_ID_NO_POLICY);
    if (screen_create_context(&ctx, SCREEN_APPLICATION_CONTEXT)) { perror("warnd: screen_create_context"); return -1; }
    int ndisp = 0;
    screen_get_context_property_iv(ctx, SCREEN_PROPERTY_DISPLAY_COUNT, &ndisp);
    if (ndisp < 1) { fprintf(stderr, "warnd: no display\n"); return -1; }
    screen_display_t disp[ndisp];
    screen_get_context_property_pv(ctx, SCREEN_PROPERTY_DISPLAYS, (void **)disp);
    int size[2] = { 1920, 1080 };
    screen_get_display_property_iv(disp[0], SCREEN_PROPERTY_SIZE, size);
    W = size[0]; H = size[1];

    if (screen_create_window(&win, ctx)) { perror("warnd: screen_create_window"); return -1; }
    int usage = SCREEN_USAGE_WRITE | SCREEN_USAGE_NATIVE;
    int fmt = SCREEN_FORMAT_RGBX8888;
    int z = 10000; /* above infotainment */
    screen_set_window_property_iv(win, SCREEN_PROPERTY_USAGE, &usage);
    screen_set_window_property_iv(win, SCREEN_PROPERTY_FORMAT, &fmt);
    screen_set_window_property_iv(win, SCREEN_PROPERTY_SIZE, size);
    screen_set_window_property_iv(win, SCREEN_PROPERTY_BUFFER_SIZE, size);
    screen_set_window_property_iv(win, SCREEN_PROPERTY_ZORDER, &z);
    screen_set_window_property_cv(win, SCREEN_PROPERTY_ID_STRING, 16, "closed-loop-warn");
    if (screen_create_window_buffers(win, 2)) { perror("warnd: screen_create_window_buffers"); return -1; }
    printf("warnd: screen window %dx%d\n", W, H);
    draw(3, 0);
    return 0;
}

static void scr_show(int state, int episode, double t)
{
    last_state = state;
    last_draw = t;
    draw(state, episode);
}

static void scr_tick(int state, int episode, double t)
{
    if (state != last_state || t - last_draw >= 1.0) scr_show(state, episode, t); /* repaint once a second */
}

const struct out_backend out_screen = { "screen", scr_init, scr_show, scr_tick };
#endif
