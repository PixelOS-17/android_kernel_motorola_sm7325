/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Stand-in for the oplus 5.4 <soc/oplus/system/boot_mode.h>, which this
 * tree does not have. Only what the charger stack uses.
 */
#ifndef _OPLUS_BOOT_MODE_H
#define _OPLUS_BOOT_MODE_H

#include <linux/types.h>

enum {
	MSM_BOOT_MODE__NORMAL,
	MSM_BOOT_MODE__FASTBOOT,
	MSM_BOOT_MODE__RECOVERY,
	MSM_BOOT_MODE__FACTORY,
	MSM_BOOT_MODE__RF,
	MSM_BOOT_MODE__WLAN,
	MSM_BOOT_MODE__MOS,
	MSM_BOOT_MODE__CHARGE,
	MSM_BOOT_MODE__SILENCE,
	MSM_BOOT_MODE__SAU,
	MSM_BOOT_MODE__AGING = 998,
	MSM_BOOT_MODE__SAFE = 999,
};

int get_boot_mode(void);
bool qpnp_is_power_off_charging(void);
bool qpnp_is_charger_reboot(void);

#endif
