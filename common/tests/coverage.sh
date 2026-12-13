#!/bin/sh
# Print the coverage of one source file and fail below the threshold:
# COVERAGE_MIN percent of its lines (98) and COVERAGE_BRANCHES percent of
# its branches (the same as the lines).
#
#   coverage.sh <test program> <driver file without .c>

set -eu

testName=$1
sourceName=$2
lineMin=${COVERAGE_MIN:-98}
branchMin=${COVERAGE_BRANCHES:-$lineMin}

report=$(gcov -b -o . "${testName}-${sourceName}.gcda" 2>/dev/null |
    grep -A4 "${sourceName}.c'")
echo "$report"

percent() {
	echo "$report" | sed -n "s/^$1:\([0-9.]*\)%.*/\1/p"
}

check() {
	value=$(percent "$1")
	[ -n "$value" ] || value=0
	awk -v v="$value" -v t="$3" 'BEGIN { exit !(v >= t) }' || {
		echo "coverage: ${sourceName}.c: $2 ${value}% < $3%" >&2
		exit 1
	}
}

check 'Lines executed' lines "$lineMin"
# A file without branches reports "No branches"; that passes.
if echo "$report" | grep -q '^Taken at least once:'; then
	check 'Taken at least once' branches "$branchMin"
fi
