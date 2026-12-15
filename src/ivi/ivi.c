/*
 * ivi: stand-in infotainment (type ivi_t, runs as root). Big, networked,
 * updated often: assume it gets compromised. It shows media and mirrors the
 * DMS status as a secondary banner. It is NOT the warning path: warnd is.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "../common/dms.h"

static const char *tracks[] = { "Highway Song", "Night Drive", "Coastal Road", "Rain on Glass" };

int main(void)
{
    char last[64] = "";
    printf("IVI| infotainment started pid=%d uid=%d\n", getpid(), getuid());
    fflush(stdout);
    for (unsigned n = 0;; n++) {
        char buf[64] = "DMS (status unavailable)\n";
        int fd = open(DMS_STATUS_PATH, O_RDONLY);
        if (fd >= 0) {
            ssize_t r = read(fd, buf, sizeof buf - 1);
            buf[r > 0 ? r : 0] = 0;
            close(fd);
        }
        buf[strcspn(buf, "\n")] = 0;
        if (strcmp(buf, last) != 0 || n % 10 == 0) {
            printf("IVI| now playing \"%s\" | banner: %s\n", tracks[(n / 40) % 4], buf);
            fflush(stdout);
            strcpy(last, buf);
        }
        usleep(500 * 1000);
    }
}
