// SPDX-License-Identifier: GPL-2.0-only
/*
 * The oplus 5.4 soc/oplus system drivers (boot_mode, oplus_project,
 * device_info) are not in this tree. These stand-ins return what a retail
 * porsche in a normal boot reports.
 */
#include <linux/firmware.h>
#include <soc/oplus/device_info.h>
#include <soc/oplus/system/boot_mode.h>
#include <soc/oplus/system/oplus_project.h>

/* shortcut: no oplus boot_mode, so never charger/factory/RF mode; port it if power-off charging needs it */
int get_boot_mode(void)
{
	return MSM_BOOT_MODE__NORMAL;
}

bool qpnp_is_power_off_charging(void)
{
	return false;
}

bool qpnp_is_charger_reboot(void)
{
	return false;
}

/* retail builds report OEM_RELEASE */
unsigned int get_eng_version(void)
{
	return OEM_RELEASE;
}

/*
 * shortcut: the PCB version lives in the oplus project SMEM data. Only DT
 * opt-ins that porsche does not set (qcom,flash_screen_ctrl_dtsi,
 * qcom,version_judge_support, an undefined qcom,otg_scheme) look at it.
 */
unsigned int get_PCB_Version(void)
{
	return UNKNOWN_VERSION;
}

/* weak like the one in oplus_sensor_devinfo; only the vooc MCU firmware paths use it */
unsigned int __weak get_project(void)
{
	return -1;
}

/* shortcut: no /proc/devinfo here */
int register_device_proc(char *name, char *version, char *vendor)
{
	return 0;
}

int register_devinfo(char *name, struct manufacture_info *info)
{
	return 0;
}

/*
 * 5.4 had this from drivers/base/kernelFwUpdate (CONFIG_OPLUS_FW_UPDATE),
 * which also sent a FIRMWARE= uevent first. Only the vooc MCU firmware
 * update uses it. oplus_vooc.c declares it weak, and an unresolved weak
 * call needs a PLT entry, which vmlinux does not allow.
 */
int request_firmware_select(const struct firmware **firmware_p, const char *name,
			    struct device *device)
{
	return request_firmware(firmware_p, name, device);
}
