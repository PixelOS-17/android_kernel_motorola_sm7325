# SPDX-License-Identifier: GPL-2.0
# porsche (realme GT2, RMX3312, SM8350 v2.1) on the lahaina 6.18 DT.
# The base goes into vendor_boot, the board overlay into dtbo.
dtb-$(CONFIG_ARCH_QCOM) += porsche-lahaina-v2.1.dtb \
	porsche-21617-lahaina-overlay.dtbo \
	porsche-21617-lahaina-v2.1-overlay.dtbo

DTC_FLAGS += -@
DTC_INCLUDE := $(src)/../../qcom/include $(src)
