// SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2020 OPlus. All rights reserved.
 */
#include <linux/uaccess.h>
#include <linux/of.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/platform_device.h>
#include <linux/io.h>
#include <linux/string.h>

#include "oplus_nfc.h"

#define NFC_CHIPSET_VERSION (0x1)

static char current_chipset[32];
static bool support_nfc = false;



bool is_nfc_support(void)
{
	return support_nfc;
}

bool is_support_chip(chip_type chip)
{
	bool ret = false;
	const char* target_chipset;

	if (!support_nfc)
	{
		pr_err("%s, nfc not supported, or oplus_nfc has not started", __func__);
		return false;
	}

	switch(chip) {
	case NQ330:
		target_chipset = "NQ330";
		break;
	case SN100T:
		target_chipset = "SN100T|SN110T|SN220T|SN220U|PN560";
		break;
	case SN100F:
		target_chipset = "SN100F";
		break;
	case ST21H:
		target_chipset = "ST21H|ST54H";
		break;
	case ST54H:
		target_chipset = "ST54H";
		break;
	case PN557:
		target_chipset = "PN557";
		break;
	default:
		target_chipset = "UNKNOWN";
		break;
	}

	if (strstr(target_chipset, current_chipset) != NULL) {
		ret = true;
	}

	pr_err("oplus_nfc target_chipset = %s, current_chipset = %s \n", target_chipset, current_chipset);
	return ret;
}
EXPORT_SYMBOL(is_support_chip);

static int nfc_read_func(struct seq_file *s, void *v)
{
	void *p = s->private;

	switch((long)(p)) {
	case NFC_CHIPSET_VERSION:
		seq_printf(s, "%s", current_chipset);
		break;
	default:
		seq_printf(s, "not support\n");
		break;
	}

	return 0;
}

static int nfc_open(struct inode *inode, struct file *file)
{
	return single_open(file, nfc_read_func, pde_data(inode));
}

static const struct proc_ops nfc_info_fops = {
	.proc_open    = nfc_open,
	.proc_read    = seq_read,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};

static int oplus_nfc_probe(struct platform_device *pdev)
{
	struct device* dev;
	struct property *prop;
	const char *chipset_node = NULL;
	struct proc_dir_entry *p_entry;
	static struct proc_dir_entry *nfc_info = NULL;

	pr_err("enter %s", __func__);
	dev = &pdev->dev;
	if (!dev)
	{
		pr_err("%s, no device", __func__);
		goto error_init;
	}
	/*
	 * shortcut: no oplus_project (get_project()) in this tree, so take the
	 * first "chipset-<project>" property; all porsche variants (21617,
	 * 216B2, 216B3) are "SN100T". Port oplus_project if a variant differs.
	 */
	for_each_property_of_node(dev->of_node, prop) {
		if (strstarts(prop->name, "chipset-") &&
		    !of_property_read_string(dev->of_node, prop->name, &chipset_node)) {
			pr_info("%s, %s = %s", __func__, prop->name, chipset_node);
			break;
		}
		chipset_node = NULL;
	}

	if (!chipset_node) {
		snprintf(current_chipset, sizeof(current_chipset), "NULL");
	} else {
		strscpy(current_chipset, chipset_node, sizeof(current_chipset));
		support_nfc = true;
	}

	nfc_info = proc_mkdir("oplus_nfc", NULL);
	if (!nfc_info)
	{
		pr_err("%s, make oplus_nfc dir fail", __func__);
		goto error_init;
	}

	p_entry = proc_create_data("chipset", S_IRUGO, nfc_info, &nfc_info_fops, (uint32_t *)(NFC_CHIPSET_VERSION));
	if (!p_entry)
	{
		pr_err("%s, make chipset node fail", __func__);
		goto error_init;
	}

	return 0;

error_init:
	pr_err("%s error_init", __func__);
	remove_proc_entry("oplus_nfc", NULL);
	return -ENOENT;
}

static void oplus_nfc_remove(struct platform_device *pdev)
{
	remove_proc_entry("oplus_nfc", NULL);
}

static const struct of_device_id onc[] = {
	{.compatible = "oplus-nfc-chipset", },
	{},
};

MODULE_DEVICE_TABLE(of, onc);

static struct platform_driver oplus_nfc_driver = {
	.probe  = oplus_nfc_probe,
	.remove = oplus_nfc_remove,
	.driver = {
		.name = "oplus-nfc-chipset",
		.of_match_table = of_match_ptr(onc),
	},
};

static int __init oplus_nfc_init(void)
{
	pr_err("enter %s", __func__);
	return platform_driver_register(&oplus_nfc_driver);
}

subsys_initcall(oplus_nfc_init);

static void __exit oplus_nfc_exit(void)
{
	platform_driver_unregister(&oplus_nfc_driver);
}
module_exit(oplus_nfc_exit);

MODULE_DESCRIPTION("OPLUS nfc chipset version");
MODULE_LICENSE("GPL v2");
