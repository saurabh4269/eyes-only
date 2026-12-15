/* camd real-sensor backend interface. SPDX-License-Identifier: Apache-2.0 */
#ifndef CLOSED_LOOP_CAM_SENSOR_H
#define CLOSED_LOOP_CAM_SENSOR_H
#include <stdint.h>
/* open the camera unit and start the capture thread; 0 ok */
int cam_sensor_start(int unit);
/* wait up to timeout_ms for a frame newer than after_seq; 0 ok, ETIMEDOUT, or EIO (sensor error) */
int cam_sensor_get(uint8_t *grey, uint32_t *seq, uint64_t *t_ns, uint32_t after_seq, int timeout_ms);
#endif
