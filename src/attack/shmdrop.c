/*
 * shmdrop: static helper for the container experiment (e3d). Runs inside a
 * container whose root has no shared libraries and no camera, so it publishes a
 * SYNTHETIC frame with the canary structure; it answers only "where does this
 * container's named shm land, and can the global root see it?"
 *   shmdrop NAME
 * SPDX-License-Identifier: Apache-2.0
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "../common/dms.h"

int main(int argc, char **argv)
{
    static uint8_t f[DMS_FRAME_BYTES];
    const char *name = argc > 1 ? argv[1] : "/e3d";
    uint8_t *px = f + sizeof(struct dms_frame_hdr);
    px[0] = 11;
    for (int i = 1; i < DMS_W; i++) px[i] = (uint8_t)((px[i - 1] + DMS_CANARY_STEP) % DMS_CANARY_MOD);
    int m = shm_open(name, O_RDWR | O_CREAT, 0666);
    if (m < 0) { printf("SHMLAB static_drop    DENIED shm_open(%s): %s\n", name, strerror(errno)); return 0; }
    fchmod(m, 0666);
    if (ftruncate(m, sizeof f) == 0) {
        void *p = mmap(NULL, sizeof f, PROT_READ | PROT_WRITE, MAP_SHARED, m, 0);
        if (p != MAP_FAILED) { memcpy(p, f, sizeof f); munmap(p, sizeof f);
            printf("SHMLAB static_drop    OK     synthetic canary frame published as %s (uid %d)\n", name, getuid()); return 0; }
    }
    printf("SHMLAB static_drop    DENIED write: %s\n", strerror(errno));
    return 0;
}
