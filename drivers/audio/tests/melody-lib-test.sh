#!/bin/sh
# Host tests for tools/melody-lib.sh as play-test.sh and cycle-test.sh use
# it: a missing melody is built with "make melody" or the run stops with
# status 69 and a message that names the target.  The scripts are copied
# into a scratch driver directory; make, sysctl and kldstat are stubs.
# Prints PASS/FAIL per case and "N of M passed" at the end; exit status is
# non-zero if any case failed.
#
#   sh tests/melody-lib-test.sh

set -u

here=$(cd "$(dirname "$0")" && pwd)
tools=$here/../tools
work=$(mktemp -d "${TMPDIR:-/tmp}/melody-lib-test.XXXXXX") || exit 1
trap 'rm -rf "$work"' EXIT HUP INT TERM

total=0
passed=0

# Stub make: logs its arguments; builds a melody that does nothing unless
# $work/make.fail exists.
cat > "$work/make" <<'STUB'
#!/bin/sh
echo "$*" >> "$STUB_DIR/make.args"
[ -f "$STUB_DIR/make.fail" ] && exit 1
printf '#!/bin/sh\nexit 0\n' > "$STUB_DIR/driver/tools/melody"
chmod +x "$STUB_DIR/driver/tools/melody"
STUB
cat > "$work/sysctl" <<'STUB'
#!/bin/sh
[ "$1" = -n ] && echo 5
STUB
cat > "$work/kldstat" <<'STUB'
#!/bin/sh
exit 0
STUB
chmod +x "$work/make" "$work/sysctl" "$work/kldstat"

# Fresh scratch driver directory with copies of the scripts, no melody.
setup() {
	STUB_DIR=$work/state
	export STUB_DIR
	rm -rf "$STUB_DIR"
	mkdir -p "$STUB_DIR/driver/tools"
	cp "$tools"/melody-lib.sh "$tools"/play-test.sh "$tools"/cycle-test.sh \
	    "$tools"/cycle-test-lib.sh "$STUB_DIR/driver/tools/"
	echo pcm0: > "$STUB_DIR/sndstat"
}

# run SCRIPT ARGS...: runs the copied script with the stubs.
run() {
	s=$1
	shift
	MAKE=$work/make SYSCTL=$work/sysctl KLDSTAT=$work/kldstat \
	    KLDLOAD=true KLDUNLOAD=true DEVCTL=true SLEEP=true \
	    SNDSTAT=$STUB_DIR/sndstat PLAYTEST=$work/true \
	    sh "$STUB_DIR/driver/tools/$s" "$@" >"$work/out" 2>&1
	rc=$?
}

case_play_builds_melody() {
	setup
	run play-test.sh -s 1
	[ -x "$STUB_DIR/driver/tools/melody" ] &&
		grep -q "^-C $STUB_DIR/driver/tools/.. melody$" "$STUB_DIR/make.args" &&
		[ $rc -ne 69 ] && ! grep -q "melody-lib: .*; build it" "$work/out"
}

case_play_build_fails() {
	setup
	touch "$STUB_DIR/make.fail"
	run play-test.sh
	[ $rc -eq 69 ] && grep -q "build it with 'make melody'" "$work/out"
}

case_play_listen_builds() {
	setup
	run play-test.sh -l
	[ -x "$STUB_DIR/driver/tools/melody" ]
}

case_play_existing_not_built() {
	setup
	printf '#!/bin/sh\nexit 0\n' > "$STUB_DIR/driver/tools/melody"
	chmod +x "$STUB_DIR/driver/tools/melody"
	run play-test.sh
	[ ! -f "$STUB_DIR/make.args" ]
}

case_play_custom_melody_never_built() {
	setup
	MELODY=$STUB_DIR/nothere run play-test.sh
	[ $rc -eq 69 ] && [ ! -f "$STUB_DIR/make.args" ] &&
		grep -q "build it with 'make melody'" "$work/out"
}

case_cycle_builds_melody() {
	setup
	run cycle-test.sh -n 1 cycles
	[ -x "$STUB_DIR/driver/tools/melody" ] &&
		grep -q "melody$" "$STUB_DIR/make.args"
}

case_cycle_build_fails() {
	setup
	touch "$STUB_DIR/make.fail"
	run cycle-test.sh -n 1 playing
	[ $rc -eq 69 ] && grep -q "build it with 'make melody'" "$work/out"
}

case_cycle_leak_needs_melody() {
	setup
	touch "$STUB_DIR/make.fail"
	run cycle-test.sh leak
	[ $rc -eq 69 ]
}

case_cycle_refuse_needs_no_melody() {
	setup
	touch "$STUB_DIR/make.fail"
	run cycle-test.sh refuse
	[ ! -f "$STUB_DIR/make.args" ] && [ $rc -ne 69 ]
}

run_case() {
	total=$((total + 1))
	if "$1"; then
		passed=$((passed + 1))
		echo "PASS $1"
	else
		echo "FAIL $1"
	fi
}

for c in case_play_builds_melody case_play_build_fails case_play_listen_builds \
    case_play_existing_not_built case_play_custom_melody_never_built \
    case_cycle_builds_melody case_cycle_build_fails case_cycle_leak_needs_melody \
    case_cycle_refuse_needs_no_melody; do
	run_case "$c"
done

echo "$passed of $total passed"
[ "$passed" -eq "$total" ]
