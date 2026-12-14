#!/bin/sh
# Run one make target in several driver directories.
#
# usage: tools/drivers.sh [-n] [-k] list|build|install|test|clean [driver|board ...]
#
# With no names: every driver.  A board name (pi5, pi4, pi3, zero2w, pi2)
# stands for the drivers that board can use.  -n prints the commands only.
# The first failure stops the run; with -k the run goes on, lists every
# failed driver and make target at the end, and exits 1.  MAKE sets the make program.
set -eu

allDrivers="wifi bluetooth audio soc rp1 fan"
top=$(cd "$(dirname "$0")/.." && pwd)

die() {
	echo "drivers.sh: $1" >&2
	exit 2
}

# driversOf NAME: the drivers a driver or board name stands for.
driversOf() {
	case $1 in
	wifi|bluetooth|audio|soc|rp1|fan) echo "$1" ;;
	all)            echo "$allDrivers" ;;
	pi5)            echo "wifi bluetooth soc rp1 fan" ;;
	pi4|pi3|zero2w) echo "wifi bluetooth audio soc" ;;
	pi2)            echo "audio soc" ;;
	*)              die "unknown driver or board: $1" ;;
	esac
}

# targetsOf ACTION DRIVER: the make targets of that driver's own Makefile.
targetsOf() {
	case $1:$2 in
	build:wifi|build:fan)   echo module ;;
	build:bluetooth)        echo "module module-pi5 tools" ;;
	build:audio)            echo all ;;
	build:soc|build:rp1)    echo modules ;;
	install:bluetooth)      echo "install install-pi5" ;;
	install:*|test:*|clean:*) echo "$1" ;;
	*)                      die "unknown action: $1" ;;
	esac
}

dry=
keep=
while [ $# -gt 0 ]; do
	case $1 in
	-n) dry=1 ;;
	-k) keep=1 ;;
	*) break ;;
	esac
	shift
done
[ $# -gt 0 ] || die "usage: drivers.sh [-n] [-k] list|build|install|test|clean [driver|board ...]"
action=$1
shift
[ $# -gt 0 ] || set -- all

names=
for arg in "$@"; do
	expanded=$(driversOf "$arg") || exit 2
	for name in $expanded; do
		case " $names " in
		*" $name "*) ;;
		*) names="$names $name" ;;
		esac
	done
done

if [ "$action" = list ]; then
	echo "${names# }"
	exit 0
fi

failed=
for name in $names; do
	targets=$(targetsOf "$action" "$name") || exit 2
	for target in $targets; do
		echo "==> drivers/$name: make $target"
		[ -n "$dry" ] && continue
		status=0
		(cd "$top/drivers/$name" && ${MAKE:-make} "$target") || status=$?
		[ "$status" -ne 0 ] || continue
		[ -n "$keep" ] || exit "$status"
		failed="$failed drivers/$name:$target"
		break
	done
done

if [ -n "$failed" ]; then
	for item in $failed; do
		echo "FAILED: ${item%:*} (make ${item#*:})" >&2
	done
	exit 1
fi
