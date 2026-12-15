# shellcheck disable=SC2154,SC2034 # variables come from the script that sources this file
# ensureMelody for play-test.sh and cycle-test.sh: makes sure the player
# "melody" exists.  Source this file after $here (the tools directory) and
# $melody (the player to run) are set; it only defines the function.
#
# When $melody is the one next to the scripts and is missing, it is built
# with the Makefile target "melody" of the driver directory (MAKE replaces
# the make command).  A player given through MELODY is never built.
# Fails with a message that names the target when the player is still
# missing, e.g. because the build failed or the board has no compiler.

ensureMelody() {
	[ -x "$melody" ] && return 0
	if [ "$melody" = "$here/melody" ]; then
		echo "melody-lib: $melody is missing, building it with: make melody" >&2
		${MAKE:-make} -C "$here/.." melody >&2
		[ -x "$melody" ] && return 0
	fi
	echo "melody-lib: $melody is missing; build it with 'make melody' in the driver directory" >&2
	return 1
}
