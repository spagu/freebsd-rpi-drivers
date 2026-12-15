#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#
# Board checks for DFS and wide access point channels (rows D3-D6 of
# docs/hostap-test-plan.md, W7-W10 of the same section) on a board that
# has only its Wi-Fi link, and gives that link back whatever happens.
#
#   sh tools/dfs-wide-check.sh dry  [options]   restore path only: vap on the
#                 home channel, no DFS, no wide channel
#   sh tools/dfs-wide-check.sh dfs  [options]   access point on channel 52
#                 (20 MHz, ap_wide 0), CAC watched, then a second start
#   sh tools/dfs-wide-check.sh wide [options]   ap_wide 1 (module reloaded),
#                 channels 36:ht/40, 36:vht/80, 48:vht/80, 1:ht/40
#
#   -c country   country of the vap (default GB); the board goes home with
#                the country it had (-H, default GB)
#   -H country   country of the restore
#   -m module    module the restore loads again (default
#                /boot/modules/cywfm.ko; the wide phase reloads it too)
#   -C channel   dry: channel (default 1)
#   -t seconds   dfs: longest wait for "in service" (default 150)
#   -l seconds   dead-man limit (default 600)
#   -y           take wlan0 away (the board loses its Wi-Fi link): run it
#                detached, `daemon -f -o out sh tools/dfs-wide-check.sh ...'
#
# The dead-man is a daemon(8) sleeper: after the limit it runs
# `hostap-test.sh home' unless the run finished.  The run ends with the same
# call, so the module is the booted one (ap_wide unset) and wlan0 is a
# station on the home network again.  The log is /tmp/cywfm-dfswide.log.
# Nothing here chooses whether a channel may be used: the country in force
# and the firmware decide, a refused start is a result.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
phase=${1:-}
case $phase in dry|dfs|wide) shift ;; *) echo "usage: $0 dry|dfs|wide [-c country] [-H country] [-m module] [-C channel] [-t s] [-l s] -y" >&2; exit 64 ;; esac
country=GB; homeCountry=GB; module=/boot/modules/cywfm.ko; dryChan=1; casWait=150; limit=600; yes=0
while getopts "c:H:m:C:t:l:y" opt; do
	case $opt in
	c) country=$OPTARG ;; H) homeCountry=$OPTARG ;; m) module=$OPTARG ;; C) dryChan=$OPTARG ;;
	t) casWait=$OPTARG ;; l) limit=$OPTARG ;; y) yes=1 ;;
	*) exit 64 ;;
	esac
done
[ "$yes" -eq 1 ] || { echo "$0: wlan0 is removed; run detached and pass -y" >&2; exit 64; }
[ "$(id -u)" -eq 0 ] || exit 77
case $casWait$limit$dryChan in *[!0-9]*) exit 64 ;; esac

log=/tmp/cywfm-dfswide.log
doneFile=/tmp/cywfm-dfswide.done; deadFile=/tmp/cywfm-dfswide.dead
syslog=/var/log/messages
ssid=cywfm-test
say() { echo "$(date +%H:%M:%S) $*" >> "$log"; }
get() { sysctl -n "hw.cywfm.$1" 2>/dev/null; }

# New kernel lines of the module since the last call (byte offset of the
# syslog file in $lastOff), without the syslog prefix.
lastOff=$(wc -c < "$syslog" | tr -d ' ')
newLines() {
	size=$(wc -c < "$syslog" | tr -d ' ')
	[ "$size" -gt "$lastOff" ] &&
	    tail -c +$((lastOff + 1)) "$syslog" | head -c $((size - lastOff)) |
	    sed -n 's/^.* kernel: //p' | grep "cywfm" | grep -v -E "fw_get [a-z_0-9]+ \+[0-9a-f]+: (00 )+00$"
	lastOff=$size
}

# One firmware read, with its answer rows (hex) as they were logged.
fwRead() {
	sysctl "hw.cywfm.fw_get=$1" > /dev/null 2>&1 || say "fw_get $1: refused by the module"
	sleep 1
	newLines >> "$log"
	sysctl -n hw.cywfm.fw_get 2>/dev/null | sed "s/^/$(date +%H:%M:%S) fw_get $1 -> /" >> "$log"
}

# Dead-man: after $limit seconds the board goes home unless the run is done.
rm -f "$doneFile" "$deadFile" "$deadFile.sup"
: > "$log"
say "start: $phase, country $country, limit $limit s, $(uname -srm), module $(get version)"
daemon -f -P "$deadFile.sup" -p "$deadFile" sh -c "sleep $limit; [ -e $doneFile ] && exit 0; kill $$ 2>/dev/null; sleep 5; sh $HERE/hostap-test.sh home -c $homeCountry -m $module >> $log 2>&1; touch $doneFile"

# shellcheck disable=SC2329  # run by the trap
goHome() {
	trap - EXIT INT TERM
	ifconfig wlan0 destroy 2>/dev/null
	kenv -u hw.cywfm.ap_wide 2>/dev/null
	say "home: hostap-test.sh home"
	sh "$HERE/hostap-test.sh" home -c "$homeCountry" -m "$module" >> "$log" 2>&1
	rc=$?
	touch "$doneFile"
	pkill -P "$(cat "$deadFile" 2>/dev/null)" 2>/dev/null
	kill "$(cat "$deadFile" 2>/dev/null)" 2>/dev/null
	kill "$(cat "$deadFile.sup" 2>/dev/null)" 2>/dev/null
	say "end: home rc $rc, ap_wide $(get ap_wide), module $(get version)"
	exit "$rc"
}
trap goHome EXIT
trap 'exit 130' INT TERM

# The vap, as hostap-test.sh makes it.
makeVap() {
	service devd stop > /dev/null 2>&1
	service netif stop wlan0 > /dev/null 2>&1
	ifconfig wlan0 destroy 2>/dev/null
	if [ "$phase" = wide ]; then
		kldunload cywfm || say "kldunload failed"
		kenv hw.cywfm.ap_wide=1
		kldload "$module" || say "kldload failed"
		sleep 4
	fi
	say "ap_wide $(get ap_wide), stage $(get stage), $(get version)"
	newLines > /dev/null
	ifconfig wlan0 create wlandev cywfm0 wlanmode hostap country "$country" 2>&1 | sed "s/^/$(date +%H:%M:%S) create: /" >> "$log"
	ifconfig wlan0 > /dev/null 2>&1 || { say "FAIL: no vap"; exit 1; }
	say "vap created"
	fwRead chanspecs
	fwRead per_chan_info+34d00000
	fwRead per_chan_info+64d00000
}

# apStart spec: start the BSS on ifconfig channel spec $1 and read what the
# firmware took; the BSS stays up for $2 seconds.
apStart() {
	say "== start: ifconfig wlan0 ssid $ssid channel $1 up"
	newLines > /dev/null
	ifconfig wlan0 ssid "$ssid" channel "$1" up 2>&1 | sed "s/^/$(date +%H:%M:%S) ifconfig: /" >> "$log"
	sleep "$2"
	newLines >> "$log"
	say "status: $(ifconfig wlan0 | grep -E 'status|channel' | tr -s '\t ' ' ' | tr '\n' ';')"
	say "ap_running $(get ap_running) ap_channel $(get ap_channel) ap_chanspec $(get ap_chanspec) ap_dfs_state $(get ap_dfs_state)"
	fwRead chanspec/x
	fwRead 'dfs_status/x'
}

apStop() {
	ifconfig wlan0 down 2>&1 | sed "s/^/$(date +%H:%M:%S) down: /" >> "$log"
	sleep 3
	newLines >> "$log"
	say "after stop: ap_running $(get ap_running) ap_dfs_state $(get ap_dfs_state)"
}

# dfs: the BSS on 52, dfs_status and the module's state every 5 s until
# "service" or $casWait seconds.
dfsWatch() {
	say "== channel 52: per_chan_info and the firmware's CAC (country $country)"
	newLines > /dev/null
	fwRead per_chan_info+34d00000
	fwRead 242
	fwRead 245
	t0=$(date +%s)
	ifconfig wlan0 ssid "$ssid" channel 52 up 2>&1 | sed "s/^/$(date +%H:%M:%S) ifconfig: /" >> "$log"
	n=0
	while :; do
		el=$(($(date +%s) - t0))
		st=$(get ap_dfs_state)
		say "t=$el s: ap_dfs_state $st, ap_running $(get ap_running), ifconfig: $(ifconfig wlan0 | grep -E 'status' | tr -s '\t ' ' ')"
		[ $((n % 3)) -ne 0 ] || fwRead 'dfs_status/x'
		newLines >> "$log"
		case $st in service|stopped|none) [ "$el" -gt 3 ] && break ;; esac
		[ "$el" -lt "$casWait" ] || { say "limit $casWait s reached"; break; }
		n=$((n + 1))
		sleep 5
	done
	say "ap_running $(get ap_running) ap_channel $(get ap_channel) ap_chanspec $(get ap_chanspec) ap_dfs_state $(get ap_dfs_state)"
	fwRead chanspec/x
	fwRead 'dfs_status/x'
	fwRead per_chan_info+34d00000
	apStop
	say "== channel 52 again after the stop (D10)"
	fwRead per_chan_info+34d00000
	apStart 52 12
	apStop
}

case $phase in
dry)
	makeVap
	apStart "$dryChan" 8
	apStop
	;;
dfs)
	makeVap
	dfsWatch
	;;
wide)
	makeVap
	apStart 36:ht/40 8
	apStop
	apStart 36:vht/80 8
	apStop
	apStart 48:vht/80 8
	apStop
	apStart 1:ht/40 5
	apStop
	;;
esac
exit 0
