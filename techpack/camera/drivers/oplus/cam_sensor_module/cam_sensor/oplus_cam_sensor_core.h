/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Minimal port of the oplus (realme) sensor probe extensions from the
 * porsche 5.4 kernel: pseudo chip-id override and vendor-id matching used by
 * the porsche sensor module binaries, Sony DPC table, and the OEM sensor
 * opcodes the vendor camera HAL issues.
 */
#ifndef _OPLUS_CAM_SENSOR_CORE_H_
#define _OPLUS_CAM_SENSOR_CORE_H_

#include "cam_sensor_dev.h"

int32_t oplus_cam_sensor_driver_cmd(struct cam_sensor_ctrl_t *s_ctrl,
	void *arg);
int oplus_sensor_sony_get_dpc_data(struct cam_sensor_ctrl_t *s_ctrl);
uint32_t cam_override_chipid(struct cam_sensor_ctrl_t *s_ctrl);
int cam_sensor_match_id_oem(struct cam_sensor_ctrl_t *s_ctrl,
	uint32_t chip_id);
int32_t cam_sensor_update_id_info(struct cam_cmd_probe *probe_info,
	struct cam_sensor_ctrl_t *s_ctrl);

#endif /* _OPLUS_CAM_SENSOR_CORE_H_ */
