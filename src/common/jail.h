/*
 * Jail a pixel-holding process into a directory of the path space (normally
 * /dev/dms) with QNX chroot. Afterwards only paths under it resolve: /cam0,
 * /warn. /dev/shmem, consoles, /proc, every other server: gone.
 * Needs the chroot ability with subrange 0 (stay inside the current root);
 * the policy never grants subrange 1 (which would allow escaping with ///).
 * With a policy loaded, failure is fatal (fail closed). Without a policy (the
 * naive image) a non-root process cannot chroot; it carries on unjailed.
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef CLOSED_LOOP_JAIL_H
#define CLOSED_LOOP_JAIL_H
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <secpol/secpol.h>

/* returns 1 if jailed, 0 if not (naive only); exits on failure under a policy */
static inline int jail_into(const char *dir, const char *who)
{
    uint32_t id = 0;
    int policy = (secpol_get_policy_id(&id) == 0 && id != SECPOL_POLICY_ID_NO_POLICY);
    if (chroot(dir) == 0 && chdir("/") == 0)
        return 1;
    if (policy) {
        fprintf(stderr, "%s: chroot(%s) failed: %s; refusing to run unconfined\n", who, dir, strerror(errno));
        exit(1);
    }
    fprintf(stderr, "%s: chroot(%s) not possible without a policy (%s); running unjailed\n",
            who, dir, strerror(errno));
    return 0;
}
#endif
