# libplat for the AK3918AV130

Source for the `libplat_*` libraries and `libak_nne` of Anyka's AK3918AV130 SDK:
video input, image settings, audio, neural network, memory, threads and logging. Programs use the same names
and interfaces as with the originals. They talk to the AV130 modules in
`kernel/*/av130`, not to the drivers of the other chips.

```sh
make SOC=ak3918av130 CROSS_COMPILE=arm-openipc-linux-musleabi-
make SOC=ak3918av130 CROSS_COMPILE=... VENDOR_LIBS=<sdk>/platform/lib   # all 19
```

`.so` and `.a` files go to `out/ak3918av130/`.

| Built by default | Needs `VENDOR_LIBS` |
|---|---|
| `amp_msg`, `common`, `dbg`, `isp_sdk`, `log`, `mem`, `nne` (`libak_nne.so`), `npu`, `osal`, `thread`, `timer`, `uuid`, `vi`, `vpss` | `audio_detect`, `audio_effect`, `vqe`, and `ai` and `ao` which call it: they need Anyka's `libakaudiofilter` |

`libakaudiofilter` is a uClibc build. Linking against it succeeds with musl,
but the result has not been run.

## Use

Build programs with the same musl toolchain and the headers in `include/`. A
program built against uClibc, including Anyka's own applications, cannot use
these libraries: `time_t`, `timeval` and `timespec` differ in size.

## Status

Every function was compared with the SDK's library in an ARM emulator, with the
system calls stubbed. No camera run of these libraries is recorded yet. Where
they behave differently from the originals is in [DIFFERENCES.md](DIFFERENCES.md),
where the code comes from in [ORIGIN.md](ORIGIN.md).
