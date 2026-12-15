#!/bin/sh
# Host test of the shared version: VERSION at the top is the only source.
# Fails when another VERSION file exists, a source or script holds its own
# number, a README badge shows another version, a kernel module Makefile
# does not take the version from common/version.mk, or the version string
# built from VERSION is not in the object that goes into every module.
set -u
cd "$(dirname "$0")/.." || exit 1
failed=0
passed=0

fail() {
	failed=$((failed + 1))
	printf 'FAIL %s\n' "$1"
}

# check NAME COMMAND...: passes when the command succeeds.
check() {
	name=$1
	shift
	if "$@"; then
		passed=$((passed + 1))
	else
		fail "$name"
	fi
}

version=$(cat VERSION 2>/dev/null)
semver() { printf '%s\n' "$1" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+$'; }
check "VERSION holds one x.y.z line" semver "$version"
check "VERSION is one line" test "$(wc -l < VERSION)" -eq 1

# One source: no VERSION file below the top.
others=$(git ls-files | grep -E '(^|/)VERSION$' | grep -vx VERSION)
[ -z "$others" ] || fail "second version file: $others"

# No number of its own in sources and scripts.
files=$(git ls-files '*.c' '*.h' '*.sh' '*.mk' '*Makefile' | grep -v '^tests/test_versions.sh$')
own=$(for f in $files; do
	grep -nE '^[[:space:]]*#[[:space:]]*define[[:space:]]+[A-Za-z0-9_]*VERSION[A-Za-z0-9_]*[[:space:]]+"[0-9]' "$f" /dev/null
	case $f in */tests/*) ;; *)
		grep -nE '^[[:space:]]*(VERSION|[A-Z0-9_]*_VERSION)[[:space:]]*[?:]?=[[:space:]]*"?[0-9]+\.[0-9]+' "$f" /dev/null ;;
	esac
done)
[ -z "$own" ] || fail "version of its own: $own"

# README badges show the shared version (shields.io writes - as --).
badges=$(git ls-files '*.md' | xargs grep -HoE 'badge/version-[^-]+(--[^-]+)*-' 2>/dev/null)
wrong=$(printf '%s\n' "$badges" | grep -v "badge/version-$(printf '%s' "$version" | sed 's/-/--/g')-$")
[ -z "$wrong" ] || fail "badge shows another version: $wrong"
for readme in README.md drivers/*/README.md; do
	check "$readme has a version badge" grep -q "badge/version-$version-" "$readme"
done

# Every kernel module Makefile takes the version from common/version.mk.
for mk in $(git grep -lE '^KMOD[[:space:]]*=' -- '*Makefile'); do
	check "$mk includes version.mk" grep -qE '^\.include "[^"]*common/version\.mk"' "$mk"
done

# The version object: compiled with the version of VERSION, it holds the
# string that strings(1) finds in every module.
work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT HUP INT TERM
${CC:-cc} -c -Wall -Wextra -Werror -DRPI_VERSION="\"$version\"" -o "$work/v.o" common/rpi_version.c 2>"$work/err" ||
	fail "common/rpi_version.c does not compile: $(cat "$work/err")"
check "object holds rpi-drivers-version=$version" grep -aq "rpi-drivers-version=$version" "$work/v.o"
check "version.mk reads VERSION and adds rpi_version.c" sh -c \
    "grep -q 'VERSION' common/version.mk && grep -q 'rpi_version.c' common/version.mk"
check "version.mk includes srctree.mk" grep -q '^\.include "${.PARSEDIR}/srctree.mk"' common/version.mk
check "rpi_version.c has no number" sh -c "! grep -E '[0-9]+\.[0-9]+\.[0-9]+' common/rpi_version.c"

echo "Versions: $passed passed, $failed failed (VERSION $version)"
[ "$failed" -eq 0 ]
