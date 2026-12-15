#!/bin/sh
# Shared by the rp1 tool tests (test_*.sh): `. "$here/lib.sh"`.  A test runs
# its tool, leaves the exit status in `rc` and the output in `out`, and
# `check` compares them.  `fail` is set to 1 on a mismatch; the test starts
# it at 0 and exits with it.

# shellcheck disable=SC2154,SC2034
# check <name> <want rc> [<line that must be in the output>...]
check() {
	name=$1 want=$2
	shift 2
	ok=1
	[ "$rc" -eq "$want" ] || { ok=0; echo "     rc $rc, want $want"; }
	for line in "$@"; do
		printf '%s\n' "$out" | grep -qF -- "$line" ||
		    { ok=0; echo "     missing: $line"; }
	done
	if [ $ok -eq 1 ]; then
		echo "ok   $name"
	else
		echo "FAIL $name"
		printf '%s\n' "$out" | sed 's/^/     | /'
		fail=1
	fi
}
