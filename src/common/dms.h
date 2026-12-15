/*
 * Closed Loop: shared definitions.
 *
 * The whole point of this header is how little it contains. The vision domain
 * may tell the rest of the car exactly one of four things. Nothing else
 * (no pixels, no landmarks, no scores, no sequence numbers) has a wire format.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef CLOSED_LOOP_DMS_H
#define CLOSED_LOOP_DMS_H

#include <stdint.h>

/* Paths. Each is owned by exactly one process type in policy/closed-loop.policy. */
#define DMS_CAM_PATH    "/dev/dms/cam0"   /* camd   (cam_t):  frames, vision_t only      */
#define DMS_CAMCTL_PATH "/dev/dms/camctl" /* camd   (cam_t):  mock-world control, scene_t */
#define DMS_WARN_PATH   "/dev/dms/warn"   /* warnd  (warn_t): 1-byte reports, vision_t   */
#define DMS_STATUS_PATH "/dev/dms/status" /* warnd  (warn_t): read-only text, ivi_t      */

/* The entire vocabulary that leaves the vision domain. */
enum dms_state {
    DMS_OK          = 0,
    DMS_DROWSY      = 1,
    DMS_DISTRACTED  = 2,
    DMS_UNAVAILABLE = 3, /* camera lost, blocked, frozen, or vision silent */
    DMS_NSTATES     = 4
};

static inline const char *dms_state_name(int s)
{
    switch (s) {
    case DMS_OK:          return "OK";
    case DMS_DROWSY:      return "DROWSY";
    case DMS_DISTRACTED:  return "DISTRACTED";
    case DMS_UNAVAILABLE: return "UNAVAILABLE";
    default:              return "?";
    }
}

/* Mock camera frame format (grey, 8 bit). Real sensors are adapted to this. */
#define DMS_W 160
#define DMS_H 120
#define DMS_FRAME_MAGIC 0x4d414344u /* "DCAM" */

struct dms_frame_hdr {
    uint32_t magic;
    uint32_t seq;     /* increments per delivered frame; repeats if the sensor is stuck */
    uint16_t w, h;
    uint32_t flags;
    uint64_t t_ns;    /* camd's CLOCK_MONOTONIC at capture */
};

#define DMS_FRAME_BYTES (sizeof(struct dms_frame_hdr) + DMS_W * DMS_H)

/*
 * Privacy canary. Row 0 of every mock frame carries bytes with the structure
 *   p[i+1] == (p[i] + 37) mod 251
 * An attacker tool finds frames by looking for that *structure*, so no literal
 * marker string exists in any binary or in the attacker's own memory.
 */
#define DMS_CANARY_STEP 37
#define DMS_CANARY_MOD  251
#define DMS_CANARY_RUN  64 /* consecutive bytes that must match */

#endif
