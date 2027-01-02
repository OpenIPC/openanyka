<!-- SPDX-License-Identifier: MIT -->
# Differences from Anyka's libraries

Functions, exports and initial data match the originals. The differences below
come from building with musl instead of uClibc, and from the compiler.

## musl

- `time_t` has 64 bits. Functions that take or return `time_t`, `timeval` or
  `timespec` (in `common`, `osal` and `thread`) need callers built with musl.
- `ak_get_localdate` always gives a `timezone` of 0: musl ignores the argument
  of `gettimeofday` and `settimeofday` that uClibc hands to the kernel.
- With `TZ` unset, log timestamps follow `/etc/localtime` only. uClibc also
  reads `/etc/TZ`.
- `dbg`: numbers with more than 15 digits can be written with other last
  digits than by uClibc.

## Compiler

- `vpss`: a few static variables of `isp_basic` lie in another order. It shows
  only when a negative device number reaches an `isp_*` function.

## libakaudiofilter

- Seven FFT and divide routines that are hand-written ARM assembly in the
  original are C here.
- `_SD_Echo_SetNearPathParam` hands on a howling suppression load flag that the
  original leaves unassigned when the module is already loaded or `clearAll=1`.
  Here it is 1.

## The kernel side

- The `ak_isp` module in this repository ignores the AE suspend command and has
  no case for the AE start and sensor AE commands, as the modules it was
  reconstructed from. `ak_vpss_set_ae_suspend` has no effect, and
  `ak_vpss_set_ae_init_info` and `ak_vpss_get_sensor_ae_info` fail.

## Faults of the originals that are kept

These behave as in the originals. Among them:

- `osal`: `osal_syslog` takes the message as a format string. Freeing an unknown
  address with `osal_dma_mem_free` dereferences a null pointer.
- `log`: a message of exactly 1024 bytes loses its last character.
- `vi`: a frame rate whose low 16 bits are zero makes the next
  `ak_vi_get_frame` divide by zero.
- `vpss`: a crop under 32 x 24 divides by zero in the luminance statistics.
  Devices 2 and 3 never take their flip and mirror defaults from the
  configuration.
- `vqe`: `VqeAmpDumpGetData` passes `fwrite` its arguments in the wrong order.
  A failed `VqeAiOpen` or `VqeAoOpen` can return 0.
- `ai`: a `dev_d_gain` outside 0 to 4 in the configuration is not rejected. The
  two `ak_ai_set_vad_*` functions keep the lock after an error.
- `libakaudiofilter`: `_SD_Echo_FillDacLoopback` fills a negative length, and
  faults, when timestamps step backwards. Changing the level limiter's settings
  can make it write through a null pointer. Some log calls omit arguments that
  their format names.
- `ao`: channel numbers 2 to 6 pass the checks of several functions, which then
  use memory behind the device record.
