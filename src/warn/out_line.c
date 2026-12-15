/* Line backend: one text line per change + 1 Hz refresh. SPDX-License-Identifier: Apache-2.0 */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "out.h"
#include "../common/dms.h"

static int fd = -1;
static double last_refresh;

static void emit(const char *kind, int state, int episode, double t)
{
    char line[160];
    int n = snprintf(line, sizeof line, "CLUSTER %s t=%.1f state=%s episode=%d msg=\"%s\"\r\n",
                     kind, t, dms_state_name(state), episode, out_message(state));
    if (fd >= 0 && write(fd, line, (size_t)n) < 0) { /* device gone; keep going */ }
}

static int line_init(const char *arg)
{
    fd = open(arg, O_WRONLY | O_NOCTTY);
    if (fd < 0) { perror(arg); return -1; }
    return 0;
}

static void line_show(int state, int episode, double t) { emit("SHOW", state, episode, t); last_refresh = t; }

static void line_tick(int state, int episode, double t)
{
    if (t - last_refresh >= 1.0) { emit("TICK", state, episode, t); last_refresh = t; }
}

const struct out_backend out_line = { "line", line_init, line_show, line_tick };
