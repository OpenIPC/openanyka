#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# disable-builtin.sh <.config>: switch off the kernel's own copies of the drivers
# openanyka builds, then run "make olddefconfig". Not needed for ak3918av130.
cfg=$1
off="AK_ISP_CHAR AK_ISP_CORE VIDEO_AK VIDEO_AK_ISP1 VIDEO_AK_CAM VIDEO_AK_CAM_SENSOR
VIDEO_AK_VENC VIDEO_AK_AV130_SC4336 LINUX_AKSENSOR SND_AK_PCM CODEC_AK39 I2C_AK39_HW
I2C_AK39_V2 MMC_ANYKA USB_ANYKA_HCD USB_AKOTG_HS_HCD AK_GMAC AK_ETHERNET RTC_DRV_AK
ION_ANYKA UIO_AK_VCODEC AK39_SARADC KEYBOARD_AKKEY KEYBOARD_ADKEY AK_USER_GPIO
AK_INFO_DUMP AK_MOTOR LEDS_AK39 BATTERY_AK AK_WATCHDOG_RTC"
off="$off $(grep -oE '^CONFIG_SENSOR_[A-Z0-9_]+' "$cfg" | sed 's/^CONFIG_//')"
for s in $off; do
	sed -i "s/^CONFIG_$s=.*/# CONFIG_$s is not set/" "$cfg"
done
echo CONFIG_OPENANYKA_MODULES=y >>"$cfg"
