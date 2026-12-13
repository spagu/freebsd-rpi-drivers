#!/bin/sh
# Import the driver repositories into drivers/<name>, with their full history.
#
# usage: tools/import-history.sh [name ...]     (default: all six)
#
# Every commit is rewritten so that its files live under drivers/<name>, so
# "git log --follow" and "git blame" reach the first commit.  Tags become
# <name>-<version>.  "#12" in a commit message becomes "<repository>#12",
# because issue numbers are per repository.
#
# The rewrite gives the same result every time, so running the script again
# merges only what is new in the old repositories.  Use it until work has
# moved here; after that, delete it.
#
# Needs git-filter-repo in PATH.  SRC_URL sets where the repositories are.
set -eu

srcUrl=${SRC_URL:-https://github.com/spagu}
top=$(git rev-parse --show-toplevel)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT INT TERM

repoOf() {
	case $1 in
	wifi)      echo freebsd-rpi-wifi ;;
	bluetooth) echo freebsd-rpi-bt ;;
	audio)     echo freebsd-rpi-audio ;;
	soc)       echo freebsd-rpi-soc ;;
	rp1)       echo freebsd-rpi-rp1 ;;
	fan)       echo freebsd-rpi-fan ;;
	*)         echo "unknown driver: $1" >&2; return 1 ;;
	esac
}

importOne() {
	name=$1
	repo=$(repoOf "$name")
	git clone -q --single-branch --branch main "$srcUrl/$repo.git" "$work/$name"
	(
		cd "$work/$name"
		git filter-repo --quiet --force \
		    --to-subdirectory-filter "drivers/$name" \
		    --tag-rename "v:$name-" \
		    --message-callback "
import re
return re.sub(rb'(?<![\\w/&])#(\\d+)\\b', rb'$repo#\\1', message)"
	)
	cd "$top"
	git fetch -q --no-tags "$work/$name" main
	if git merge-base --is-ancestor FETCH_HEAD HEAD; then
		echo "$name: nothing new"
	else
		git merge -q --no-edit --allow-unrelated-histories \
		    -m "Import $repo into drivers/$name" FETCH_HEAD
		echo "$name: merged"
	fi
	git fetch -q "$work/$name" "refs/tags/*:refs/tags/*"
}

[ $# -gt 0 ] || set -- wifi bluetooth audio soc rp1 fan
for driver in "$@"; do
	importOne "$driver"
done
