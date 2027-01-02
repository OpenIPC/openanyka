<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/openipc-logo-white.svg">
  <img alt="OpenIPC logo" src="docs/openipc-logo-black.svg">
</picture>

# OpenAnyka

Source code for the kernel modules and media libraries of Anyka camera SoCs.
Nothing here is a binary.

## Supported chips

| `SOC=` | ISP | Modules come from | Libraries |
|---|---|---|---|
| `ak3910`, `ak3918` | v1 | OpenIPC's kernel tree | |
| `ak3916ev300`, `ak3918ev200`, `ak3918ev300`, `ak3918ev330`, `ak3918ev331` | v2 | OpenIPC's kernel tree | |
| `ak3918av130` | AV130 | reconstructed from Anyka's binaries, and Anyka's SDK | `lib/plat` |

The AV130 has its own kernel interface. Its modules and libraries work with each
other, not with those of the other chips.

## What is inside

| Directory | What it is |
|---|---|
| `kernel/isp` | image processing and the camera host |
| `kernel/sensors` | image sensor drivers |
| `kernel/venc`, `kernel/npu` | video encoder; neural network unit (AV130) |
| `kernel/audio` | microphone and speaker |
| `kernel/i2c`, `mmc`, `usb`, `net`, `rtc`, `ion`, `gpio`, `misc` | the other Anyka drivers |
| `lib/plat` | `libplat_*`, `libak_nne` and `libakaudiofilter` of the AV130 SDK ([README](lib/plat/README.md)) |

How to build the modules, and what has been run on a camera:
[kernel/README.md](kernel/README.md).

## Licences

| Code | Licence | Text |
|---|---|---|
| `kernel/`, `tools/`, `docs/*.patch` | GPL, version 2 | [kernel/LICENSE](kernel/LICENSE) |
| `lib/` | MIT | [LICENSE](LICENSE) |

Where a file names a licence of its own, that one counts.

## Where the code comes from

- Drivers of the ISP v1 and v2 chips: the `anyka-ak3918ev300` branch of
  [OpenIPC/linux](https://github.com/OpenIPC/linux), commit `43897f540`, first
  copied unchanged and then adapted in separate commits.
- AV130 sensor drivers, `ak_leds`, `ak_ramdisk`, `ak_ethernet.c` and the ISP
  interface headers: GPL source and headers of Anyka's AnyCloud39AV130 SDK. The
  headers name no licence of their own.
- The other AV130 modules, `ak_gmac.c` and the libraries: reconstructed from the
  machine code of Anyka's binaries.
- Parts of `libakaudiofilter` follow SpeexDSP and carry its BSD notices
  ([ORIGIN](lib/plat/ORIGIN.md)).
