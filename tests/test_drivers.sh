#!/bin/sh
# Host test of tools/drivers.sh: which drivers and make targets it picks.
set -u
cd "$(dirname "$0")/.." || exit 1
run="sh tools/drivers.sh"
failed=0
passed=0

# check NAME EXPECTED ACTUAL
check() {
	if [ "$2" = "$3" ]; then
		passed=$((passed + 1))
	else
		failed=$((failed + 1))
		printf 'FAIL %s\n  expected: %s\n  actual:   %s\n' "$1" "$2" "$3"
	fi
}

check "no name is every driver" "wifi bluetooth audio soc rp1 fan" "$($run list)"
check "pi5" "wifi bluetooth soc rp1 fan" "$($run list pi5)"
for board in pi4 pi3 zero2w; do
	check "$board" "wifi bluetooth audio soc" "$($run list $board)"
done
check "pi2" "audio soc" "$($run list pi2)"
check "no driver twice" "fan wifi bluetooth soc rp1" "$($run list fan pi5)"
for driver in $($run list); do
	check "$driver has a Makefile" yes "$([ -f "drivers/$driver/Makefile" ] && echo yes)"
	for action in build install test clean; do
		for target in $($run -n $action "$driver" | sed 's/.*make //'); do
			check "$driver has target $target" yes \
			    "$(grep -Eq "^([a-z ]* )?$target( [a-z ]*)?:" "drivers/$driver/Makefile" && echo yes)"
		done
	done
done
check "bluetooth builds the Pi 5 module too" \
    "module module-pi5 tools" "$($run -n build bluetooth | sed 's/.*make //' | xargs)"
check "real run calls make in the driver" "==> drivers/fan: make test called test" \
    "$(MAKE="echo called" $run test fan | xargs)"
MAKE=false $run test fan soc > /dev/null 2>&1
check "a failed make stops the run" 1 $?
out=$(MAKE=false $run -k test fan soc 2>&1)
check "-k exit code" 1 $?
check "-k runs every driver" 2 "$(echo "$out" | grep -c '^==> ')"
check "-k reports each failure" "drivers/fan (make test) drivers/soc (make test)" \
    "$(echo "$out" | sed -n 's/^FAILED: //p' | xargs)"
out=$(MAKE=true $run -k test fan soc 2>&1)
check "-k all good exit code" 0 $?
check "-k all good says nothing failed" 0 "$(echo "$out" | grep -c '^FAILED')"
out=$(MAKE=false $run -n -k test fan 2>&1)
check "-k with -n" 0 $?
check "-k before -n" 0 "$(MAKE=false $run -k -n test fan > /dev/null 2>&1; echo $?)"
$run list pi9 > /dev/null 2>&1
check "unknown name" 2 $?
$run fly fan > /dev/null 2>&1
check "unknown action" 2 $?
$run > /dev/null 2>&1
check "no action" 2 $?

# Kernel tree check: a fake uname -K and a fake sys/param.h.
fake=$(mktemp -d)
mkdir -p "$fake/bin" "$fake/sys/sys"
printf '#!/bin/sh\n[ "$1" = -K ] && echo 1501000\n' > "$fake/bin/uname"
chmod +x "$fake/bin/uname"
setTree() { printf '#define __FreeBSD_version %s\n' "$1" > "$fake/sys/sys/param.h"; }
runTree() { PATH="$fake/bin:$PATH" SYSDIR="$fake/sys" MAKE=true $run build fan 2>&1; }
setTree 1500068
out=$(runTree); status=$?
check "tree of another release stops the build" 2 $status
check "mismatch message names SYSDIR" 1 "$(echo "$out" | grep -c 'set SYSDIR=')"
setTree 1501007
runTree > /dev/null
check "tree of the same release builds" 0 $?
rm "$fake/sys/sys/param.h"
runTree > /dev/null
check "tree without param.h stops the build" 2 $?
setTree 1500068
PATH="$fake/bin:$PATH" SYSDIR="$fake/sys" MAKE=true $run -n build fan > /dev/null
check "-n does not check the tree" 0 $?
rm -rf "$fake"

echo "test_drivers: $passed passed, $failed failed"
[ "$failed" -eq 0 ]
