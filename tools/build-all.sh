#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
#
# build-all.sh <kernels> <cross prefix> [chip...]
#
# Builds the modules for every chip, or the ones named, several at a time.
# <kernels>/<chip> is that chip's built kernel (its O= directory), configured
# as README.md says. Each chip is built in a copy of kernel/ under a new
# directory, which is printed at the end. Fails on any unresolved symbol.
set -e
[ $# -ge 2 ] || { echo "usage: $0 <kernels> <cross prefix> [chip...]" >&2; exit 2; }
kernels=$1
cross=$2
shift 2
[ $# -gt 0 ] || set -- ak3910 ak3916ev300 ak3918 ak3918av130 ak3918ev200 \
	ak3918ev300 ak3918ev330 ak3918ev331

repo=$(cd "$(dirname "$0")/.." && pwd)
out=$(mktemp -d "${TMPDIR:-/tmp}/openanyka.XXXXXX")

build() {
	mkdir "$out/$1"
	cp -r "$repo/kernel/." "$out/$1/"
	if ! make -C "$kernels/$1" M="$out/$1" SOC="$1" ARCH=arm CROSS_COMPILE="$cross" \
		-j3 modules >"$out/$1.log" 2>&1; then
		echo "$1: FAILED, see $out/$1.log"
		return
	fi
	undefined=$(grep -c 'undefined!' "$out/$1.log" || true)
	if [ "$undefined" != 0 ]; then
		echo "$1: $undefined unresolved symbols FAILED, see $out/$1.log"
	else
		echo "$1: $(ls "$out/$1"/*.ko | wc -l) modules"
	fi
}

for chip; do
	build "$chip" >"$out/$chip.result" &
done
wait
results=$(cat "$out"/*.result)
echo "$results"
echo "in $out"
case $results in *FAILED*) exit 1 ;; esac
