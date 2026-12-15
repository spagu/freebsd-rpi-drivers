#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#
# Test of the firmware files kept in the repository's firmware/: every
# file of tools/firmware.list is there with the listed SHA-256, both
# licence texts and the README are there, and tools/fetch-firmware.sh makes the
# board-named copies from them without the network.
#
#   sh tests/test_firmware.sh

set -u

REPO=$(cd "$(dirname "$0")/.." && pwd)
LIST=$REPO/tools/firmware.list
FW=$(cd "$REPO/../../firmware" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
fails=0

ok() {		# ok "what" command...
	what=$1; shift
	if "$@" >/dev/null 2>&1; then echo "ok   $what"; else
		echo "FAIL $what"; fails=$((fails + 1)); fi
}

sum() {
	if command -v sha256 >/dev/null 2>&1; then sha256 -q "$1"
	else sha256sum "$1" | cut -d' ' -f1; fi
}

awk '$1 != "commit" && $1 !~ /^#/ && NF == 5 { print $3, $5 }' "$LIST" > "$WORK/files"
while read -r src want; do
	ok "kept and unchanged: $src" test "$(sum "$FW/$src")" = "$want"
	ok "named in the README: $src" grep -qF "\`$src\`" "$FW/README.md"
done < "$WORK/files"

for f in LICENCE.cypress LICENCE.synaptics; do
	ok "$f is there" test -s "$FW/$f"
	ok "$f grants distribution in object code form" \
	    grep -q "reproduce and distribute the Software in object code form" "$FW/$f"
done

# No network: a download would fail.
mkdir "$WORK/bin"
for c in fetch curl; do
	printf '#!/bin/sh\nexit 1\n' > "$WORK/bin/$c"; chmod +x "$WORK/bin/$c"
done
for chip in 43455 43456 43436s 43430; do
	ok "copies of $chip without the network" env PATH="$WORK/bin:$PATH" \
	    sh "$REPO/../../common/fetch-firmware.sh" wifi -c "$chip" -d "$WORK/out"
	ok "$chip: code file made" sh -c "ls '$WORK/out'/brcmfmac$chip-sdio.*.bin"
done
ok "the old path tools/fetch-firmware.sh still works" env PATH="$WORK/bin:$PATH" \
    sh "$REPO/tools/fetch-firmware.sh" -d "$WORK/wrapped"
ok "no part file left" sh -c "! ls -A '$WORK/out' | grep -q '\.part\$'"

echo
if [ "$fails" -eq 0 ]; then echo "all passed"; else echo "$fails failed"; exit 1; fi
