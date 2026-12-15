# shellcheck shell=sh
# SPDX-License-Identifier: BSD-2-Clause
#
# Shared by the shell tests: sourced, not run.  The caller sets `fails=0`
# and reports it at the end.
#
#   . "$(dirname "$0")/lib.sh"

# ok "what" command...: run the command quietly; print ok or FAIL and count
# the failures.
ok() {
	what=$1; shift
	if "$@" >/dev/null 2>&1; then echo "ok   $what"; else
		echo "FAIL $what"; fails=$((fails + 1)); fi
}
