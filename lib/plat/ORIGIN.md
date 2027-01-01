<!-- SPDX-License-Identifier: MIT -->
# Origin of the parts

## Code

The `.c` files were reconstructed by studying the machine code of the static
libraries in Anyka's AnyCloud39AV130 SDK (`libplat_*` and `libak_nne`), which
come without source. No source
file of the SDK is in this directory. Comments of the form "SDK ak_ai.o .data"
mark variables and tables whose initial values were read out of those
libraries.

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
