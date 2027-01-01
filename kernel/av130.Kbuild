# The AV130 modules were reconstructed with these flags, which keep the
# compiler close to the structure of the vendor's build.
STOCK_CFLAGS := -fno-inline -fno-ipa-icf -fno-toplevel-reorder -fno-ipa-pure-const \
	-fno-ipa-sra -fno-ipa-cp -fno-ipa-modref -fno-ipa-vrp -fno-ipa-bit-cp

AV130_DIRS := isp venc audio npu i2c mmc usb rtc ion net
AV130_MISC := adc_key crypto ddr efuse gpio_keys leds motor pwm_char ramdisk saradc \
	tsensor uio

include $(patsubst %,$(src)/%/av130/Kbuild,$(AV130_DIRS))
include $(patsubst %,$(src)/misc/%/av130/Kbuild,$(AV130_MISC))
include $(src)/sensors/av130/Kbuild
