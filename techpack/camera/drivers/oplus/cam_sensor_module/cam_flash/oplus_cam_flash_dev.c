// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2017-2019, The Linux Foundation. All rights reserved.
 *
 * /proc/qcom_flash from the porsche 5.4 oplus camera driver: lets vendor
 * userspace drive the PMIC flash LED directly (0 off, 1 torch, 2 flash,
 * 3 low torch, 6..9 torch strength levels from qcom,flash-level-current).
 */
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/kernel.h>
#include "cam_flash_dev.h"
#include "cam_flash_core.h"
#include "cam_debug_util.h"
#include "oplus_cam_flash_dev.h"

#define FLASH_ON_LEVEL1 6
#define FLASH_ON_LEVEL4 9

static struct cam_flash_ctrl *vendor_flash_ctrl;
static struct proc_dir_entry *vendor_flash_proc;
static int flash_mode;
static int pre_flash_mode;

static void flash_on_off(struct cam_flash_ctrl *flash_ctrl)
{
	struct cam_flash_frame_setting flash_data;
	uint32_t ma = 0;
	int mode = 0;

	if (pre_flash_mode == flash_mode)
		return;
	if (pre_flash_mode == 5 && flash_mode == 0) {
		CAM_ERR(CAM_FLASH, "camera is opened, not setting flashlight off");
		return;
	}
	pre_flash_mode = flash_mode;

	memset(&flash_data, 0, sizeof(flash_data));
	switch (flash_mode) {
	case 0:
		cam_flash_off(flash_ctrl);
		flash_ctrl->flash_state = CAM_FLASH_STATE_INIT;
		return;
	case 1:
		ma = flash_ctrl->flash_current ? flash_ctrl->flash_current : 110;
		break;
	case 2:
		ma = 1000;
		mode = 1;
		break;
	case 3:
		ma = 60;
		break;
	case FLASH_ON_LEVEL1 ... FLASH_ON_LEVEL4:
		if (flash_mode - FLASH_ON_LEVEL1 >= flash_ctrl->flash_level_num)
			return;
		cam_flash_off(flash_ctrl);
		ma = flash_ctrl->flash_level_current[flash_mode - FLASH_ON_LEVEL1];
		break;
	default:
		return;
	}
	flash_data.led_current_ma[0] = ma;
	flash_data.led_current_ma[1] = ma;
	cam_flash_on(flash_ctrl, &flash_data, mode);
}

static ssize_t flash_proc_write(struct file *filp, const char __user *buff,
	size_t len, loff_t *data)
{
	char buf[9] = {0};
	size_t n = min_t(size_t, len, 8);
	int val;

	if (copy_from_user(buf, buff, n))
		return -EFAULT;
	if (kstrtoint(strim(buf), 10, &val))
		return -EINVAL;

	mutex_lock(&vendor_flash_ctrl->flash_mutex);
	flash_mode = val;
	flash_on_off(vendor_flash_ctrl);
	mutex_unlock(&vendor_flash_ctrl->flash_mutex);
	return len;
}

static ssize_t flash_proc_read(struct file *filp, char __user *buff,
	size_t len, loff_t *data)
{
	char value[2] = {0};

	snprintf(value, sizeof(value), "%d", flash_mode);
	return simple_read_from_buffer(buff, len, data, value, 1);
}

static const struct proc_ops flash_proc_ops = {
	.proc_read = flash_proc_read,
	.proc_write = flash_proc_write,
	.proc_lseek = default_llseek,
};

void oplus_cam_flash_proc_init(struct cam_flash_ctrl *fctrl)
{
	/* 5.4 only exposes the PMIC flash (qcom,flash-name = "pmic") */
	if (!fctrl->flash_name || strcmp(fctrl->flash_name, "pmic") ||
		vendor_flash_proc)
		return;

	/* shortcut: index>0 entries (qcom_flashN) and the fswitch sysfs attr of
	 * non-pmic flashes are not ported; porsche has a single pmic flash node.
	 */
	vendor_flash_ctrl = fctrl;
	vendor_flash_proc = proc_create("qcom_flash", 0666, NULL,
		&flash_proc_ops);
	if (!vendor_flash_proc) {
		CAM_ERR(CAM_FLASH, "Couldn't create /proc/qcom_flash");
		vendor_flash_ctrl = NULL;
	}
}

void oplus_cam_flash_proc_remove(struct cam_flash_ctrl *fctrl)
{
	if (fctrl != vendor_flash_ctrl)
		return;
	proc_remove(vendor_flash_proc);
	vendor_flash_proc = NULL;
	vendor_flash_ctrl = NULL;
	flash_mode = 0;
	pre_flash_mode = 0;
}

void oplus_cam_flash_get_dt_data(struct cam_flash_ctrl *fctrl,
	struct device_node *of_node)
{
	int n;

	fctrl->flash_name = NULL;
	of_property_read_string(of_node, "qcom,flash-name", &fctrl->flash_name);
	fctrl->flash_current = 0;
	of_property_read_u32(of_node, "qcom,flash-current",
		&fctrl->flash_current);
	n = of_property_count_u32_elems(of_node, "qcom,flash-level-current");
	fctrl->flash_level_num = clamp(n, 0, MAX_TORCH_STRENGTH_LEVEL);
	if (fctrl->flash_level_num)
		of_property_read_u32_array(of_node, "qcom,flash-level-current",
			fctrl->flash_level_current, fctrl->flash_level_num);
}
