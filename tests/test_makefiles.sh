#!/bin/sh
# Host test of the Makefiles: under make -j all command lines of a target run
# in one shell, so a relative cd outside a subshell leaks into the next line.
# Fails for every target with two or more command lines of which one starts
# with a cd that is not inside a subshell: write (cd dir && command).
set -u
cd "$(dirname "$0")/.." || exit 1

files=$(find . -path ./.git -prune -o \( -name Makefile -o -name '*.mk' \) -type f -print | sort)
bad=$(for f in $files; do
	awk -v file="$f" '
	function flush(   i) {
		if (n >= 2)
			for (i = 1; i <= n; i++)
				if (cmd[i] ~ /^[@+-]*[ \t]*cd[ \t]/)
					printf "%s:%d: target %s: cd outside a subshell: %s\n", file, ln[i], target, cmd[i]
		n = 0
	}
	/^[ \t]*(#|$)/ { next }
	/^\./ { next }
	/^\t/ {
		if (!cont) { n++; cmd[n] = substr($0, 2); ln[n] = NR }
		cont = ($0 ~ /\\$/)
		next
	}
	{ flush(); cont = 0; target = $0; sub(/:.*/, "", target) }
	END { flush() }' "$f"
done)

if [ -n "$bad" ]; then
	echo "$bad"
	echo "FAIL: $(echo "$bad" | wc -l | tr -d ' ') cd lines break make -j"
	exit 1
fi
echo "Makefiles: no cd leaks between command lines"
