# Access point mode: DFS channels (part 2)

How the access point of `cywfm` runs on the 5 GHz channels that need radar detection (DFS: 52-64 and 100-144) on the CYW43455 (Pi 4, Pi 5). Wide channels, chanspecs and the channel table are in the first part, [hostap-wide-dfs.md](hostap-wide-dfs.md), which also defines the marks **[O] [H] [S] [R] [U]**. The Zero 2 W has no 5 GHz band and is not concerned. The code was compiled on the Pi 4 (FreeBSD 15.1, 0 errors, 0 warnings) and ran there as an access point on channels 52 and 52:vht/80, with the Pi 5 as a 5 GHz station (marks **[M]**, [boards.md](boards.md), "Pi 4: DFS and wide access point channels").

**Decision (project owner).** Regulatory behaviour belongs to the firmware: the chip's firmware and its regulatory data (CLM) are the certified layer. The driver adds no prohibition of its own on top of the firmware, has no switch that turns DFS on or off, and forces nothing past it. It only passes the country (`hw.cywfm.country` or `ifconfig wlan0 country`, as before) and follows what the firmware reports.

## 1. What the sources say about the firmware

| Item | What is known | Mark |
| --- | --- | --- |
| radar support built in | the Pi 4 build tag has `dfsradar`; `cap` has `802.11h` on both chips | **[R]** ([net80211-design.md](net80211-design.md), section 9) |
| the `cac` word in `cap` | also present on the Zero 2 W, which has no 5 GHz band; so it cannot be read as "channel availability check" (in this firmware family it may name admission control for WMM) | **[R]**, meaning **[U]** |
| OpenBSD | no DFS logic at all; access points at 20 MHz on any channel; events 64-66 defined in `bwfmreg.h` (720-722), not handled | **[O]** |
| commands | `GET_RADAR` 242, `SET_RADAR` 243, `SET_SPECT_MANAGMENT` 244, `GET_SPECT_MANAGMENT` 245, `GET_BANDLIST` 140, `GET_BAND` 141; the same numbers in the header of the `release-v1.94.0` host driver and of the current one, and 140, 201, 217 there match this repo | **[H]** |
| values | radar detector: 0 off, 1 on, 2 simulated (`WL_RADAR_DETECTOR_*`, `WL_RADAR_SIMULATED`); spectrum management: 0 off, 1 loose 802.11h, 2 strict 802.11h, 3 strict 802.11d, 4 loose 802.11h with 802.11d (`SPECT_MNGMT_*`) | **[H]** |
| DFS status | `wl_dfs_status_t`: state (32 bits), duration (32 bits), cleared chanspec (16 bits), pad; states 0 idle, 1 pre-ISM CAC, 2 in-service monitoring, 3 CSA, 4 post-ISM CAC, 5 pre-ISM out-of-channel, 6 post-ISM out-of-channel. On the Pi 4 the variable is `dfs_status`, 12 bytes, and the duration counts milliseconds **[M]** | **[H]**, **[M]** |
| events | `DFS_AP_STOP` 65 "AP stopped due to DFS", `DFS_AP_RESUME` 66 "AP resumed due to DFS", `CSA_COMPLETE_IND` 80 | **[H]**; 65, 66 also **[O]** |
| CAC times | `dfs_preism` and `dfs_postism` appear in none of the sources read: name, unit and existence **[U]**. The CAC on channel 52 (GB) took 61 s in two runs **[M]** | **[U]**, **[M]** |
| regulatory data | the Pi 4 loads a CLM blob at bring-up (`clmload`, `cywfm_firmware.c`); which channels it marks radar or passive per country is only readable from the chip (`chanspecs`, `per_chan_info`) | **[R]**, contents **[U]** |

**Not in any source:** whether the firmware runs a CAC by itself after `SET_SSID` on a radar channel, how long, whether it beacons during it, whether it needs spectrum management switched on first, what it does on radar (stop, move with a channel switch announcement, wait for the non-occupancy period), whether `DFS_AP_STOP` is ever sent, and whether a simulated radar works on these builds.

## 2. What net80211 does with DFS (FreeBSD 15.1)

- `IEEE80211_C_DFS` in `ic_caps` makes `ieee80211_vap_setup()` set `IEEE80211_FEXT_DFS` on a hostap vap (`ieee80211.c` 625-633) **[S]**; `ifconfig wlan0 dfs` toggles it only with the capability (`IEEE80211_IOC_DFS`, `ieee80211_ioctl.c` 3390-3399) **[S]**.
- With the flag, a move to RUN on an `IEEE80211_CHAN_DFS` channel without CAC done becomes `IEEE80211_S_CAC` (`ieee80211_proto.c` 2841-2851) **[S]**. `hostap_newstate(CAC)` starts net80211's own timer (`ieee80211_dfs_cac_start()`, `ieee80211_hostap.c` 254-260): `net.wlan.cac_timeout`, 60 s, one value for every channel and country (`ieee80211_dfs.c` 61-64) **[S]**. On expiry `cac_timeout()` marks the frequency CAC-done and moves the vap to RUN (`ieee80211_dfs.c` 127-174, `ieee80211_cac_completeswitch()`, `ieee80211_proto.c` 2388-2407) **[S]**. "The driver is responsible for setting up the hardware to scan for radar on the channel, we just handle timing things out" (comment at `ieee80211_dfs_cac_start()`, 177-181) **[S]**.
- `ieee80211_dfs_notify_radar()` (295-397) puts every entry of the frequency on the non-occupancy list (`net.wlan.nol_timeout`, 30 min, 56-59), picks a new channel and, outside CAC, calls `ieee80211_csa_startswitch()` **[S]**. That moves every hostap vap to `IEEE80211_S_CSA` and asks the beacon code for a channel switch element (`ieee80211_proto.c` 2301-2322) **[S]**; the switch ends only in `ieee80211_csa_completeswitch()`, called from `ieee80211_beacon_update()` when the count runs out (`ieee80211_output.c` 3803-3810) **[S]**. `cywfm` never builds a beacon, so the vap would stay in CSA for ever.
- **Without** `IEEE80211_C_DFS` a hostap vap goes straight to RUN on a channel flagged `IEEE80211_CHAN_DFS` (`ieee80211_proto.c` 2841-2851) **[S]**: net80211 itself does not stop an access point on a DFS channel. It refuses only channels marked radar-detected (`IEEE80211_IS_CHAN_RADAR`) or `IEEE80211_CHAN_NOHOSTAP` (`setcurchan()`, `ieee80211_ioctl.c` 2006-2010) **[S]**. Today the table of `cywfm` has no `IEEE80211_CHAN_DFS` flag at all (`cywfmWlRadioCaps()` passes none) **[R]**: the only guard is `cywfmWlApChanOk()` **[R]**.

**What this means for `cywfm` (checked in the 15.1 sources):** without `IEEE80211_C_DFS` in `ic_caps`, `ieee80211_vap_setup()` never sets `IEEE80211_FEXT_DFS`, so the CAC override of `ieee80211_new_state_locked()` (2841-2851, it needs `FEXT_DFS`) never applies: a hostap vap goes straight to RUN even on a channel flagged `IEEE80211_CHAN_DFS`. net80211 does not refuse a DFS-flagged channel either; `setcurchan()` refuses only `IEEE80211_IS_CHAN_RADAR` and `IEEE80211_CHAN_NOHOSTAP`. The flag would therefore change nothing but the `ifconfig list chan` output, and `cywfm` does not set it. `NOHOSTAP` is set (with `hw.cywfm.ap_wide=1`) only on channels the firmware does not permit for an access point, never on a channel merely because it is a radar channel.

## 3. Who owns what

| Task | Owner |
| --- | --- |
| which channels are allowed in the country, which are radar or passive | the firmware (CLM, `chanspecs`, `per_chan_info`); the operator sets the country |
| channel availability check (CAC), its length per domain | the firmware **[M]** (61 s on 52, GB) |
| radar detection, the non-occupancy list, channel moves | the firmware **[U]** |
| beacons and probe responses, and silence during CAC | the firmware **[M]** (no beacon seen by a client during the 61 s) |
| the host's data frames | the driver: none before the firmware reports the channel in service |
| stopping the BSS on a radar event or an unexpected state | the driver follows the firmware: gate closed, vap to INIT |

net80211 is not told that DFS exists: no `IEEE80211_C_DFS`, no CAC state, no `ieee80211_dfs_notify_radar()`, no CSA. Its CAC timer is one value for every channel and its CSA path never completes without a driver-built beacon (section 2).

## 4. What the driver does (`driver/cywfm_apdfs.c`, `cywfm_wldfs.c`)

1. **Admission.** `cywfmWlApChanOk()` admits a 5 GHz channel the firmware lists: 20 MHz from `GET_VALID_CHANNELS` (the table), 40 and 80 MHz from `chanspecs` ([hostap-wide-dfs.md](hostap-wide-dfs.md)). Before the plan of every 5 GHz start, `per_chan_info` is read for each 20 MHz channel of the start (also with `ap_wide` 0). A channel marked inactive after radar (`0x10`) or passive without radar (`0x20` without `0x8`) is refused before any command, with the line `refused (...): the firmware does not permit it for an access point in the country set`. Radar (`0x8`, with or without passive) is admitted. An unanswered `per_chan_info` on 52-144 counts as radar, so the start waits for the firmware's status.
1a. **Channel list.** While the 5 GHz channels are the module's fixed fallback list (the firmware did not answer `GET_VALID_CHANNELS`), a 5 GHz start is refused with `channel N refused: the firmware's 5 GHz channel list is unknown (fixed fallback list in use)`. The driver has no 5 GHz range rule of its own: a sub-channel is only bounded by the 256 entries of the marks table.
2. **Radar start.** The data gate (`cywfmIfSetRunning(sc, false, false)`, which also flushes the send queue) is closed before the first command. The start sends the same commands as on any other channel, with no radar, spectrum management or CAC command. The firmware runs the CAC without them **[M]** (section 5).
3. **Waiting.** After the start, `dfs_status` is read at once and then once a second (a timeout task on `taskqueue_thread`). Each read goes through `cywfmWlDfsStep()`. State 2 (in service) opens the gate, logged with the elapsed time. States 1 and 4 (CAC) keep waiting. An idle state 0 is waited out for 5 s and then taken as "the firmware has no CAC to run". Only the firmware's answer that it does not know `dfs_status` (BCDC status -23, "unsupported") counts as no state: at the first read it opens the gate at once, since there is no state to follow and the firmware alone keeps the channel quiet. A timeout, any other error or an answer under 12 bytes is "not read" and keeps the gate closed; the next read tries again, `ap_cac_max` ends it. A state above 6 stops the BSS. An open the poll cannot make (the vap not yet in `RUN`) leaves the state at `cac` and is tried at the next read. The poll keeps the BSS generation it started with and acts under the com lock only while that BSS runs, by a compare-and-set from the state it read; the BSS stop cancels and drains it. A non-radar start opens a hostap vap's gate only after its start took; before, the gate was open from the entry to `RUN` on. CSA (3), out of channel (5, 6) or an unknown state stops the BSS. `hw.cywfm.ap_cac_max` (660 s, *live*, 0 = none) is a safety stop for a start that never gets into service; it is not the CAC time.
4. **In service.** States 2, 0, "unsupported" and "not read" keep the BSS. Any other state stops it: the gate closes in the poll task, the chanspec is read back and logged, and the vap goes to `INIT`.
5. **Events.** `DFS_AP_STOP` (65), `CSA_COMPLETE_IND` (80, added to the access point mask) and every other BSS-down event close the gate synchronously in the event task (`cywfmApDfsDown()`, under the com lock), before the vap goes to `INIT`. `DFS_AP_STOP` or `CSA_COMPLETE_IND` that comes while a start still sends its steps (after its `SET_SSID`) fails that start, as a failed `SET_SSID` does. `DFS_AP_RESUME` (66) is logged only: no automatic restart, since none of the sources shows what the firmware expects after it. After a channel move by the firmware (event 80 or CSA in `dfs_status`) the BSS is stopped, not followed: net80211 can only follow through its own CSA, which never completes here (section 2). `hw.cywfm.ap_channel` keeps the channel of the start, and the log line names the chanspec read back.
6. **Sysctls.** `hw.cywfm.ap_dfs_state` (`none`, `cac`, `service`, `stopped`; `stopped` stays until the next start), `ap_dfs_stops`, `ap_cac_max` ([sysctl.md](sysctl.md)).

## 5. Firmware behaviour

Measured on the Pi 4 (firmware 7.45.286, country GB, access point on channel 52 at 20 MHz, `ap_wide` 0, two runs) **[M]**:

- The firmware runs the CAC by itself after `SET_SSID` on a radar channel. The host sent no spectrum management, radar or CAC command; before the start `GET_SPECT_MANAGMENT` read 1 and `GET_RADAR` 0.
- `dfs_status` exists under that name: state 1 (CAC) from the start, the second word counting milliseconds (16.3 s, 32.7 s, 48.9 s at the reads), the cleared chanspec 0 during the CAC. After 61 s it reads state 2 with the cleared chanspec `0xd034`, and the driver opens the data gate.
- `per_chan_info` of channel 52 reads `0x2f` (valid, country, 5 GHz, radar, passive) before the start and `0xf` once the CAC is done. After a normal stop the same read gives `0xf` and a new start on 52 runs a new CAC; `0x10` (inactive after radar) did not appear without radar.
- The chanspec read back after the start is `0xd034`.

- A 5 GHz station (the Pi 5, scanning every 5 to 7 s) saw no beacon of the BSS during the CAC: 9 scans on channel 52 at 20 MHz, 11 on `52:vht/80`. The first sighting came 2 to 10 s after `dfs_status` reported state 2. The station then joined and passed traffic (ping 19 of 20, 20 MB over TCP in 16 s).

Not measured, **[U]**: that the firmware sends no other frame during the CAC (probe responses to directed probes were not tried), what it does on radar (stop, `DFS_AP_STOP`, `CSA_COMPLETE_IND`, the non-occupancy mark `0x10`: needs a radar signal), and whether a simulated radar works.
- `per_chan_info` takes a 20 MHz chanspec as input and answers with the bits of [hostap-wide-dfs.md](hostap-wide-dfs.md), section 2.
- The CLM marks the channels of each country correctly, which only the operator's choice of country makes true.

## 6. Board checks

The D rows of [hostap-test-plan.md](hostap-test-plan.md), section 6, are checks of the feature, not preconditions. Watch this first: **no beacon on the client during the first minute after a start on channel 52** (seen on the Pi 5, D5); the `dfs_status` lines and `in service after 61 s` were read on the Pi 4. The radar reaction (D8) needs `SET_RADAR` 2, a write that `hw.cywfm.fw_get` refuses; it stays a prepared step. Real radar (D9) needs a lab.
