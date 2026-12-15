/*
 * Second layer of the policy: custom secpol permissions checked by our resource
 * managers on open(). The first layer is the kernel refusing the channel
 * connection at all (allow X Y:channel connect). With no policy loaded (the
 * "naive" image) every check passes, which is exactly the system we compare to.
 *
 * Policy side (policy/closed-loop.policy):
 *   class dms_cam  { frames control };
 *   class dms_warn { report status };
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef CLOSED_LOOP_PERM_H
#define CLOSED_LOOP_PERM_H

#include <stdio.h>
#include <errno.h>
#include <sys/neutrino.h>
#include <secpol/secpol.h>

static int perm_policy_active;

/* Returns NULL when no policy is loaded (then everything is allowed). */
static inline secpol_permission_t *perm_get(const char *cls, const char *perm)
{
    uint32_t id = 0;
    if (secpol_get_policy_id(&id) != 0 || id == SECPOL_POLICY_ID_NO_POLICY) {
        perm_policy_active = 0;
        return NULL;
    }
    perm_policy_active = 1;
    secpol_permission_t *p = secpol_get_permission(NULL, cls, perm, SECPOL_PERM_STRICT);
    if (!p) {
        fprintf(stderr, "perm: %s:%s not in policy (%d); denying all\n", cls, perm, errno);
    }
    return p;
}

/* 0 = allowed, EPERM = denied */
static inline int perm_check(const struct _msg_info *info, const secpol_permission_t *p)
{
    if (!perm_policy_active)
        return 0;
    if (!p)
        return EPERM;
    return secpol_check_permission(info, secpol_type_id(), p) == 0 ? 0 : EPERM;
}

#endif
