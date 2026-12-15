# Access point mode: the firmware side

Specification of the firmware commands, variables, events and payloads that `cywfm` needs to run the chip as an access point. Security (open, WEP, WPA2-PSK, WPA-PSK with TKIP and WPA/WPA2 mixed, keys, the RSN and WPA elements) is in [hostap-firmware-security.md](hostap-firmware-security.md). The net80211 side is in [hostap-net80211.md](hostap-net80211.md). The marks say what was read in a source, what was measured on a chip and what is unverified.

## Sources and marks

Every statement carries one mark:

| Mark | Meaning |
| --- | --- |
| **[O]** | from the OpenBSD driver `sys/dev/ic/bwfm.c`, `bwfmreg.h` (`master` of the source mirror, read) |
| **[R]** | from this repo, measured on a board (file named; for the access point itself the runs in [boards.md](boards.md#zero-2-w-as-access-point-0224-t81) and the Pi 4 and Pi 5 sections there) |
| **[U]** | unverified: to be checked on the chip, with the probe given |

Facts only, no code taken over. Command numbers are the BCDC `dcmd` codes (`driver/cywfm_bcdc.h`); a quoted name is a firmware variable sent with `GET_VAR` (262) or `SET_VAR` (263). All payloads little endian unless said otherwise; integers are 32 bits.

## 1. Which BSS configuration is the access point

- `cywfm` runs the access point on the primary interface, BSS configuration 0, interface index 0 (`driver/cywfm_wlapcfg.c`) **[R]**. OpenBSD has no other interface at all (`bwfm_hostap()`) **[O]**.
- The access point role needs no second BSS configuration: the runs use bsscfg 0 alone **[R]**. A station beside the access point needs one ([multi-vap.md](multi-vap.md)).
- A variable addressed to a bsscfg other than 0 has the form `bsscfg:<name>` NUL, then the index (32 bits), then the value. **[M]** Pi 4, 1.0.0, 2026-12-15, station on the home network: `fw_get=ssid@0` answers like `fw_get=ssid` (word `0x15`, the SSID length), `ssid@1` and `ssid@2` answer errno 2 (no such BSS configuration), `ap_isolate@1` and `wsec@1` errno 2: the firmware understands the prefix for an index other than 0; an answer from an existing bsscfg other than 0 needs a second BSS ([multi-vap.md](multi-vap.md)) **[U]**. For bsscfg 0 `cywfm` sends the plain names and interface index 0 in the BCDC header **[R]**.
- On bsscfg 0 `cywfm` sends `DOWN` and `apsta` = 0 before `SET_AP` **[R]**. So the chip runs as an access point only, with no station beside it. OpenBSD never sends `apsta` **[O]**.
- Capabilities: both chips answer `cap` with `ap sta ...`; neither list has `mbss` or `rsdb`; both have `mchan` and `802.11h`; only the Pi 4 list has `dualband` ([net80211-design.md](net80211-design.md), section 9) **[R]**.

## 2. Bringing the access point up

The order `cywfm` sends (`cywfmWlApConfig()`, `driver/cywfm_wlapcfg.c`) **[R]**, with OpenBSD (`bwfm_hostap()`) beside it **[O]**:

| Step | Command or variable | Value | `cywfm` | OpenBSD |
| --- | --- | --- | --- | --- |
| 1 | `mpc` | 0 (radio must not power down while no station is associated) | yes, first | yes, after security |
| 2 | `arp_ol`, `arpoe`, `ndoe` | 0 (ARP and neighbour offload off) | yes | 0 at every init (`bwfm_init()`) |
| 3 | `SET_REGULATORY` (47) | 1 for a country element in the beacon, else 0 **[M]** `GET_REGULATORY` reads 0 at load and 1 while the BSS runs with `ap_regulatory` 1 (the value read at load is written back at the stop); the beacon carries the country element (`COUNTRY<GB 1-13,20>` on channel 6) with 0 and with 1, identical, so the element does not depend on this value | with `hw.cywfm.ap_regulatory` 0 or 1 | no |
| 4 | `SET_BCNPRD` (76) | beacon interval in TU | when given | no (firmware default) |
| 5 | `SET_DTIMPRD` (78) | DTIM period in beacons | when given | no |
| 6 | `DOWN` (3) | 1 | yes | no (the radio stays up) |
| 7 | `apsta` | 0 | yes | no |
| 8 | `SET_INFRA` (20) | 1 | yes | yes |
| 9 | `SET_AP` (118) | 1 | yes | yes |
| 10 | `chanspec` | the 16-bit chanspec in a 32-bit word | yes | yes |
| 11 | `UP` (2) | 1 | yes | yes |
| 12 | security | `auth`, `wsec`, `mfp`, `wpa_auth`, `wme_bss_disable` (security file) | after `UP` | before step 1, radio up |
| 13 | WEP keys | `wsec_key` per key | after `UP` | from the key hook |
| 14 | `SET_SSID` (26) | join parameters with the SSID: this starts the BSS | yes | yes |
| 15 | `closednet` | 1 hidden SSID, 0 visible | yes, then `ap_isolate` | yes |
| 16 | `vndr_ie` | extra vendor elements for beacon, probe response, association response (below) | no | no |

OpenBSD also sends `SET_PM` (86) = 0 (constantly awake) in access point mode at init (`bwfm_init()`) **[O]**; `cywfm` already sends `SET_PM` 0 by default (`hw.cywfm.pm`).

**`SET_SSID` payload** (52 bytes, `cywfmWlSsidJoinParams()`) **[R]**:

| Offset | Size | Field | Value for an access point |
| --- | --- | --- | --- |
| 0 | 4 | SSID length | 1-32 |
| 4 | 32 | SSID | zero padded |
| 36 | 6 | BSSID | all zero, the default of `hw.cywfm.ap_bssid_bcast` **[R]**; OpenBSD: `ff:ff:ff:ff:ff:ff` **[O]**, here **[U]** |
| 42 | 2 | padding | 0 |
| 44 | 4 | number of chanspecs | 0 (the channel comes from `chanspec`) |
| 48 | 2 | chanspec | 0 |

OpenBSD sends 48 bytes (no chanspec slot) **[O]**.

**Chanspec.** The repo builds the 802.11ac layout (channel in bits 0-7, 20 MHz `0x1000`, 5 GHz `0xc000`, `cywfmWlChanspec()`), and joins on both chips succeed with it: `chanspec 0x100b` on the Zero 2 W **[R]**. A join may fall back to a scan when the chanspec is wrong; for an access point the value matters more. **[U]** probe: after the BSS is up, `sysctl hw.cywfm.fw_get=chanspec` must read back the value sent.

**Beacon and DTIM defaults.** Unknown **[U]**. `GET_BCNPRD` (75) and `GET_DTIMPRD` (77) are commands: `sysctl hw.cywfm.fw_get=75` and `=77`. Probe from the client board as well: `ifconfig wlan0 list scan` shows the beacon interval (`INT`) of the access point.

**Vendor elements.** `cywfm` sends no `vndr_ie`. The firmware builds the beacon and probe response itself, SSID, rates, RSN and WMM included, and clients join with nothing more **[R]**. The access point role needs no vendor element (no WPS).

**Which event confirms the BSS.** `cywfm` waits for none: the BSS counts as started when the steps succeed (the `BSS started` line, `driver/cywfm_ap.c`) **[R]**. Which of `SET_SSID` (0), `LINK` (16) with flag up and `AP_STARTED` (64) the firmware sends is **[U]**: all three are in the mask and logged.

## 3. Taking it down, back to station mode without a reload

| Step | `cywfm` `cywfmWlApConfigStop()` **[R]** | OpenBSD `bwfm_stop()` **[O]** |
| --- | --- | --- |
| 1 | wait 400 ms | - |
| 2 | `closednet` 0 | - |
| 3 | `SET_SSID` with all-zero join parameters (stops the BSS) | same |
| 4 | `DOWN` 1 | same |
| 5 | `SET_AP` 0 | same |
| 6 | `SET_REGULATORY` back to the value read at start, when read | `SET_INFRA` 0 |
| 7 | `UP` 1 | same |
| 8 | `mpc` 1 | `SET_PM` 2 (fast power save) |
| 9 | offloads, `mfp`, `wme_bss_disable` back to the values read | `mpc` 1 |

`apsta` is not restored. **[M]** A station join after a stop without a reload works: the Pi 4 (1.0.0, 2026-12-15) stopped its access point twice, `hostap-test.sh` created a station vap in the same loaded module (same module id) and the board was associated with its home network again each time (2 of 2). The station join of `cywfm` already sends `DOWN`, `SET_INFRA` 1, `SET_AUTH`, `SET_WPA_AUTH`, `SET_WSEC`, `SET_PM`, `UP` on every join (`cywfm_assoc.c`), so a join after step 7 sets the station security again.

## 4. Events while the access point runs

Event numbers from OpenBSD `bwfmreg.h` **[O]**. The 48-byte event message is decoded by `cywfmEventParse()`; the station's address is the `addr` field (offset 24) **[O][R]**.

| Event | No. | Meaning in access point mode | `cywfm` | OpenBSD |
| --- | --- | --- | --- | --- |
| `AUTH_IND` | 4 | a station authenticated | enabled, no action | enabled; turned into a fake open-system authentication request for net80211; data not used (`bwfm_rx_auth_ind()`) |
| `ASSOC_IND` | 8 | a station associated; event data = the elements of its association request (after the capability and listen interval fields), `datalen` bytes | a node with those elements, when `hw.cywfm.ap_evcheck` passes | fake association request with those elements (`bwfm_rx_assoc_ind()`) |
| `REASSOC_IND` | 10 | as 8, reassociation; data holds the elements only, no current-AP field | as 8 | as 8, an all-zero current-AP address inserted |
| `DEAUTH_IND` | 6 | the station sent a deauthentication; `reason` = its 802.11 reason code **[U]** | the station leaves | fake deauthentication (`bwfm_rx_leave_ind()`) |
| `DISASSOC_IND` | 12 | the station sent a disassociation | the station leaves | fake disassociation |
| `DEAUTH` | 5 | the access point itself removed the station (after command 201, or by its own decision **[U]**) | the station leaves | not enabled in this mode |
| `DISASSOC` | 11 | own disassociation | the station leaves | not enabled |
| `LINK` | 16 | reason 4 (`LINK_BSSCFG_DIS`): a secondary BSS went down | BSS up or down by the link flag | not enabled |
| `MIC_ERROR` | 17 | TKIP Michael failure, flag `0x04` for the group key; `cywfm` (in the station mask, both roles) passes it to `ieee80211_notify_michael_failure()` while a TKIP group key is held ([hostap-firmware-security.md](hostap-firmware-security.md), section 6) | passed on (above) | - |
| `EAPOL_MSG` | 25 | - | - | enabled, no handler |
| `AP_STARTED`, `DFS_AP_STOP`, `DFS_AP_RESUME` | 64, 65, 66 | defined (DFS: the access point stopped or resumed because of radar) | 64 BSS up, 65 BSS down, 66 logged ([hostap-dfs.md](hostap-dfs.md)) | defined in `bwfmreg.h` (720-722), not handled |

- **Status and reason.** OpenBSD reads neither field **[O]**. `cywfm` takes a join when `status` is 0 (`hw.cywfm.ap_evcheck` 1, the default), and the joins of the runs pass it **[R]**. What the firmware puts in `reason` and `auth_type` is **[U]**: the `cywfmEvAssoc()` log line prints status, reason and address.
- **Mask.** The mask of `cywfm` (`cywfmEvTable` in `cywfm_evhandlers.c`) has 0, 3, 5, 6, 7, 9, 11, 12, 16, 19, 26 and 69 **[R]**, and 17. For access point mode add 4, 8, 10, and for diagnosis 64, 65, 66 and `PRUNE` (23, the station limit question of section 5). All fit the 18-byte `event_msgs` mask; `cywfmEventMaskAp()` (`cywfm_event.c`) sets exactly these bits on top of a mask. In AP mode, 5, 6, 11, 12 and 16 must go to the access point code, not to the station state machine `cywfmAssocEvent()`.
- **Size.** Association request elements are bytes from the air; check `datalen` against the queue entry (2048 bytes, `CYWFM_EV_DATA_MAX`) and walk them with the same checks as escan results.

## 5. Stations

| Action | Command or variable | Payload | Source |
| --- | --- | --- | --- |
| list | `GET_ASSOCLIST` (159), a get | in: count = capacity (32 bits); out: count, then count addresses of 6 bytes | read with capacity 128 on the Zero 2 W (below) **[R]**; OpenBSD does not use it **[O]** |
| details | `sta_info` (`GET_VAR`) | in: the 6-byte address right after the name and NUL; out: the layout below | `bwfm_update_node()` **[O]** |
| remove | `SCB_DEAUTHENTICATE_FOR_REASON` (201), a set | 12 bytes: reason code (32 bits), address, 2 bytes of padding | `cywfmWlScbVal()`: with 10 bytes the firmware answered status -14 in 6 of 6; with these 12 it answered status 0 in 10 of 10 and the client left each time (run d14) **[R]**; OpenBSD has no way to remove a station **[O]** |
| authorise | `SET_SCB_AUTHORIZE` (121), a set | 6-byte address | only with `hw.cywfm.ap_scb_authorize` 1, when `hostapd` authorises the station **[R]**; OpenBSD never **[O]** |
| unauthorise | `SET_SCB_DEAUTHORIZE` (122) | 6-byte address | as 121 |

- **Control frame size.** The command form of `fw_get` takes an answer of up to 8192 bytes (`CYWFM_FWPROBE_OUT_MAX`, as the control path, `CYWFM_CTL_RX_MAX`). A list of 128 addresses (772 bytes) fits: `sysctl hw.cywfm.fw_get=159/772+80000000` (capacity 128 in the first word). Read from a chip on the Zero 2 W: accepted, 772 bytes **[R]**. Whether the firmware accepts a capacity below its own maximum is **[U]**.
- **`sta_info` layout** as `cywfmWlApStaInfo()` decodes it (`driver/cywfm_wlapsta.c`), **[M]** read from the Pi 4 (1.0.0, 2026-12-15, `fw_get=sta_info+<address>`, 4 associations of 2 stations): `ver` 4, `len` 200, flags `0x0002e01b` in every read (authenticated `0x8`, associated `0x10`, WMM `0x2`, HT `0x2000`, statistics valid `0x4000`, plus `0x1`, `0x8000` and `0x20000`, unnamed here); authorised `0x20` was never set, and the station passed traffic with `ap_scb_authorize` 0, so the flag is not a sign of a working open association. Offsets as listed below hold: rates 12 at 28, `in` at 44 (2 s right after the join), listen interval 1000 at 48, `tx_pkts`, `tx_failures`, `rx_ucast_pkts`, `rx_mcast_pkts` at 52-64 (6, 1, 7, 2 on a first read), `tx_rate` and `rx_rate` 65000 kbit/s at 68 and 72; the association ID at 152 reads `0xc001` (AID 1 with bits 14 and 15 set), equal to net80211's AID. Check `ver` and `len` before reading further: 0 `ver` (16), 2 `len` (16), 4 `cap` (16), 8 `flags`, 12 `idle` (seconds since the last packet), 16 address, 24 rate count, 28 rates (16 bytes, 500 kbit/s units, top bit basic), 44 `in` (seconds associated), 48 listen interval (ms); version 3 and up: 52 `tx_pkts`, 56 `tx_failures`, 60 `rx_ucast_pkts`, 64 `rx_mcast_pkts`, 68 `tx_rate`, 72 `rx_rate` (kbit/s; OpenBSD has seen `0xffffffff` during association). Flags: `0x8` authenticated, `0x10` associated, `0x20` authorised (not set in the reads above), `0x100` in power save, `0x2` WMM, `0x2000` HT, `0x100000` VHT, `0x4000` statistics valid. The association ID at 152 (version 4 and up) read as above **[M]**; other offsets past 72 are not decoded.
- **When authorising is needed.** Not for traffic: with the default `ap_scb_authorize` 0, WPA2 clients pass pings after the handshake **[R]**. OpenBSD runs WPA2 access points without it too **[O]**.
- **Station limit.** Neither `cywfm` nor OpenBSD sets or reads one. `maxassoc` is a firmware variable name used elsewhere **[U]**: `sysctl hw.cywfm.fw_get=maxassoc` **[M]** reads 8 on the Pi 4 (1.0.0). What the firmware does with one station too many (refusal in the association response, event `PRUNE` 23 or nothing) is **[U]**.
- **Ageing.** Whether the firmware removes idle stations by itself and reports it with `DEAUTH` (5) is **[U]**.

## 6. Data path in access point mode (SDIO, SDPCM, BCDC)

- **Interface index.** 0 in the BCDC data header both ways, for bsscfg 0 (OpenBSD has only 0) **[O][R]**. Events from the access point carry interface index 0 and bsscfg 0 **[U]**: the repo parses both fields (`ifIdx`, `bssIdx`).
- **Addressing.** The host sends 802.3 frames; the destination address selects the station, a group address goes to all stations with the group key (no per-station field anywhere in the BCDC path); pings pass both ways in the runs **[R]**. Frames from stations arrive as 802.3 with the station as source **[O][R]**.
- **EAPOL.** Through the data path in both directions, type `0x888e`, as in station mode **[O][R]**. `cywfm` empties the transmit queue before a pairwise key **[R]**.
- **Flow control.** `cywfm` does not set `tlv` and skips the signal words through the BDC data offset **[R]**, so the host has no per-station credits or power-save state. The only gates stay the SDPCM credit and the per-precedence fifo mask, shared by all stations: a slow or sleeping station that fills the firmware's buffers may stop the fifo for everyone **[U]**; watch `hw.cywfm` flow stop counters with two clients, one asleep.
- **Power save.** Without signalling, buffering for stations in power save and delivery of group frames after the DTIM beacon are done by the firmware **[U]**; the `sta_info` flag `0x100` is taken to show a sleeping station **[U]**.
- **Intra-BSS forwarding.** `ap_isolate`: 0 lets the firmware bridge frames between associated stations itself, 1 stops it **[U]**; `cywfm` sets it from net80211's `IEEE80211_F_NOBRIDGE` at each start; OpenBSD does not set it **[O]**. **[M]** Pi 4 as access point, Pi 5 and Zero 2 W as stations on channel 6 (1.0.0, 2026-12-15): `ap_isolate` reads 0 at load and with `apbridge` on, 1 after `ifconfig wlan0 -apbridge` and a new start; with 0 the two stations ping each other (Pi 5 to Zero 2 W 9 of 10, Zero 2 W to Pi 5 10 of 10 on the first pings, then 3 of 3 in most rounds), with 1 every ping between them failed (10 of 10 and 7 rounds of 3 lost on the Pi 5, the Zero 2 W the same). Whether bridged frames (unicast between stations, and group frames from a station) also reach the host is **[U]**; the answer decides whether net80211's own bridging must be off (see [hostap-net80211.md](hostap-net80211.md)). The access point's `rx_packets` rose by 3 to 8 per 10 s in both modes, so whether bridged frames also reach the host is **[U]**.
- **Receive port gate.** The repo drops everything but EAPOL before the pairwise key (`CYWFM_RXD_PORT`) with one gate for the one access point **[R]**; in access point mode the gate must be per station.

## 7. Limits

| | Pi 4 and Pi 5 (CYW43455, 7.45.286) | Zero 2 W (43436, 7.45.96.s1) |
| --- | --- | --- |
| bands | 2.4 and 5 GHz (`dualband`) **[R]**; station mode lists 11 and 25 channels **[R]** | 2.4 GHz only (no `dualband`) **[R]** |
| width | the module offers 20 MHz, and 40 and 80 MHz at 5 GHz with `hw.cywfm.ap_wide=1` ([hostap-wide-dfs.md](hostap-wide-dfs.md)) **[R]** | 20 MHz in the module **[R]**; 40 MHz **[U]** |
| DFS channels | the firmware build has `dfsradar` and `cap` has `802.11h` **[R]**; `per_chan_info` marks radar (`0x8`) and passive (`0x20`) channels and the firmware runs the 61 s channel availability check by itself **[M]**; its report of `DFS_AP_STOP` is **[U]**. The firmware decides ([hostap-dfs.md](hostap-dfs.md)) | - |
| stations | `maxassoc` **[U]** | `maxassoc` **[U]** |
| other | `cap` lacks `mbss`, `rsdb`: one BSS | single stream (`clm_ss_siso` in the build tag) **[R]** |

## 8. Open questions only a chip can answer

1. Defaults at load, read-only: `fw_get` of `apsta`, `mpc`, `maxassoc`, `ap_isolate`, `closednet`, `wme_bss_disable`, `mfp`, `wsec`. Errno 45 means unknown name.
2. Whether step 6 (`DOWN`) and step 7 (`apsta` 0) are needed.
3. `SET_SSID` with a broadcast BSSID; which event (0, 16, 64) confirms the BSS.
4. `chanspec` read back after `UP`; beacon interval and DTIM seen from the client board.
5. `status`, `reason`, `auth_type`, `ifIdx`, `bssIdx` of events 4, 5, 6, 8, 10, 12.
6. Whether `GET_ASSOCLIST` takes a capacity of 80; `sta_info` `ver` and `len`.
7. Whether frames bridged by the firmware reach the host; the default of `ap_isolate`.
8. A return to station mode after stop, without a reload: a WPA2 join must work as before.

`hw.cywfm.fw_get` read variables without an input buffer only. It also takes `sta_info+<address in hex>` and the get commands by number, `75`, `77`, `117` and `159/772+80000000`, and refuses every command number that is not a get ([sysctl.md](sysctl.md), Commands); not run on a chip yet. The probes are in [hostap-test-plan.md](hostap-test-plan.md).
