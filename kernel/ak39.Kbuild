# The drivers both ISP generations use.
AK39_DIRS := audio venc gpio i2c mmc usb rtc ion

include $(patsubst %,$(src)/%/ak39/Kbuild,$(AK39_DIRS))
include $(src)/misc/keys/ak39/Kbuild

# drivers no chip's kernel configuration enables: EXTRA="motor leds ..."
ifneq ($(EXTRA),)
include $(patsubst %,$(src)/misc/%/ak39/Kbuild,$(EXTRA))
endif
