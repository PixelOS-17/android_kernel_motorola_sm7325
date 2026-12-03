// SPDX-License-Identifier: GPL-2.0-only
/*
 * oplus display userspace interface, from the porsche 5.4 kernel
 * (techpack/display/oplus), cut down to what the ROM HALs use:
 *
 * /dev/oplus_display: PANEL_IOCTL_SET/GET_HBM (livedisplay sunlight mode),
 * PANEL_IOCTL_SET_DIMLAYER_HBM and PANEL_IOCTL_SET_FP_PRESS (fingerprint HAL).
 *
 * /sys/kernel/oplus_display: fp_state (UDFPS sensor), aod_light_mode_set
 * (sensors HAL), power_status and dynamic_osc_clock (vendor composer), hbm,
 * notify_fppress, panel_serial_number.
 */

#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/kobject.h>
#include <linux/miscdevice.h>
#include <linux/notifier.h>
#include <linux/sysfs.h>
#include <linux/uaccess.h>

#include "dsi_display.h"
#include "dsi_panel.h"
#include "../../../drivers/input/touchscreen/oplus_touchscreen_v2/touchpanel_notify/touchpanel_event_notify.h"

/* must match the ROM's oplus/oplus_display_panel.h */
#define OPLUS_PANEL_IOCTL_BASE		'o'
#define PANEL_IOCTL_SET_HBM		_IOW(OPLUS_PANEL_IOCTL_BASE, 0x0F, unsigned int)
#define PANEL_IOCTL_GET_HBM		_IOWR(OPLUS_PANEL_IOCTL_BASE, 0x10, unsigned int)
#define PANEL_IOCTL_SET_DIMLAYER_HBM	_IOW(OPLUS_PANEL_IOCTL_BASE, 0x1F, unsigned int)
#define PANEL_IOCTL_SET_FP_PRESS	_IOW(OPLUS_PANEL_IOCTL_BASE, 0x29, unsigned int)

/* power_status values, as 5.4 oplus_dsi_support.h; the vendor composer reads them */
enum {
	OPLUS_DISPLAY_POWER_OFF = 0,
	OPLUS_DISPLAY_POWER_DOZE,
	OPLUS_DISPLAY_POWER_ON,
	OPLUS_DISPLAY_POWER_DOZE_SUSPEND,
};

static struct kobject *oplus_display_kobj;
static int fp_x, fp_y, fp_touch_state;
static u32 fp_press;
/* what the composer last wrote: 0 unknown 1 off 2 on 3 doze 4 doze suspend */
static int request_power_status;
static int dynamic_osc_clock = 139600;	/* 5.4 default */

/* run a panel setter with the DSI clocks on */
static int oplus_display_panel_set(int (*set)(struct dsi_panel *, u32), u32 val)
{
	struct dsi_display *display = get_main_display();
	int rc;

	if (!display || !display->panel)
		return -ENODEV;

	mutex_lock(&display->display_lock);
	/* panel off: the setters only store the value, no clocks needed */
	if (!display->panel->panel_initialized) {
		rc = set(display->panel, val);
		goto unlock;
	}

	rc = dsi_display_clk_ctrl(display->dsi_clk_handle, DSI_CORE_CLK,
				  DSI_CLK_ON);
	if (!rc) {
		rc = set(display->panel, val);
		dsi_display_clk_ctrl(display->dsi_clk_handle, DSI_CORE_CLK,
				     DSI_CLK_OFF);
	}
unlock:
	mutex_unlock(&display->display_lock);

	return rc;
}

static int oplus_display_set_hbm_mode(struct dsi_panel *panel, u32 val)
{
	return dsi_panel_set_hbm_mode(panel, val);
}

static int oplus_display_set_hbm(u32 val)
{
	pr_info("oplus_display: hbm %u\n", val);
	return oplus_display_panel_set(oplus_display_set_hbm_mode, val);
}

static int oplus_display_set_dimlayer_hbm(u32 val)
{
	struct dsi_display *display = get_main_display();

	if (!display || !display->panel)
		return -ENODEV;

	/* sde_crtc picks it up with the next frame */
	pr_info("oplus_display: dimlayer_hbm %u\n", val);
	WRITE_ONCE(display->panel->dimlayer_hbm, !!val);
	return 0;
}

/*
 * shortcut: 5.4 hid the pressed icon until this call and forced a commit;
 * here the PLANE_CUST 2 layer itself is the press, which SystemUI only
 * shows on finger down. Port the is_skip gate if the icon shows early.
 */
static int oplus_display_set_fp_press(u32 val)
{
	pr_info("oplus_display: fp press %u\n", val);
	fp_press = !!val;
	return 0;
}

static long oplus_display_ioctl(struct file *file, unsigned int cmd,
				unsigned long arg)
{
	struct dsi_display *display = get_main_display();
	u32 __user *uval = (u32 __user *)arg;
	u32 val;

	if (!display || !display->panel)
		return -ENODEV;

	switch (cmd) {
	case PANEL_IOCTL_GET_HBM:
		return put_user(display->panel->hbm_mode, uval);
	case PANEL_IOCTL_SET_HBM:
	case PANEL_IOCTL_SET_DIMLAYER_HBM:
	case PANEL_IOCTL_SET_FP_PRESS:
		if (get_user(val, uval))
			return -EFAULT;
		break;
	default:
		/* livedisplay falls back on errors (seed, cabc, pwm, dimlayer_bl) */
		return -EINVAL;
	}

	if (cmd == PANEL_IOCTL_SET_HBM)
		return oplus_display_set_hbm(val);
	if (cmd == PANEL_IOCTL_SET_DIMLAYER_HBM)
		return oplus_display_set_dimlayer_hbm(val);
	return oplus_display_set_fp_press(val);
}

static const struct file_operations oplus_display_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = oplus_display_ioctl,
	.compat_ioctl = compat_ptr_ioctl,
};

static struct miscdevice oplus_display_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "oplus_display",
	.fops = &oplus_display_fops,
};

static ssize_t hbm_show(struct kobject *kobj, struct kobj_attribute *attr,
			char *buf)
{
	struct dsi_display *display = get_main_display();

	return sysfs_emit(buf, "%d\n",
			  display && display->panel && display->panel->hbm_mode);
}

static ssize_t hbm_store(struct kobject *kobj, struct kobj_attribute *attr,
			 const char *buf, size_t count)
{
	u32 val;
	int rc = kstrtou32(buf, 0, &val);

	if (!rc)
		rc = oplus_display_set_hbm(val);
	return rc ?: count;
}

static ssize_t notify_fppress_store(struct kobject *kobj,
				    struct kobj_attribute *attr,
				    const char *buf, size_t count)
{
	u32 val;
	int rc = kstrtou32(buf, 0, &val);

	if (!rc)
		rc = oplus_display_set_fp_press(val);
	return rc ?: count;
}

static ssize_t aod_light_mode_set_show(struct kobject *kobj,
				       struct kobj_attribute *attr, char *buf)
{
	struct dsi_display *display = get_main_display();

	if (!display || !display->panel)
		return -ENODEV;
	return sysfs_emit(buf, "%u\n", display->panel->aod_light_mode);
}

static ssize_t aod_light_mode_set_store(struct kobject *kobj,
					struct kobj_attribute *attr,
					const char *buf, size_t count)
{
	u32 val;
	int rc = kstrtou32(buf, 0, &val);

	if (!rc)
		rc = oplus_display_panel_set(dsi_panel_set_aod_light_mode, val);
	return rc ?: count;
}

static int oplus_display_power_status(struct dsi_panel *panel)
{
	if (!panel->panel_initialized)
		return OPLUS_DISPLAY_POWER_OFF;
	if (panel->power_mode == SDE_MODE_DPMS_LP1)
		return OPLUS_DISPLAY_POWER_DOZE;
	if (panel->power_mode == SDE_MODE_DPMS_LP2)
		return OPLUS_DISPLAY_POWER_DOZE_SUSPEND;
	return OPLUS_DISPLAY_POWER_ON;
}

/* the vendor composer only enters doze (connector LP) when this node exists */
static ssize_t power_status_show(struct kobject *kobj,
				 struct kobj_attribute *attr, char *buf)
{
	struct dsi_display *display = get_main_display();
	int status = OPLUS_DISPLAY_POWER_OFF;

	if (display && display->panel)
		status = oplus_display_power_status(display->panel);

	return sysfs_emit(buf, "kernel power :%d   request power :%d\n",
			  status, request_power_status);
}

static ssize_t power_status_store(struct kobject *kobj,
				  struct kobj_attribute *attr,
				  const char *buf, size_t count)
{
	int val = 0;

	/* 5.4 took anything and only kept the value */
	if (sscanf(buf, "%d", &val) == 1 && val != request_power_status) {
		request_power_status = val;
		pr_info("oplus_display: power_status request %d\n", val);
	}
	return count;
}

static ssize_t dynamic_osc_clock_show(struct kobject *kobj,
				      struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", dynamic_osc_clock);
}

static int oplus_display_set_osc_clk(struct dsi_panel *panel, u32 rate)
{
	return dsi_panel_set_osc_clk(panel, rate);
}

/* like 5.4: keep the rate, send it if the panel is on, never fail the write */
static ssize_t dynamic_osc_clock_store(struct kobject *kobj,
				       struct kobj_attribute *attr,
				       const char *buf, size_t count)
{
	int val;

	if (sscanf(buf, "%d", &val) != 1)
		return count;

	dynamic_osc_clock = val;
	pr_info("oplus_display: osc clk %d\n", val);
	oplus_display_panel_set(oplus_display_set_osc_clk, val);
	return count;
}

static ssize_t fp_state_show(struct kobject *kobj, struct kobj_attribute *attr,
			     char *buf)
{
	return sysfs_emit(buf, "%d,%d,%d\n", fp_x, fp_y, fp_touch_state);
}

/* samsung level 2 key, the dvt panel keeps its date behind it */
static int oplus_display_level2_key(struct dsi_panel *panel, u32 unlock)
{
	u8 key[2] = { unlock ? 0x5a : 0xa5, unlock ? 0x5a : 0xa5 };
	int rc = -EINVAL;

	mutex_lock(&panel->panel_lock);
	if (panel->panel_initialized)
		rc = mipi_dsi_dcs_write(&panel->mipi_device, 0xf0, key,
					sizeof(key));
	mutex_unlock(&panel->panel_lock);

	return rc < 0 ? rc : 0;
}

/* 5.4 oplus_display_get_panel_serial_number(), ams662zs01 panels */
static u64 oplus_display_read_serial(struct dsi_display *display)
{
	bool dvt = !strcmp(display->panel->name,
			   "samsung ams662zs01 dvt dsc cmd mode panel");
	size_t len = dvt ? 22 : 11, idx = dvt ? 7 : 4;
	u8 reg = dvt ? 0xd8 : 0xa1, buf[22] = { 0 }, *d = buf + idx;
	int i, rc;

	for (i = 0; i < 5; i++) {
		if (dvt)
			oplus_display_panel_set(oplus_display_level2_key, 1);
		rc = dsi_display_read_panel_reg(display, reg, buf, len);
		if (dvt)
			oplus_display_panel_set(oplus_display_level2_key, 0);

		/* year 0 (2011) is a bad read, retry like 5.4 */
		if (rc > 0 && d[0] >> 4)
			return (u64)(d[0] >> 4) << 56 | (u64)(d[0] & 0x0f) << 48 |
			       (u64)(d[1] & 0x1f) << 40 | (u64)(d[2] & 0x1f) << 32 |
			       (u64)(d[3] & 0x3f) << 24 | (u64)(d[4] & 0x3f) << 16 |
			       (u64)d[5] << 8 | d[6];
		msleep(20);
	}

	return 0;
}

static ssize_t panel_serial_number_show(struct kobject *kobj,
					struct kobj_attribute *attr, char *buf)
{
	static u64 serial;	/* read once, like 5.4 */
	struct dsi_display *display = get_main_display();

	if (!display || !display->panel)
		return -ENODEV;

	if (!serial)
		serial = oplus_display_read_serial(display);
	if (!serial)
		return -EIO;

	return sysfs_emit(buf, "Get panel serial number: %llx\n", serial);
}

static struct kobj_attribute hbm_attr = __ATTR_RW(hbm);
/* 0644 like 5.4, init chowns it and a writer may open it O_RDWR */
static struct kobj_attribute notify_fppress_attr =
	__ATTR(notify_fppress, 0644, NULL, notify_fppress_store);
static struct kobj_attribute aod_light_mode_set_attr =
	__ATTR_RW(aod_light_mode_set);
static struct kobj_attribute fp_state_attr = __ATTR_RO(fp_state);
static struct kobj_attribute panel_serial_number_attr =
	__ATTR_RO(panel_serial_number);
static struct kobj_attribute power_status_attr = __ATTR_RW(power_status);
static struct kobj_attribute dynamic_osc_clock_attr =
	__ATTR_RW(dynamic_osc_clock);

static struct attribute *oplus_display_attrs[] = {
	&hbm_attr.attr,
	&notify_fppress_attr.attr,
	&aod_light_mode_set_attr.attr,
	&fp_state_attr.attr,
	&panel_serial_number_attr.attr,
	&power_status_attr.attr,
	&dynamic_osc_clock_attr.attr,
	NULL,
};

static const struct attribute_group oplus_display_attr_group = {
	.attrs = oplus_display_attrs,
};

/* the touch panel reports finger down/up on the fingerprint area */
static int oplus_display_tp_event(struct notifier_block *nb,
				  unsigned long action, void *data)
{
	struct touchpanel_event *event = data;

	if (action != EVENT_ACTION_FOR_FINGPRINT || !event)
		return NOTIFY_DONE;

	fp_x = event->x;
	fp_y = event->y;
	fp_touch_state = event->touch_state;
	sysfs_notify(oplus_display_kobj, NULL, fp_state_attr.attr.name);

	return NOTIFY_DONE;
}

static struct notifier_block oplus_display_tp_nb = {
	.notifier_call = oplus_display_tp_event,
};

void oplus_display_init(void)
{
	int rc;

	rc = misc_register(&oplus_display_misc);
	if (rc)
		pr_err("oplus_display: failed to register the device, rc=%d\n", rc);

	oplus_display_kobj = kobject_create_and_add("oplus_display", kernel_kobj);
	if (!oplus_display_kobj ||
	    sysfs_create_group(oplus_display_kobj, &oplus_display_attr_group)) {
		pr_err("oplus_display: failed to create the sysfs nodes\n");
		return;
	}

	if (IS_ENABLED(CONFIG_TOUCHPANEL_NOTIFY)) {
		rc = touchpanel_event_register_notifier(&oplus_display_tp_nb);
		if (rc)
			pr_err("oplus_display: failed to register the touch notifier, rc=%d\n",
			       rc);
	}
}
