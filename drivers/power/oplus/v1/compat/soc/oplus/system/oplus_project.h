/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Stand-in for the oplus 5.4 <soc/oplus/system/oplus_project.h>, which
 * this tree does not have. Only what the charger stack uses, with the
 * values of the CONFIG_OPLUS_SYSTEM_KERNEL_QCOM variant porsche used.
 */
#ifndef _OPLUS_PROJECT_H_
#define _OPLUS_PROJECT_H_

enum PCB_VERSION {
	UNKNOWN_VERSION = 0,
	PRE_EVB1,
	PRE_EVB2,
	EVB1 = 8,
	EVB2,
	EVB3,
	EVB4,
	EVB5,
	EVB6,
	T0 = 16,
	T1,
	T2,
	T3,
	T4,
	T5,
	T6,
	EVT1 = 24,
	EVT2,
	EVT3,
	EVT4,
	EVT5,
	EVT6,
	DVT1 = 32,
	DVT2,
	DVT3,
	DVT4,
	DVT5,
	DVT6,
	PVT1 = 40,
	PVT2,
	PVT3,
	PVT4,
	PVT5,
	PVT6,
	MP1 = 48,
	MP2,
	MP3,
	MP4,
	MP5,
	MP6,
	PCB_MAX,
};

enum OPLUS_ENG_VERSION {
	OEM_RELEASE             = 0x00,
	AGING                   = 0x01,
	CTA                     = 0x02,
	PERFORMANCE             = 0x03,
	PREVERSION              = 0x04,
	ALL_NET_CMCC_TEST       = 0x05,
	ALL_NET_CMCC_FIELD      = 0x06,
	ALL_NET_CU_TEST         = 0x07,
	ALL_NET_CU_FIELD        = 0x08,
	ALL_NET_CT_TEST         = 0x09,
	ALL_NET_CT_FIELD        = 0x0A,
	HIGH_TEMP_AGING         = 0x0B,
	FACTORY                 = 0x0C,
	CE                      = 0x0D,
	PTCRB                   = 0x0E
};

unsigned int get_eng_version(void);
unsigned int get_project(void);
unsigned int get_PCB_Version(void);

#endif
