#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#
# Get the firmware files of a driver and verify their SHA-256 sums against
# the driver's tools/firmware.list.  One copy for wifi and bluetooth; each
# driver keeps its own firmware.list, and the files of both are in the
# repository's top-level firmware/ directory.
#
#   common/fetch-firmware.sh wifi [-i] [-d dir] [-b board] [-c chip]
#   common/fetch-firmware.sh bluetooth [-i] [-d dir]
#
# Both drivers still have tools/fetch-firmware.sh, which runs this script
# with the driver name, so existing command lines keep working.
#
# A file is taken from firmware/ when it is there and its sum matches;
# otherwise it is downloaded from the original repository at the commit
# named in the list and used only if the sum then matches.  A bad sum is
# an error and the file is not used.  Licences: firmware/README.md.
#
# wifi: the files of one chip, copied to dir (default firmware/) under the
#   names the module asks for.  -i also installs them into /boot/firmware.
#   -b is the board name in the file names (default: the list's board of
#   the chip).  -c is 43455 (default), 43456, 43436s or 43430.
# bluetooth: the patch files of all radios.  -i installs them, flat, with
#   the licence file, into dir (default /usr/local/share/rpibt/firmware).
#
# Needs sha256(1) or sha256sum; fetch(1) or curl only for a missing file.

set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
FIRMWARE=$ROOT/firmware

# Print the usage text for the driver and exit with status 2.
usage() {
	case $KIND in
	wifi) echo "usage: tools/fetch-firmware.sh [-i] [-d dir] [-b board] [-c chip]" ;;
	*) echo "usage: tools/fetch-firmware.sh [-i] [-d destdir]" ;;
	esac >&2
	exit 2
}

# download URL FILE: fetch(1) if there is one, else curl.
download() {
	if command -v fetch >/dev/null 2>&1; then
		fetch -q -o "$2" "$1"
	elif command -v curl >/dev/null 2>&1; then
		curl -fsSL -o "$2" "$1"
	else
		echo "fetch-firmware: neither fetch nor curl found" >&2
		return 1
	fi
}

# sha256of FILE: the SHA-256 of a file, hex only.
sha256of() {
	if command -v sha256 >/dev/null 2>&1; then
		sha256 -q "$1"
	elif command -v sha256sum >/dev/null 2>&1; then
		sha256sum "$1" | cut -d' ' -f1
	else
		echo "fetch-firmware: neither sha256 nor sha256sum found" >&2
		return 1
	fi
}

# verified FILE SUM: true if FILE exists and has the SHA-256 SUM.
verified() {
	[ -f "$1" ] && [ "$(sha256of "$1")" = "$2" ]
}

# obtain LOCAL OUT URL SUM LABEL: make OUT the verified file.  LOCAL (a
# copy kept in the repository) is used when its sum matches, otherwise
# URL is downloaded.  Sets FROM to "firmware/" or "downloaded".
obtain() {
	_local=$1 _out=$2 _url=$3 _sum=$4 _label=$5
	if verified "$_local" "$_sum"; then
		FROM=firmware/
		[ "$_local" = "$_out" ] || cp "$_local" "$_out"
		return 0
	fi
	FROM=downloaded
	mkdir -p "$(dirname "$_out")"
	_part=$_out.part
	rm -f "$_part"
	echo "downloading $_url"
	if ! download "$_url" "$_part"; then
		rm -f "$_part"
		echo "fetch-firmware: download failed: $_label" >&2
		return 1
	fi
	if ! verified "$_part" "$_sum"; then
		rm -f "$_part"
		echo "fetch-firmware: checksum mismatch, file not used: $_label" >&2
		return 1
	fi
	mv "$_part" "$_out"
}

# listCommit LIST: the commit line of a list, or an error.
listCommit() {
	[ -r "$1" ] || { echo "fetch-firmware: cannot read $1" >&2; exit 1; }
	COMMIT=$(awk '$1 == "commit" { print $2 }' "$1")
	[ -n "$COMMIT" ] || { echo "fetch-firmware: no commit line in $1" >&2; exit 1; }
}

# wifi [options]: the files of one chip, named for the module.
wifi() {
	LIST=$DRV/tools/firmware.list
	CHIP=43455 BOARD= DEST=$FIRMWARE INSTALL=0 FWDIR=/boot/firmware
	while getopts "b:c:d:i" opt; do
		case $opt in
		b) BOARD=$OPTARG ;;
		c) CHIP=$OPTARG ;;
		d) DEST=$OPTARG ;;
		i) INSTALL=1 ;;
		*) usage ;;
		esac
	done
	listCommit "$LIST"
	base=https://raw.githubusercontent.com/RPi-Distro/firmware-nonfree/$COMMIT/debian/added-firmware
	case $CHIP in
	*[!0-9a-z]* | "" | commit) FILES= ;;
	*) FILES=$(awk -v c="$CHIP" '$1 == c { print $3, $4, $5 }' "$LIST") ;;
	esac
	if [ -z "$FILES" ]; then
		echo "chip not known: $CHIP (43455, 43456, 43436s or 43430)" >&2
		exit 2
	fi
	: "${BOARD:=$(awk -v c="$CHIP" '$1 == c { print $2; exit }' "$LIST")}"
	case $BOARD in
	*/* | *" "* | "") echo "board name not usable: $BOARD" >&2; exit 2 ;;
	esac
	mkdir -p "$DEST"
	echo "$FILES" | while read -r src suffix sum; do
		[ -n "$src" ] || continue
		name=brcmfmac$CHIP-sdio.$BOARD.$suffix
		obtain "$FIRMWARE/$src" "$DEST/$name" "$base/$src" "$sum" "$src" || exit 1
		echo "ok $DEST/$name"
		if [ "$INSTALL" = 1 ]; then
			install -m 0444 "$DEST/$name" "$FWDIR/$name"
			echo "installed $FWDIR/$name"
		fi
	done
}

# bluetooth [options]: the patch files of all radios, flat on install.
bluetooth() {
	LIST=$DRV/tools/firmware.list
	DEST=/usr/local/share/rpibt/firmware INSTALL=0 LICENCE=LICENCE.cypress
	while getopts "id:" opt; do
		case $opt in
		i) INSTALL=1 ;;
		d) DEST=$OPTARG ;;
		*) usage ;;
		esac
	done
	shift $((OPTIND - 1))
	[ $# -eq 0 ] || usage
	listCommit "$LIST"
	base=https://raw.githubusercontent.com/RPi-Distro/bluez-firmware/$COMMIT/debian/firmware
	# Entries: "subversion path size sum", comments and the commit line skipped.
	ENTRIES=$(awk '$1 !~ /^#/ && $1 != "commit" && NF >= 4 { print $2, $4 }' "$LIST")
	[ -n "$ENTRIES" ] || { echo "fetch-firmware: no files in $LIST" >&2; exit 1; }
	failed=0
	while read -r path sum; do
		file=$FIRMWARE/$path
		if obtain "$file" "$file" "$base/$path" "$sum" "$path"; then
			echo "ok $path ($FROM)"
		else
			failed=1
		fi
	done <<EOT
$ENTRIES
EOT
	[ "$failed" -eq 0 ] || exit 1
	[ "$INSTALL" -eq 1 ] || return 0
	mkdir -p "$DEST"
	while read -r path sum; do
		cp "$FIRMWARE/$path" "$DEST/$(basename "$path")"
		chmod 0444 "$DEST/$(basename "$path")"
		echo "installed $DEST/$(basename "$path")"
	done <<EOT
$ENTRIES
EOT
	cp "$FIRMWARE/$LICENCE" "$DEST/$LICENCE"
	chmod 0444 "$DEST/$LICENCE"
	echo "installed $DEST/$LICENCE"
}

KIND=${1:-}
case $KIND in
wifi | bluetooth) shift ;;
*) echo "usage: fetch-firmware.sh wifi|bluetooth [options]" >&2; exit 2 ;;
esac
DRV=$ROOT/drivers/$KIND
$KIND "$@"
