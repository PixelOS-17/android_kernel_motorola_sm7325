// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2017-2020, The Linux Foundation. All rights reserved.
 *
 * Minimal port of the oplus sensor probe extensions from the porsche 5.4
 * kernel (techpack/camera/drivers/oplus/.../oplus_cam_sensor_core.c).
 */
#include <linux/uaccess.h>
#include <linux/slab.h>
#include "cam_sensor_core.h"
#include "cam_sensor_i2c.h"
#include "cam_sensor_io.h"
#include "cam_debug_util.h"
#include "oplus_cam_sensor_core.h"

static struct sony_dfct_tbl_t sony_dfct_tbl;

static int oplus_cam_oem_io_cmd(struct cam_sensor_ctrl_t *s_ctrl,
	struct cam_control *cmd)
{
	struct cam_oem_rw_ctl oem_ctl;
	struct camera_io_master oem_io_master_info;
	struct cam_sensor_cci_client oem_cci_client;
	struct cam_oem_i2c_reg_array *cam_regs = NULL;
	struct cam_sensor_i2c_reg_setting write_setting;
	size_t regs_size;
	int i, rc = 0;

	BUILD_BUG_ON(sizeof(struct cam_oem_i2c_reg_array) !=
		sizeof(struct cam_sensor_i2c_reg_array));
	if (copy_from_user(&oem_ctl, u64_to_user_ptr(cmd->handle),
		sizeof(oem_ctl)))
		return -EFAULT;

	if (s_ctrl->io_master_info.master_type != CCI_MASTER ||
		!s_ctrl->io_master_info.cci_client)
		return -EINVAL;

	if (oem_ctl.num_bytes > 0) {
		regs_size = sizeof(*cam_regs) * oem_ctl.num_bytes;
		cam_regs = kzalloc(regs_size, GFP_KERNEL);
		if (!cam_regs)
			return -ENOMEM;
		if (copy_from_user(cam_regs,
			u64_to_user_ptr(oem_ctl.cam_regs_ptr), regs_size)) {
			rc = -EFAULT;
			goto free_cam_regs;
		}
	}

	memcpy(&oem_io_master_info, &s_ctrl->io_master_info,
		sizeof(oem_io_master_info));
	memcpy(&oem_cci_client, s_ctrl->io_master_info.cci_client,
		sizeof(oem_cci_client));
	oem_io_master_info.cci_client = &oem_cci_client;
	if (oem_ctl.slave_addr != 0)
		oem_cci_client.sid = oem_ctl.slave_addr >> 1;

	switch (oem_ctl.cmd_code) {
	case CAM_OEM_CMD_READ_DEV:
		for (i = 0; i < oem_ctl.num_bytes; i++)
			rc |= cam_cci_i2c_read(&oem_cci_client,
				cam_regs[i].reg_addr, &cam_regs[i].reg_data,
				oem_ctl.reg_addr_type, oem_ctl.reg_data_type);
		if (rc < 0) {
			CAM_ERR(CAM_SENSOR, "OEM read failed, sensor id 0x%x",
				s_ctrl->sensordata->slave_info.sensor_id);
			goto free_cam_regs;
		}
		if (cam_regs && copy_to_user(u64_to_user_ptr(oem_ctl.cam_regs_ptr),
			cam_regs, sizeof(*cam_regs) * oem_ctl.num_bytes))
			rc = -EFAULT;
		break;
	case CAM_OEM_CMD_WRITE_DEV:
		if (!cam_regs) {
			rc = -EINVAL;
			break;
		}
		write_setting.addr_type = oem_ctl.reg_addr_type;
		write_setting.data_type = oem_ctl.reg_data_type;
		write_setting.size = oem_ctl.num_bytes;
		write_setting.delay = 0;
		/* same layout as cam_sensor_i2c_reg_array (addr, data, delay, mask) */
		write_setting.reg_setting =
			(struct cam_sensor_i2c_reg_array *)cam_regs;
		rc = cam_cci_i2c_write_table(&oem_io_master_info, &write_setting);
		if (rc < 0)
			CAM_ERR(CAM_SENSOR, "OEM write failed, sensor id 0x%x",
				s_ctrl->sensordata->slave_info.sensor_id);
		break;
	case CAM_OEM_OIS_CALIB:
		/* no-op in the 5.4 oplus driver as well */
		break;
	default:
		CAM_ERR(CAM_SENSOR, "Unknown OEM cmd %d", oem_ctl.cmd_code);
		break;
	}

free_cam_regs:
	kfree(cam_regs);
	return rc;
}

int32_t oplus_cam_sensor_driver_cmd(struct cam_sensor_ctrl_t *s_ctrl,
	void *arg)
{
	struct cam_control *cmd = (struct cam_control *)arg;
	int rc = 0;

	switch (cmd->op_code) {
	case CAM_OEM_IO_CMD:
		rc = oplus_cam_oem_io_cmd(s_ctrl, cmd);
		break;
	case CAM_OEM_GET_ID:
		if (copy_to_user(u64_to_user_ptr(cmd->handle),
			&s_ctrl->soc_info.index, sizeof(uint32_t)))
			CAM_ERR(CAM_SENSOR, "copy camera id to user fail");
		break;
	case CAM_GET_DPC_DATA:
		if (copy_to_user(u64_to_user_ptr(cmd->handle), &sony_dfct_tbl,
			sizeof(sony_dfct_tbl)))
			rc = -EFAULT;
		break;
	default:
		CAM_ERR(CAM_SENSOR, "Invalid Opcode: %d", cmd->op_code);
		rc = -EINVAL;
		break;
	}

	return rc;
}

int32_t cam_sensor_update_id_info(struct cam_cmd_probe *probe_info,
	struct cam_sensor_ctrl_t *s_ctrl)
{
	struct cam_camera_id_info *id = &s_ctrl->sensordata->id_info;

	id->sensor_slave_addr = probe_info->reserved;
	id->sensor_id_reg_addr = probe_info->reg_addr;
	id->sensor_id_mask = probe_info->data_mask;
	id->sensor_id = probe_info->expected_data;
	id->sensor_addr_type = probe_info->addr_type;
	id->sensor_data_type = probe_info->data_type;

	CAM_DBG(CAM_SENSOR,
		"vendor_slave_addr: 0x%x, vendor_id_addr: 0x%x, vendor_id: 0x%x, vendor_mask: 0x%x",
		id->sensor_slave_addr, id->sensor_id_reg_addr,
		id->sensor_id, id->sensor_id_mask);
	return 0;
}

/*
 * The porsche sensor module binaries use pseudo chip ids for second-source
 * IMX766 / OV08D10 modules; pick one from the module EEPROM like 5.4 did.
 */
uint32_t cam_override_chipid(struct cam_sensor_ctrl_t *s_ctrl)
{
	uint32_t ee_id = 0, chipid = 0;
	struct cam_sensor_cci_client ee_cci_client;
	struct cam_camera_slave_info *slave_info =
		&s_ctrl->sensordata->slave_info;
	const uint8_t IMX766_EEPROM_SID = (0xA2 >> 1);
	const uint8_t IMX766_EEPROM_VCMID_ADDR = 0x0A;
	const uint8_t IMX766_SECOND_SOURCE_VCMID = 0xE9;
	const uint32_t IMX766_FIRST_SOURCE_CHIPID = 0x766F;
	const uint32_t IMX766_SECOND_SOURCE_CHIPID = 0x766E;
	const uint8_t OV08D10_EEPROM_SID = (0xA2 >> 1);
	const uint8_t OV08D10_EEPROM_MODULEID_ADDR = 0x00;
	const uint8_t OV08D10_SECOND_SOURCE_MODULEID = 0x01;
	const uint32_t OV08D10_FIRST_SOURCE_CHIPID = 0x5647;
	const uint32_t OV08D10_SECOND_SOURCE_CHIPID = 0x5646;
	bool is_imx766 = slave_info->sensor_id == IMX766_FIRST_SOURCE_CHIPID ||
		slave_info->sensor_id == IMX766_SECOND_SOURCE_CHIPID;
	bool is_ov08d10 = slave_info->sensor_id == OV08D10_FIRST_SOURCE_CHIPID ||
		slave_info->sensor_id == OV08D10_SECOND_SOURCE_CHIPID;

	if ((is_imx766 || is_ov08d10) &&
		s_ctrl->io_master_info.master_type == CCI_MASTER) {
		memcpy(&ee_cci_client, s_ctrl->io_master_info.cci_client,
			sizeof(ee_cci_client));
		ee_cci_client.sid = is_imx766 ? IMX766_EEPROM_SID :
			OV08D10_EEPROM_SID;
		cam_cci_i2c_read(&ee_cci_client,
			is_imx766 ? IMX766_EEPROM_VCMID_ADDR :
			OV08D10_EEPROM_MODULEID_ADDR,
			&ee_id, CAMERA_SENSOR_I2C_TYPE_WORD,
			CAMERA_SENSOR_I2C_TYPE_BYTE);
		CAM_INFO(CAM_SENSOR, "%s module id 0x%x, sensor id 0x%x",
			is_imx766 ? "imx766" : "ov08d10", ee_id,
			slave_info->sensor_id);
		/* first-source id is the fallback, as in 5.4 */
		if (is_imx766)
			chipid = (ee_id == IMX766_SECOND_SOURCE_VCMID) ?
				IMX766_SECOND_SOURCE_CHIPID :
				IMX766_FIRST_SOURCE_CHIPID;
		else
			chipid = (ee_id == OV08D10_SECOND_SOURCE_MODULEID) ?
				OV08D10_SECOND_SOURCE_CHIPID :
				OV08D10_FIRST_SOURCE_CHIPID;
	} else {
		camera_io_dev_read(&s_ctrl->io_master_info,
			slave_info->sensor_id_reg_addr, &chipid,
			s_ctrl->sensor_probe_addr_type,
			s_ctrl->sensor_probe_data_type);
	}
	return chipid;
}

/* Pick the module bin matching the sensor revision (vendor id register). */
int cam_sensor_match_id_oem(struct cam_sensor_ctrl_t *s_ctrl, uint32_t chip_id)
{
	struct cam_camera_id_info *id = &s_ctrl->sensordata->id_info;
	uint32_t vendor_id = 0;

	if (chip_id == 0x766 || chip_id == 0x766E || chip_id == 0x766F) {
		camera_io_dev_read(&s_ctrl->io_master_info,
			id->sensor_id_reg_addr, &vendor_id,
			id->sensor_addr_type, CAMERA_SENSOR_I2C_TYPE_BYTE);
		CAM_INFO(CAM_SENSOR,
			"vendor_id_addr=0x%x vendor_id: 0x%x expected 0x%x",
			id->sensor_id_reg_addr, vendor_id, id->sensor_id);
		/* vendor id < 1: old module, >= 1: 0.91/1.0 module */
		if (vendor_id < 1)
			return id->sensor_id < 2 ? 0 : -1;
		return id->sensor_id >= 9 ? 0 : -1;
	}

	if (chip_id == 0x789) {
		camera_io_dev_read(&s_ctrl->io_master_info,
			id->sensor_id_reg_addr, &vendor_id,
			id->sensor_addr_type, CAMERA_SENSOR_I2C_TYPE_BYTE);
		if ((vendor_id >> 4) == 0)
			return id->sensor_id == 0 ? 0 : -1;
		if ((vendor_id >> 4) == 1)
			return id->sensor_id == 1 ? 0 : -1;
	}
	return 0;
}

static int sony_read_retry(struct cam_sensor_ctrl_t *s_ctrl, uint32_t addr,
	uint32_t *val, enum camera_sensor_i2c_type data_type)
{
	int i, rc = -EIO;

	for (i = 0; i < 5 && rc; i++) {
		*val = 0;
		rc = camera_io_dev_read(&s_ctrl->io_master_info, addr, val,
			CAMERA_SENSOR_I2C_TYPE_WORD, data_type);
	}
	return rc;
}

static void sony_read_dfct(struct cam_sensor_ctrl_t *s_ctrl, int num,
	int addr, int *out)
{
	uint32_t data_h, data_l, dfct_data, h, v;
	int j;

	for (j = 0; j < num; j++) {
		sony_read_retry(s_ctrl, addr, &data_h, CAMERA_SENSOR_I2C_TYPE_WORD);
		sony_read_retry(s_ctrl, addr + 2, &data_l,
			CAMERA_SENSOR_I2C_TYPE_WORD);
		dfct_data = (data_h << 16) | data_l;
		h = (dfct_data & (H_DATA_MASK >> j % 8)) >> (19 - j % 8);
		v = (dfct_data & (V_DATA_MASK >> j % 8)) >> (7 - j % 8);
		out[j] = ((h & 0x1FFF) << V_ADDR_SHIFT) | (v & 0x0FFF);
		addr = addr + 3 + ((j + 1) % 8 == 0);
	}
}

/* Static defect table of the Sony front sensor (imx471), read at probe. */
int oplus_sensor_sony_get_dpc_data(struct cam_sensor_ctrl_t *s_ctrl)
{
	uint32_t val = 0;
	int fd_num = 0, sg_num = 0;

	memset(&sony_dfct_tbl, 0, sizeof(sony_dfct_tbl));

	if (!sony_read_retry(s_ctrl, FD_DFCT_NUM_ADDR, &val,
		CAMERA_SENSOR_I2C_TYPE_BYTE))
		fd_num = min_t(int, val & 0x07, FD_DFCT_MAX_NUM);
	if (!sony_read_retry(s_ctrl, SG_DFCT_NUM_ADDR, &val,
		CAMERA_SENSOR_I2C_TYPE_WORD))
		sg_num = min_t(int, val & 0x01FF, SG_DFCT_MAX_NUM);

	sony_dfct_tbl.fd_dfct_num = fd_num;
	sony_dfct_tbl.sg_dfct_num = sg_num;
	sony_read_dfct(s_ctrl, fd_num, FD_DFCT_ADDR, sony_dfct_tbl.fd_dfct_addr);
	sony_read_dfct(s_ctrl, sg_num, SG_DFCT_ADDR, sony_dfct_tbl.sg_dfct_addr);
	CAM_INFO(CAM_SENSOR, "sony dpc: fd_dfct_num = %d, sg_dfct_num = %d",
		fd_num, sg_num);
	return 0;
}
