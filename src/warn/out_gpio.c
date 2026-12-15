/*
 * GPIO backend: a warning LED and an active buzzer, driven through the
 * rpi_gpio resource manager's /dev/gpio/msg node (Pi 5 QSTI image).
 *
 * Usage: warnd -g LED[,BUZZER][@/dev/gpio/msg]      e.g. -g 16,20
 *
 * The message layout below is the public interface of rpi_gpio, as used by
 * QNX's Apache-2.0 client in gitlab.com/qnx/projects/hardware-component-samples
 * (common/rpi_gpio/rpi_gpio.c): an _IO_MSG with mgrid _IOMGR_PRIVATE_BASE+35,
 * subtype SET_SELECT (0) / WRITE (2), then the GPIO number and a value.
 *
 * Patterns (calm by default, insistent only for distraction):
 *   OK           LED off, silent
 *   DROWSY       LED blinks 1 Hz; two beeps when the episode starts, again every 30 s
 *   DISTRACTED   LED steady; a beep every second until the eyes are back
 *   UNAVAILABLE  LED blinks slowly (0.25 s on every 2 s); one beep on entry
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/iomsg.h>
#include <sys/iomgr.h>
#include <sys/neutrino.h>
#include "out.h"

#define GPIO_MGRID      (_IOMGR_PRIVATE_BASE + 35)
#define GPIO_SET_SELECT 0
#define GPIO_WRITE      2
#define GPIO_FUNC_OUT   1

struct gpio_msg {
    struct _io_msg hdr;
    unsigned gpio;
    unsigned value;
};

static int fd = -1, led = -1, buzz = -1;
static int cur_led = -1, cur_buzz = -1;
static int g_state;
static double t_enter;

static int gpio_send(unsigned subtype, int pin, unsigned value)
{
    struct gpio_msg m;
    memset(&m, 0, sizeof m);
    m.hdr.type = _IO_MSG;
    m.hdr.combine_len = sizeof m.hdr;
    m.hdr.mgrid = GPIO_MGRID;
    m.hdr.subtype = subtype;
    m.gpio = (unsigned)pin;
    m.value = value;
    return MsgSend(fd, &m, sizeof m, NULL, 0) == -1 ? -1 : 0;
}

static void set_pin(int pin, int *cur, int on)
{
    if (pin < 0 || *cur == on) return;
    if (gpio_send(GPIO_WRITE, pin, on ? 1u : 0u) == 0) *cur = on;
}

static int gpio_init(const char *arg)
{
    char spec[96];
    const char *path = "/dev/gpio/msg";
    snprintf(spec, sizeof spec, "%s", arg && *arg ? arg : "16,20");
    char *at = strchr(spec, '@');
    if (at) { *at = 0; path = at + 1; }
    led = atoi(spec);
    char *comma = strchr(spec, ',');
    buzz = comma ? atoi(comma + 1) : -1;
    if (led < 0 || led > 27 || buzz > 27) { fprintf(stderr, "warnd: bad gpio spec '%s'\n", arg); return -1; }

    fd = open(path, O_RDWR);
    if (fd < 0) { fprintf(stderr, "warnd: gpio %s: %s\n", path, strerror(errno)); return -1; }
    if (gpio_send(GPIO_SET_SELECT, led, GPIO_FUNC_OUT) ||
        (buzz >= 0 && gpio_send(GPIO_SET_SELECT, buzz, GPIO_FUNC_OUT))) {
        fprintf(stderr, "warnd: gpio setup: %s\n", strerror(errno));
        close(fd); fd = -1;
        return -1;
    }
    set_pin(led, &cur_led, 0);
    set_pin(buzz, &cur_buzz, 0);
    printf("warnd: gpio LED on GPIO%d, buzzer %s%d via %s\n", led, buzz >= 0 ? "on GPIO" : "none ", buzz, path);
    return 0;
}

static void gpio_show(int state, int episode, double t)
{
    (void)episode;
    g_state = state;
    t_enter = t;
}

static void gpio_tick(int state, int episode, double t)
{
    (void)episode;
    if (state != g_state) gpio_show(state, episode, t);
    double dt = t - t_enter, ph;
    int l = 0, b = 0;
    switch (state) {
    case 1: /* DROWSY */
        l = ((long)(dt * 2) % 2) == 0;
        ph = dt - 30.0 * (long)(dt / 30.0);           /* repeat the double beep every 30 s */
        b = (ph < 0.15) || (ph >= 0.30 && ph < 0.45);
        break;
    case 2: /* DISTRACTED */
        l = 1;
        b = (dt - (long)dt) < 0.2;
        break;
    case 3: /* UNAVAILABLE */
        l = (dt - 2.0 * (long)(dt / 2.0)) < 0.25;
        b = dt < 0.3;
        break;
    default:
        break;
    }
    set_pin(led, &cur_led, l);
    set_pin(buzz, &cur_buzz, b);
}

const struct out_backend out_gpio = { "gpio", gpio_init, gpio_show, gpio_tick };
