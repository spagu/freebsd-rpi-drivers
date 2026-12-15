# Access point mode: security on the firmware side

Second part of [hostap-firmware.md](hostap-firmware.md), which defines the marks **[O]** (OpenBSD `bwfm(4)`), **[R]** (this repo, measured) and **[U]** (unverified, with a probe) and lists the sources.

## 1. Settings per network type

The settings go in at step 12 of the start sequence: after `UP` and before `SET_SSID` in `cywfm`, before `SET_AP` with the radio up in OpenBSD. `cywfm` sends the commands `SET_AUTH` (22), `SET_WSEC` (134) and `SET_WPA_AUTH` (165), as the station join does, and the access point runs with them **[R]**. The variables `auth`, `wsec` and `wpa_auth` (`hw.cywfm.ap_sec_vars` 1) are **[U]**.

| Network | `auth` | `wsec` | `wpa_auth` | `mfp` | `wme_bss_disable` |
| --- | --- | --- | --- | --- | --- |
| open | 0 | 0 | 0 | 0, a refusal ignored **[R]**; 0 **[O]** | not sent |
| WEP, open system | 0 **[O][R]** | 1 **[O][R]** | 0 | as open | not sent |
| WEP, shared key | 1: WEP-40 and WEP-104 clients with a shared key join **[R]** | as above | 0 | as open | not sent |
| WPA2-PSK, CCMP | 0 | 4 **[O][R]** | `0x80` (`WPA2_AUTH_PSK`) | 0 for no 802.11w (both chips read `mfp` 1 after a load **[R]**, so it must be sent) | 1, or 0 when the RSN capabilities of the element have a replay counter field (bits 2-3) other than 0 **[R]**; OpenBSD: 1 always **[O]** |
| WPA-PSK (WPA1), TKIP | 0 | the cipher bits of the WPA element's group and pairwise suites: 2 for TKIP alone, 6 with a CCMP pairwise suite **[O][R]** | `0x04` (`WPA_AUTH_PSK`) **[O][R]** | 0, as for WPA2 **[R]** | not sent **[R]** |
| WPA/WPA2 mixed | 0 | the bits of both elements, but only for one pairwise cipher the same in both elements (`wpa_pairwise=TKIP`, `rsn_pairwise=TKIP`: 2; both CCMP: 4); anything else is refused at the start (`CYWFM_WL_PAIR_DIFF`), see "Mixed mode" below | `0x84` = `0x04` \| `0x80` **[O]**; with it the firmware beacons both elements **[R]** | 0 | from the RSN element, as for WPA2 |

Values: `wsec` WEP 1, TKIP 2, AES 4; `wpa_auth` WPA-PSK 4, WPA2-PSK `0x80` (`driver/cywfm_wlkey.h`) **[R]**; `bwfmreg.h` (`BWFM_WSEC_*`, `BWFM_WPA_AUTH_*`, `BWFM_AUTH_OPEN` 0, `BWFM_MFP_NONE` 0) **[O]**.

**Order.** `cywfm` sends `wme_bss_disable` (WPA2 only), `auth`, `wsec`, `mfp`, `wpa_auth` (`driver/cywfm_wlapcfg.c`) **[R]**. OpenBSD (`bwfm_hostap()`): `wme_bss_disable` 1, `wpa_auth`, `wsec`, `auth` 0, `mfp` 0 **[O]**. Both send `mfp` after `wsec`.

**WPA element.** `cywfm` reads the WPA element as the RSN element: OUI `00:50:f2`, cipher type 2 TKIP and 4 CCMP, AKM type 2 PSK; it sets `wpa_auth` 4 and sends no `wme_bss_disable`, and a WPA-TKIP client joins **[R]**. OpenBSD derives `wpa_auth` and `wsec` from its own configuration: `WPA_PSK` (4) for WPA, `WPA2_PSK` (`0x80`) for RSN, both for both; `wsec` `TKIP` (2) when the group or a pairwise cipher is TKIP, `AES` (4) for CCMP (`bwfm_hostap()`) **[O]**. Neither `cywfm` nor OpenBSD sends the WPA element to the firmware: it builds it from those values, like the RSN element (section 2). `cywfm` reads `iv_wpa_ie`, net80211's split of `hostapd`'s `APPIE` blob (`setwparsnie()` in `ieee80211_ioctl.c`: the vendor element of the blob, the RSN element first in a mixed blob) **[S]**, and takes TKIP only from a WPA element or from the RSN element of a mixed network; a WPA2-only element with TKIP stays refused. In a mixed network the two group ciphers must agree (one group key). The code is `cywfmWlApSecurity()` (`driver/cywfm_wlapsec.c`).

**Mixed mode: one `wsec`, two elements.** Measured (CYW43455, `wpa=3`, `wpa_pairwise=TKIP`, `rsn_pairwise=CCMP`, `wsec` 6): the firmware's WPA element listed pairwise TKIP and CCMP, its RSN element TKIP and CCMP, while `hostapd`'s own elements, which message 3 carries, listed TKIP only and CCMP only; `wpa_supplicant` ended at `IE in 3/4 msg does not match with IE in Beacon/ProbeResp`. The firmware gets no element from `cywfm`, only `wsec` and `wpa_auth`, and builds both from them, every cipher bit of `wsec` in both lists, TKIP first **[R]**. `cywfm` has no input that sets a list per element. `hostapd` writes CCMP before TKIP (`wpa_cipher_put_suites()`, `src/common/wpa_common.c`) and `wpa_supplicant` compares the elements byte for byte, loosening only for a fast-transition association (`wpa_compare_rsn_ie()`, same file) **[S]**. So the answer is the second one: the module cannot make the elements equal; the access point must name the same single pairwise cipher in both (`wpa_pairwise=CCMP`, `rsn_pairwise=CCMP`, or both TKIP), also equal to the group cipher. Two ciphers in one element can never match the firmware's order. The module refuses any other mixed configuration before a command, with the log line `BSS start refused before any command: pairwise ciphers of the WPA and RSN elements differ or list two`. Measured: TKIP and CCMP refused before any command, 1 of 1; CCMP in both elements joined in 3 s with no element mismatch, 1 of 1 (the client's scan record had a 22-byte WPA element and a 20-byte RSN element and hostapd set 46 bytes, 2 + 22 + 2 + 20, lengths equal, bytes not dumped); TKIP in both elements: the client never listed the network, 0 of 2, so a TKIP mixed join is not shown. WPA-PSK alone with two pairwise ciphers, or a group cipher the pairwise list lacks (`wsec` 6 for CCMP pairwise, TKIP group), has the same cause and is **[U]**: not refused, not measured.

**TKIP is deprecated** (IEEE 802.11-2012 and later; Wi-Fi Alliance certification ended it). `cywfm` never chooses it: it follows the element `hostapd` writes, and only `wpa=1` or `wpa=3` in `hostapd.conf` produces a WPA element. Note that `hostapd` defaults `wpa_pairwise` to TKIP (`hostapd_config_defaults_bss()`, `ap_config.c`, without `CONFIG_NO_TKIP`, which `usr.sbin/wpa/Makefile.inc` of 15.1 does not set) and `rsn_pairwise` to `wpa_pairwise`: a WPA2-only file must still name `rsn_pairwise=CCMP`, or the module refuses the start.

**`wsec` at rest.** The Zero 2 W chip reads `wsec` `0x200` after a load, before any join **[R]** ([net80211-design.md](net80211-design.md), section 9). The bit has no name in `cywfm` or OpenBSD. Always write the whole value.

## 2. The RSN element in beacons

- `cywfm` and OpenBSD send no `wpaie` in access point mode. `cywfm` reads `hostapd`'s RSN element only to derive `wsec`, `wpa_auth`, `mfp` and `wme_bss_disable` **[R]**; OpenBSD derives the same values from its own configuration **[O]**. **The firmware builds the RSN element itself** from those values: WPA2 clients join with it **[R]**.
- **Risk.** The authenticator puts its own RSN element into message 3 of the 4-way handshake; the client compares it with the element in the beacon and fails the handshake if they differ. Two firmware inputs change the element: `mfp` (MFPC bit `0x80` of the RSN capabilities) and `wme_bss_disable` (replay counter bits 2-3). With `mfp` left at 1 after the load, the beacon would claim 802.11w capability that `hostapd` did not configure. **[U]** probe: on the client board, `wpa_supplicant -d` prints a mismatch between the element in message 3 and the one in the beacon; also compare the client's escan element (`hw.cywfm.ev_dump`) with `hostapd`'s element byte for byte. `cywfm` sets `wme_bss_disable` by the replay counter rule of section 1.

## 3. Keys (`wsec_key`, 164 bytes)

The layout is the one `cywfmWlKey()` builds (`driver/cywfm_wlkey.h`) **[O][R]**: 0 index, 4 length, 8-39 key bytes, 112 algorithm, 116 flags, 132 IV initialised, 140 receive IV high (32 bits), 144 receive IV low (16 bits), 156-161 station address.

| Key | Index | Address (156) | Flags (116) | Algorithm | Source |
| --- | --- | --- | --- | --- | --- |
| pairwise of one station | as `hostapd` gives it (0) | the station's address | 0 | 4 AES-CCM (2 TKIP) | `cywfm`, and OpenBSD for a non-group key (`bwfm_set_key_cb()`) **[O][R]** |
| group | as `hostapd` gives it (1-3) | zero | `0x2` primary | 4 (2) | both **[O][R]** |
| WEP | slot 0-3 | zero | `0x2` on every WEP key **[O][R]** | 1 WEP-40, 3 WEP-104 | `cywfm` then selects the transmit key with `SET_KEY_PRIMARY` (236) = index; WEP clients join **[R]** |
| delete | the same index and address | as set | - | 0, length 0 | `bwfm_delete_key_cb()` **[O]** |

- **`wsec` after a key.** `cywfm` sets `wsec` at the start (section 1) and leaves it after a key; the joins of the runs pass that way **[R]**. OpenBSD, after every key: read `wsec`, clear the values 1, 2 and 4, set the key's value, write it back **[O]**.
- **Index range.** The repo's builder takes 0-5; 4 and 5 are the IGTK slots, never WEP (`driver/cywfm_wlkey.c`) **[R]**.
- **TKIP.** OpenBSD copies `k_key` unchanged in both roles (`bwfm_set_key_cb()`), and its net80211 keeps the PTK's order: an access point transmits with bytes 16-23 and receives with 24-31, a station the other way round (`ieee80211_tkip_set_key()`) **[O]**. So the firmware wants the order of the PTK, authenticator-to-supplicant MIC key at 16, in both roles. On FreeBSD, `hostapd` passes the PTK and GTK in that order (no swap in `wpa_auth.c`), `wpa_supplicant` swaps both halves before handing them over (`wpas_swap_tkip_mic_keys()` and the GTK copy in `rsn_supp/wpa.c`), `driver_bsd.c` copies the 32 bytes into `ik_keydata`, and net80211 copies them into `wk_key` (`ieee80211_ioctl_setkey()`), where `wk_txmic` is byte 16 and `wk_rxmic` byte 24 (`ieee80211_crypto.h`) **[S]**. Hence: an access point's TKIP key goes to the firmware as given, a station's with the halves swapped. `cywfmWlKey()` takes `ap`: true for a key of a hostap vap (`cywfmKeyPut()`, and the group keys sent again after a start, `cywfmKeysGroupSendIf()`), false for a station, whose path is unchanged. The group keys copied for a start (`cywfmKeysGroupCopy()`) now include TKIP, 32 bytes of `wk_key` (`wk_keylen` is 16, the temporal key alone). A WPA-TKIP join with `cywfm` on both boards passed ([boards.md](boards.md#zero-2-w-as-access-point-0224-t81)) **[R]**.
- **Receive IV.** The repo leaves it 0; the joins and group rekeys of the runs pass with it **[R]**.
- **Timing.** `hostapd` installs the group key when the BSS starts, before any station. `cywfm` sends it after the start (`cywfmKeysGroupSendIf()`), and the firmware takes it with no station associated: clients join and pass traffic **[R]**. The pairwise key comes after message 4; `cywfm` empties the transmit queue first **[R]**.
- **WEP and `DOWN`.** That `DOWN` removes the WEP keys is **[U]**. `cywfm` sends all four slots after the `UP` of every start, and WEP clients join **[R]**.

## 4. The 4-way handshake: host or firmware

- **Host.** `hostapd` runs the handshake; EAPOL frames travel the data path both ways (OpenBSD hands them to its net80211 authenticator **[O]**); with `hostapd` the handshakes of the runs complete **[R]**. This is the variant for FreeBSD's `hostapd`.
- **Firmware.** Neither chip's `cap` answer has `idauth`, taken to name an authenticator in the firmware **[U]**; the Zero 2 W build tag names `idauth`, but its `cap` does not **[R]**. `cywfm` does not use it.
- **SAE and 802.11w** in access point mode are out of scope: `mfp` 0, no `bip`, no `sae_password` ([net80211-design.md](net80211-design.md), section 9).

## 5. Probes

1. WPA2-PSK, CCMP: settings by section 1 (`mfp` 0), group key at start, pairwise key after message 4; on the client `wpa_supplicant -d` shows no element mismatch; 20 pings. Then without and with `SET_SCB_AUTHORIZE` (121) (see [hostap-firmware.md](hostap-firmware.md), section 5).
2. `wsec` read back after `UP` and after each key: `fw_get=wsec`.
3. WEP-40 and WEP-104, open system, keys after `UP`: client on the other board joins and pings.
4. WEP shared key: `auth` 1 at step 12; the `auth_type` of event `AUTH_IND` (4) on the access point; client set with `authmode shared`.
5. Stop and start the access point three times without a reload; the WEP keys and the group key must be in place each time.
6. WPA-PSK with TKIP, then WPA/WPA2 mixed: the board procedure is [hostap-test-plan.md](hostap-test-plan.md), section 8.

## 6. Michael MIC failures and countermeasures

TKIP needs countermeasures: two Michael failures within 60 s stop the network for 60 s (IEEE 802.11-2020, 12.5.2.4). The firmware checks the Michael MIC itself and reports a failure with event `MIC_ERROR` (17). The module passes it to net80211, in both roles; no real failure has been produced on a board (end of this section).

**The event**:

- OpenBSD `bwfm(4)` does not handle the event (`bwfm_rx_event_cb()` logs it under `DPRINTF` in `default`).
- `cywfm`: `CYWFM_EVENT_FLAG_GROUP` and `cywfmEventMic()` in `cywfm_event.c` (host tested): the event's address is the source of the failed frame; the destination is the broadcast address for the group key, the interface's own address for the pairwise key. Flag `0x04` for the group key and what the address holds are **[U]**: a board check needs a frame with a bad MIC (below).

**net80211 and the daemons** **[S]** (FreeBSD 15.1 sources):

- `ieee80211_notify_michael_failure(struct ieee80211vap *, const struct ieee80211_frame *, ieee80211_keyix)` (`ieee80211_freebsd.c`) takes `i_addr1` as destination and `i_addr2` as source, counts `is_rx_tkipmic` and sends `RTM_IEEE80211_MICHAEL` with `struct ieee80211_michael_event` (source, destination, cipher TKIP, key index as one byte) through `rt_ieee80211msg()`, which allocates with `M_NOWAIT`. It takes no lock and needs none held; `ath(4)`, `run(4)`, `otus(4)` and `mwl(4)` call it from their receive paths.
- `driver_bsd.c` has one `RTM_IEEE80211_MICHAEL` case for both daemons, in `bsd_wireless_event_receive()`: it finds the interface by `ifan_index`, sets `unicast` when the destination is not multicast, and sends `EVENT_MICHAEL_MIC_FAILURE` with the source. The key index is only logged.
- `wpa_supplicant` (`events.c`, `wpa_supplicant_event_michael_mic_failure()`): sends a Michael failure report (EAPOL-Key request with the error bit, pairwise from `unicast`); a second failure within 60 s starts countermeasures: both reports, the BSSID on the ignore list, `IEEE80211_IOC_COUNTERMEASURES` on, deauthentication with reason 14, and 60 s later off again and a new scan.
- `hostapd` (`drv_callbacks.c` to `michael_mic_failure()`, `tkip_countermeasures.c`): a second failure within 60 s deauthenticates every station with reason 14, rekeys the group and holds countermeasures for 60 s. The access point half of `driver_bsd.c` has no `set_countermeasures`, and `hostapd_notif_assoc()` does not test `tkip_countermeasures`: whether a station that associates again within the 60 s, through the firmware's `ASSOC_IND`, is refused was not found in the sources read **[U]**.
- Neither daemon checks the cipher before it starts countermeasures.

**Which interface:** the event goes by its bsscfg as every other (`cywfmEvSlot()`), to the vap of that slot: slot 0's (station, or a lone access point), slot 1's for the second interface's access point. Its `ifp` is the one the daemon of that role has open. The own address is that vap's `iv_myaddr`.

**Only with TKIP** (`cywfm_mic.c`): the module reports a failure only while the vap holds a TKIP group key (`iv_nw_keys`); a TKIP pairwise key always comes with a TKIP group key (WPA-PSK, WPA/WPA2 mixed). On a CCMP, WEP or open network an event, if one ever came, is logged (`no TKIP key, not reported`) and nothing reaches net80211. The key index is that group key's for a group failure and 0 for a pairwise one. Between the pairwise and the group key of a handshake a failure would not be reported; no TKIP data flow then.

**Log.** `cywfm: wlanN: MIC error (Michael), <group|pairwise> key, from <address>, flags 0x..: reported to net80211` (or `no TKIP key, not reported`); the station's event mask line counts event 17 among its events. The count of reported failures is net80211's `is_rx_tkipmic` (`ieee80211_stats`); the module adds no counter.

**Not checked on a board.** A Michael failure needs a frame whose MIC is wrong: the firmware of both boards computes it, and the base system has no tool to send a bad one, so the path cannot be caused on purpose without an attacker or a test-only key switch (not written). The board check that can be made is the regression check of [hostap-test-plan.md](hostap-test-plan.md), section 8, K7.
