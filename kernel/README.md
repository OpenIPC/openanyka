# Kernel modules

For Linux 4.4.302, OpenIPC's `anyka-ak3918ev300` tree.

## Build

The kernel has to leave these drivers to the modules:

```sh
patch -p1 -d <linux> < docs/linux-4.4-openanyka.patch
tools/disable-builtin.sh <linux>/.config         # not needed for ak3918av130
make -C <linux> ARCH=arm olddefconfig
# ak3918av130: set CONFIG_OPENANYKA_MODULES=y
# build the kernel, then the modules:
make -C <linux> M=$PWD/kernel SOC=ak3918ev300 ARCH=arm \
    CROSS_COMPILE=arm-openipc-linux-musleabi- modules
```

`tools/build-all.sh` builds every chip against a directory of configured
kernels.

| Option | Effect |
|---|---|
| `SNS="<name> ..."` | build these sensor drivers only |
| `EXTRA="motor leds battery rtc_wdt adkeys crypto"` | ISP v1 and v2: drivers no chip's kernel configuration enables |
| `FAST=1` | AV130: the fast-boot `ak_isp`; it needs `vfs_sys_unlink`, which only the vendor's kernel exports |

Machine code, L2, clocks, pin control, interrupts, timers, serial ports, SPI and
SPI flash, the top watchdog and reset stay built into the kernel.

## Load order

The camera host looks for the sensor when it loads, so the sensor drivers must
be there first. `sensor_sc1135_*` accepts any chip ID: load it last.

- **ISP v2:** `ak_ion`, `i2c-ak39` (EV330, EV331: also `i2c-ak39-v2`),
  `ak_isp`, sensors, `ak_sensor`, `ak_camera`, `uio_video_codec`. EV200 has
  `ak_cam_sensor` and `ak_cam` instead of `ak_sensor` and `ak_camera`, and can
  use `ak_venc` instead of `uio_video_codec`: both drive the same registers.
- **ISP v1:** `ak_ion`, `i2c-ak39`, `snd-akpcm`, `aksensor`, sensors,
  `ak_camera`.
- **AV130:** `ak_i2c`, `ak_rtc`, `ak_ion`, `ak_isp`, the sensor, `ak_venc_adapter`,
  `ak_venc_bridge`.
- **Sound, all but AV130:** `snd-akpcm`, then `snd-codec-ak39`.

`ak_rtc rc_adjust=1` (ISP v1 and v2) runs the clock from the internal RC
oscillator and has the chip adjust it every two minutes. Leave it off on a board
with a 32.768 kHz crystal. A read while the chip is busy adjusting fails with
`EBUSY`.

Module parameters given on the kernel command line to a built-in driver do not
reach its module; give them to `modprobe`.

## What has run on a camera

**ISP v2**, on an SCS Sentinel SVI0064 (EV330, MIS2006), booted from RAM with
the ISP drivers of [OpenIPC/linux#932](https://github.com/OpenIPC/linux/pull/932),
which are not in this tree yet:

- `ak_isp`, `ak_sensor`, `ak_camera` and `sensor_mis2006` captured 30 frames of
  1080p NV12 with the camera's stock tuning. #932 also needed to accept that
  file's version label. Exposure and frame rate changes, night mode and long
  runs were not tried.
- `ak_ion`, `i2c-ak39`, `i2c-ak39-v2`, `ak_rtc`, `akmci` (an SD card written),
  `otg-hs` (a USB device enumerated), `user_gpio` and `ak_info_dump` loaded.
- `ak_rtc` needs `rc_adjust=1` on that board, which has no 32.768 kHz crystal:
  without it the clock ran about 25% fast, with it within about 1% over five
  minutes. The first adjustment takes a few minutes, so set the clock after
  that.
- Not run: audio, video encoder, Ethernet, and unloading.

**Other ISP v1 and v2 chips: build tested only.** As built-in drivers most of
this code runs in OpenIPC firmware.

**AV130**, on an LSC 3215672.1 with the OpenIPC kernel:

- `ak_isp` streamed 1080p H.264 with audio and gave snapshots as the vendor's
  module does. Changes of light, night mode, mirror, OSD, a second camera input
  and long runs were not tried.
- Loaded together, streaming with the vendor's `ak_isp`: `ak_uio`, `ak_rtc`,
  `ak_pcm`, `ak_ion`, `ak_venc_adapter`, `ak_venc_bridge`, `ak_i2c`, `ak_mci`,
  `ak_gpio_keys`, `ak_pwm_char`, `ak_tsensor`, `ak_motor`, `ak_hcd`. No SD card,
  speaker, RTC alarm, button or motor was exercised.
- Apart from the line numbers they print, the sources here build to the same
  function code as the modules that ran.
- The author reports the other reconstructed modules working on a real AV130
  too; no record of those runs is kept here.
- From this tree: built by OpenIPC's Buildroot and booted from RAM, `load_anyka`
  loaded the modules, `sensor_gc20c3_ak3918av130` among them. `divinus` streamed
  1080p H.264 at 15 fps with sound, Wi-Fi on `ak_hcd` connected, and the audio
  samples of `lib/plat` played and recorded through `ak_pcm`. One short run.
- Not run: the other sensor drivers built from this tree. `ak_eth` loaded, but
  this camera has no Ethernet.

The chip does not encode H.265, with these modules or the vendor's.

**AV130 drivers on an EV330.** Many name `ak39ev330` compatibles, but these are
AV130 builds and are not a way to run an EV330. `ak_i2c`, `ak_isp`, `ak_mci`,
`ak_npu`, `ak_hcd`, `ak_udc`, `ak_crypto` and `ak_venc_adapter` ask for a reset
line, and the EV330 kernel has no reset controller: `ak_i2c`, `ak_mci`,
`ak_hcd` and `ak_crypto` were tried there. `ak_i2c`, `ak_mci` and `ak_crypto`
fail to probe with -22; `ak_hcd` reports success, as the vendor's module does,
but drives nothing. `ak_rtc` registers a clock that can be neither read nor set:
the EV330's RTC numbers its registers and encodes its commands differently, and
some of the driver's reads look like writes to it. Use the `ak39` and `ev300`
drivers on that chip.

## Limits on the AV130

- `ak_npu` syncs caches with an ioctl of the vendor's `dma-buf`. OpenIPC's
  kernel has none, so the module is built only for a kernel with
  `uapi/linux/dma-buf.h`.
- `ak_quick_start` uses fast-boot functions of the vendor's kernel and is built
  only for a kernel that exports them.
- `ak_efuse` can blow fuses, which cannot be undone, and its burn functions were
  only partly exercised in an emulator. Loading it burns nothing; its burn
  ioctls on `/dev/efuse` can. `ak_tsensor`, the temperature sensor, depends on it.
