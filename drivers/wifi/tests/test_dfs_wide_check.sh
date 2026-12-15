#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#
# Test of the refusals of tools/dfs-wide-check.sh, which run before it
# touches a board: no phase, an unknown phase, a missing -y, a bad number.
# The run itself needs a board (docs/boards.md, "Pi 4: DFS and wide access
# point channels").
#
#   sh tests/test_dfs_wide_check.sh

set -u
TOOL=$(cd "$(dirname "$0")/.." && pwd)/tools/dfs-wide-check.sh
fails=0
refuses() {	# refuses "what" status args...
	what=$1; want=$2; shift 2
	sh "$TOOL" "$@" > /dev/null 2>&1
	got=$?
	if [ "$got" -eq "$want" ]; then echo "ok   $what"; else
		echo "FAIL $what (status $got, expected $want)"; fails=$((fails + 1)); fi
}
refuses "no phase" 64
refuses "unknown phase" 64 flood -y
refuses "dry without -y" 64 dry
refuses "dfs without -y" 64 dfs -t 10
refuses "bad option" 64 dry -z -y
[ "$(id -u)" -eq 0 ] || refuses "not root" 77 dry -y
[ "$(id -u)" -ne 0 ] || refuses "bad number as root" 64 dry -y -t 1x
sh -n "$TOOL" && echo "ok   syntax" || { echo "FAIL syntax"; fails=$((fails + 1)); }
[ "$fails" -eq 0 ] && echo "dfs-wide-check: all ok" || { echo "dfs-wide-check: $fails FAILED"; exit 1; }
