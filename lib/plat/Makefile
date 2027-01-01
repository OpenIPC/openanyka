# SPDX-License-Identifier: MIT
#
# make SOC=ak3918av130 CROSS_COMPILE=arm-openipc-linux-musleabi- [O=dir] [VENDOR_LIBS=dir]
#
# Builds the libplat libraries in O, by default out/<soc>, each as .so and .a.
# make SOC=ak3918av130 install DESTDIR=...

SOC ?= ak3918av130
O ?= out/$(SOC)
PREFIX ?= /usr

ifneq ($(SOC),ak3918av130)
$(error SOC=$(SOC) is not one of: ak3918av130)
endif

CC := $(CROSS_COMPILE)gcc
AR := $(CROSS_COMPILE)ar

CPPFLAGS += -D_GNU_SOURCE -D__CHIP_AK3918AV130_SERIES -Iinclude
# The libraries were reconstructed with these flags, which keep the compiler
# close to the structure of the vendor's build.
override CFLAGS += -std=gnu99 -mcpu=arm926ej-s -marm -mfloat-abi=soft -O2 -fPIC -fcommon \
	-fno-builtin -fno-inline -fkeep-static-functions -fno-ipa-icf -fno-toplevel-reorder \
	-fno-ipa-sra -fno-ipa-cp -fno-ipa-pure-const \
	-Werror=implicit-function-declaration -Werror=incompatible-pointer-types \
	-Werror=int-conversion
LDLIBS += -lm -pthread -lrt -ldl

LIBS := amp_msg common dbg isp_sdk log mem nne npu osal thread timer uuid vi vpss
# These call Anyka's closed libakaudiofilter, ai and ao by way of vqe. Point
# VENDOR_LIBS at the SDK's platform/lib to build them.
VENDOR := ai ao audio_detect audio_effect vqe
ifneq ($(VENDOR_LIBS),)
LIBS += $(VENDOR)
endif

# the other libplat libraries each one calls
DEPS_ai := audio_detect common dbg log mem osal thread vqe
DEPS_amp_msg := log osal
DEPS_ao := common dbg log mem osal thread vqe
DEPS_audio_detect := common dbg log mem thread
DEPS_audio_effect := audio_detect common dbg log mem thread
DEPS_common := dbg log mem osal thread
DEPS_dbg := common log
DEPS_isp_sdk :=
DEPS_log := common osal
DEPS_mem := common log osal thread
DEPS_nne := common log mem npu osal
DEPS_npu := common log nne thread
DEPS_osal := common log
DEPS_thread := log osal
DEPS_timer := osal
DEPS_uuid := common log mem osal
DEPS_vi := common dbg log mem thread vpss
DEPS_vpss := common dbg isp_sdk log mem thread vi
DEPS_vqe := common dbg log mem osal thread

EXT_audio_detect := -lakaudiofilter
EXT_audio_effect := -lakaudiofilter
EXT_vqe := -lakaudiofilter
EXT_ai := -lakaudiofilter
EXT_ao := -lakaudiofilter

# every library is libplat_<directory>, except the SDK's libak_nne
$(foreach lib,$(LIBS) $(VENDOR),$(eval NAME_$(lib) := libplat_$(lib)))
NAME_nne := libak_nne

HEADERS := $(wildcard include/*.h)
comma := ,
VENDOR_FLAGS := $(if $(VENDOR_LIBS),-L$(VENDOR_LIBS) -Wl$(comma)-rpath-link$(comma)$(VENDOR_LIBS))

.PHONY: all clean install
.DELETE_ON_ERROR:
all: $(foreach lib,$(LIBS),$(O)/$(NAME_$(lib)).so $(O)/$(NAME_$(lib)).a)

$(O)/obj/%.o: %.c $(HEADERS) Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

define library
OBJS_$(1) := $$(patsubst %.c,$(O)/obj/%.o,$$(wildcard $(1)/*.c))

$(O)/$(NAME_$(1)).a: $$(OBJS_$(1))
	rm -f $$@
	$(AR) rcsD $$@ $$^

# The libraries call each other in circles, so each is linked twice: first alone,
# giving the others something to link against, then for good with nothing left
# undefined.
$(O)/stub/$(NAME_$(1)).so: $$(OBJS_$(1))
	@mkdir -p $$(@D)
	$(CC) -shared -Wl,-soname,$(NAME_$(1)).so -o $$@ $$^

$(O)/$(NAME_$(1)).so: $$(OBJS_$(1)) $$(foreach dep,$$(DEPS_$(1)),$(O)/stub/$$(NAME_$$(dep)).so)
	$(CC) -shared -Wl,-soname,$(NAME_$(1)).so $(LDFLAGS) -o $$@ $$(OBJS_$(1)) \
		-L$(O)/stub $$(foreach dep,$$(DEPS_$(1)),-l$$(NAME_$$(dep):lib%=%)) \
		$(VENDOR_FLAGS) $$(EXT_$(1)) \
		-Wl,-z,defs $(LDLIBS)
endef
$(foreach lib,$(LIBS),$(eval $(call library,$(lib))))

install: all
	install -d $(DESTDIR)$(PREFIX)/lib
	install -m 644 $(foreach lib,$(LIBS),$(O)/$(NAME_$(lib)).so) $(DESTDIR)$(PREFIX)/lib/

clean:
	rm -rf $(O)
