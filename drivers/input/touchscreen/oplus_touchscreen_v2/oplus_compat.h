/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Stand-ins for the oplus 5.4 "soc/oplus" system headers (device_info.h,
 * boot_mode.h), which this 6.18 tree does not have.
 */
#ifndef _OPLUS_TP_COMPAT_H_
#define _OPLUS_TP_COMPAT_H_

#include <linux/device.h>
#include <linux/firmware.h>
#include <linux/gpio.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>

#define INFO_LEN 24

/* 5.4 of_get_named_gpio_flags() returned the raw 2nd cell (0x2002 = IRQF_TRIGGER_FALLING | IRQF_ONESHOT) */
static inline int of_get_named_gpio_flags(const struct device_node *np,
		const char *propname, int index, u32 *flags)
{
	struct of_phandle_args args;

	if (flags)
		*flags = 0;
	if (!of_parse_phandle_with_args(np, propname, "#gpio-cells", index, &args)) {
		if (flags && args.args_count > 1)
			*flags = args.args[1];
		of_node_put(args.np);
	}
	return of_get_named_gpio(np, propname, index);
}

static inline void oplus_tp_gpio_free(void *gpio)
{
	gpio_free((unsigned long)gpio);
}

/* devm_gpio_request() is gone; devm_gpio_request_one() would also set a direction */
static inline int devm_gpio_request(struct device *dev, unsigned int gpio, const char *label)
{
	int ret = gpio_request(gpio, label);

	if (ret)
		return ret;
	return devm_add_action_or_reset(dev, oplus_tp_gpio_free, (void *)(unsigned long)gpio);
}

struct manufacture_info {
	char name[INFO_LEN];
	char *version;
	char *manufacture;
	char *fw_path;
};

/* shortcut: no /proc/devinfo/tp, add one if an oplus devinfo driver gets ported */
static inline int register_device_proc(char *name, char *version, char *vendor)
{
	return 0;
}

static inline int register_devinfo(char *name, struct manufacture_info *info)
{
	return 0;
}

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

/* 5.4 drivers/base/kernelFwUpdate: a KOBJ_CHANGE uevent plus request_firmware(); the uevent is dropped */
static inline int request_firmware_select(const struct firmware **firmware_p,
		const char *name, struct device *device)
{
	return request_firmware(firmware_p, name, device);
}

/* shortcut: always normal boot (no factory/charger-only detection) */
static inline int get_boot_mode(void)
{
	return MSM_BOOT_MODE__NORMAL;
}

#endif /* _OPLUS_TP_COMPAT_H_ */
