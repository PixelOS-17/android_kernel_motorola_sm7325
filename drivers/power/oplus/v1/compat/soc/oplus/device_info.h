/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Stand-in for the oplus 5.4 <soc/oplus/device_info.h>, which this tree
 * does not have. Only what the charger stack uses.
 */
#ifndef _DEVICE_INFO_H
#define _DEVICE_INFO_H

#define INFO_LEN  24

struct manufacture_info {
	char name[INFO_LEN];
	char *version;
	char *manufacture;
	char *fw_path;
};

int register_device_proc(char *name, char *version, char *vendor);
int register_devinfo(char *name, struct manufacture_info *info);

#endif  /*_DEVICE_INFO_H*/
