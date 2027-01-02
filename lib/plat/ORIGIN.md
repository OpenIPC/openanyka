<!-- SPDX-License-Identifier: MIT -->
# Origin of the parts

## Code

The `.c` files were reconstructed by studying the machine code of the static
libraries in Anyka's AnyCloud39AV130 SDK (`libplat_*`, `libak_nne` and
`libakaudiofilter`), which come without source. No source file of the SDK is in
this directory. Comments of the form "SDK ak_ai.o .data"
mark variables and tables whose initial values were read out of those
libraries.

## SpeexDSP

Anyka built parts of `libakaudiofilter` from SpeexDSP: `preprocess`, `mdf`,
`filterbank`, `math_approx`, `kiss_fft`, `kiss_fftr`, `fftwrap` and `smallft`.
Those files were reconstructed from Anyka's machine code like the others, using
SpeexDSP as a guide, and differ from upstream where Anyka's build does. Each
carries the notice of the upstream file it follows. The headers in
`audiofilter/speexdsp/` are upstream's, unchanged, from
[xiph/speexdsp](https://github.com/xiph/speexdsp) commit
`47354aa4ad3d67602f04d2e5d41d0b789dd49a97`, with its `COPYING` (BSD);
`speex/speexdsp_config_types.h` was written here in place of the generated file.

## Interface of the SDK

The headers in `include/`, except `list.h`, were made by a script from the SDK
headers of the same names: the declarations stay, all comments are gone. Names,
order of members and values are those of the SDK, as programs built for it must
go on working. The SDK headers state no licence; `ak_types.h` names Anyka's
copyright, and keeps that line.

`list.h` was written for this repository. The SDK's is a copy of the Linux
kernel's list, under the GPL.

## Names from elsewhere

Log messages, names of threads and names of files under `/dev`, `/proc`, `/sys`
and `/tmp` are those of the originals, as scripts and programs may look for
them. Field names of the `cJSON` structures in `dbg` follow cJSON 1.7.15, the
version the original reports.
