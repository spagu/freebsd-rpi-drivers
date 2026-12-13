#!/bin/sh
# Print the coverage of one driver file and fail unless its lines and
# branches are all covered.
#
#   coverage.sh <test program> <driver file without .c>

set -eu

test_name=$1
source_name=$2

report=$(gcov -b -o . "${test_name}-${source_name}.gcda" 2>/dev/null |
    grep -A4 "${source_name}.c'")
echo "$report"

echo "$report" | grep -q '^Lines executed:100.00%' || {
	echo "coverage: ${source_name}.c: lines below 100%" >&2
	exit 1
}
echo "$report" | grep -q '^Taken at least once:100.00%' || {
	echo "coverage: ${source_name}.c: branches below 100%" >&2
	exit 1
}
