/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2015-2020, The Linux Foundation. All rights reserved.
 */

#ifndef _NFC_I2C_DRV_H_
#define _NFC_I2C_DRV_H_
#include <linux/i2c.h>

#define NFC_I2C_DRV_STR   "qcom,sn-nci"	/*kept same as dts */
#define NFC_I2C_DEV_ID		"sn-i2c"

struct nfc_dev;

//Interface specific parameters
struct i2c_dev {
	struct i2c_client *client;
	// IRQ parameters
	bool irq_enabled;
	spinlock_t irq_enabled_lock;
	// NFC_IRQ wake-up state
	bool irq_wake_up;
};

#endif //_NFC_I2C_DRV_H_
