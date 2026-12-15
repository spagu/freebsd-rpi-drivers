#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#
# Lay out the cywfm/ folder that card-install.sh installs from: the
# module, the chip's firmware files, the install script and SHA256 of
# them.  The one place that knows this layout: tools/prepare-card.sh puts
# the folder on a card with it and tools/package.sh packs it in the
# release archive.
#
#   tools/stage-card.sh -k module -f fwdir -c "chip ..." [-b board] dir
#
#   -k module  the built cywfm.ko
#   -f dir     firmware files named as fetch-firmware.sh leaves them
#   -c chips   chips (43455, 43456, 43436s) whose files are copied
#   -b board   copy only the files named for this board (as in
#              raspberrypi,4-model-b); without it every file of the chips
#   dir        folder to fill (made if missing)
#
# Wi-Fi settings (wifi.conf) are not written here.

set -eu

TOOLS=$(cd "$(dirname "$0")" && pwd)
KO=; FWDIR=; CHIPS=; BOARD=

die() {
	echo "stage-card.sh: $*" >&2
	exit 1
}

sha256of() {
	if command -v sha256 >/dev/null 2>&1; then
		sha256 -q "$1"
	else
		sha256sum "$1" | cut -d' ' -f1
	fi
}

while getopts "b:c:f:k:" opt; do
	case $opt in
	b) BOARD=$OPTARG ;;
	c) CHIPS=$OPTARG ;;
	f) FWDIR=$OPTARG ;;
	k) KO=$OPTARG ;;
	*) die "usage: stage-card.sh -k module -f fwdir -c \"chip ...\" [-b board] dir" ;;
	esac
done
shift $((OPTIND - 1))
[ $# -eq 1 ] && [ -n "$KO" ] && [ -n "$FWDIR" ] && [ -n "$CHIPS" ] ||
    die "usage: stage-card.sh -k module -f fwdir -c \"chip ...\" [-b board] dir"
stage=$1
[ -f "$KO" ] || die "no module: $KO"
# Name of one chip's files up to the suffix; with -b it carries the board.
stem() {
	echo "$FWDIR/brcmfmac$1-sdio${BOARD:+.$BOARD}"
}
for chip in $CHIPS; do
	p=$(stem "$chip")
	ls "$p".*bin >/dev/null 2>&1 ||
	    die "no firmware of chip $chip${BOARD:+ for $BOARD} in $FWDIR"
done

mkdir -p "$stage/firmware"
cp "$KO" "$stage/cywfm.ko"
for chip in $CHIPS; do
	p=$(stem "$chip")
	cp "$p".* "$stage/firmware/"
done
cp "$TOOLS/card-install.sh" "$stage/install.sh"
(
	cd "$stage"
	for f in cywfm.ko firmware/*; do
		printf '%s  %s\n' "$(sha256of "$f")" "$f"
	done > SHA256
)
