# libplat for the AK3918AV130

Source for the `libplat_*` libraries, `libak_nne` and `libakaudiofilter` of
Anyka's AK3918AV130 SDK: video input, image settings, audio, audio processing,
neural network, memory, threads and logging. Programs use the same names and
interfaces as with the originals. They talk to the AV130 modules in
`kernel/*/av130`, not to the drivers of the other chips.

```sh
make SOC=ak3918av130 CROSS_COMPILE=arm-openipc-linux-musleabi-
```

All 20 libraries go to `out/ak3918av130/` as `.so` and `.a` files: `ai`,
`amp_msg`, `ao`, `audio_detect`, `audio_effect`, `common`, `dbg`, `isp_sdk`,
`log`, `mem`, `npu`, `osal`, `thread`, `timer`, `uuid`, `vi`, `vpss` and `vqe`
as `libplat_<name>`, then `libak_nne` (`nne/`) and `libakaudiofilter`
(`audiofilter/`).

`libakaudiofilter` is the echo canceller, noise reduction, EQ, level control and
howling suppression under the audio libraries. As the original, it opens nothing
unless `/dev/mem` reports an AV130 chip ID.

## Use

Build programs with the same musl toolchain and the headers in `include/`. A
program built against uClibc, including Anyka's own applications, cannot use
these libraries: `time_t`, `timeval` and `timespec` differ in size.

## Status

Every function of the `libplat_*` libraries and `libak_nne` was compared with the
SDK's in an ARM emulator, with the system calls stubbed.

`libakaudiofilter` was compared as a whole: stock and rebuilt ran the same
audio through its interface in the emulator and produced identical output in
43 scenarios, which execute 86% of the original's instructions. The rest is
untested, and the comparison found enough errors in the echo canceller and the
noise reduction that it should not be assumed correct.

On an LSC 3215672.1 (AV130), `ak_ao_sample` played a sweep and `ak_ai_sample`
recorded it: `ai`, `ao`, `vqe`, `libakaudiofilter` and what they call. The first
try crashed in `libakaudiofilter` on a fault the emulator scenarios had missed,
since fixed.

Echo cancellation, playing and recording in one program, ran without a crash and
left 14 dB less of the played signal in the recording than the same run without
it. Video input, image settings and `libak_nne` have not run on a camera.

Where they behave differently
from the originals is in [DIFFERENCES.md](DIFFERENCES.md), where the code comes
from in [ORIGIN.md](ORIGIN.md).
