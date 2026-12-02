/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _OPLUS_CAM_FLASH_DEV_H_
#define _OPLUS_CAM_FLASH_DEV_H_

#include "cam_flash_dev.h"

void oplus_cam_flash_proc_init(struct cam_flash_ctrl *fctrl);
void oplus_cam_flash_proc_remove(struct cam_flash_ctrl *fctrl);
void oplus_cam_flash_get_dt_data(struct cam_flash_ctrl *fctrl,
	struct device_node *of_node);

#endif /* _OPLUS_CAM_FLASH_DEV_H_ */
