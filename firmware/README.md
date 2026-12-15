# Firmware files

The Wi-Fi chip and the Bluetooth radio each run their own program, loaded by the drivers after power-up. These are those files, unchanged, as the board vendor's distribution ships them. They are not under this repository's BSD-2-Clause licence.

| Folder | Used by | Source repository | List with commit and SHA-256 |
| --- | --- | --- | --- |
| `brcm/`, `cypress/` | `cywfm` (Wi-Fi, [drivers/wifi](../drivers/wifi/README.md)) | `RPi-Distro/firmware-nonfree`, `debian/added-firmware/` | [drivers/wifi/tools/firmware.list](../drivers/wifi/tools/firmware.list) |
| `broadcom/` | `rpibtfw` and the `rpibt` rc script (Bluetooth, [drivers/bluetooth](../drivers/bluetooth/README.md)) | `RPi-Distro/bluez-firmware`, `debian/firmware/broadcom/` | [drivers/bluetooth/tools/firmware.list](../drivers/bluetooth/tools/firmware.list) |

## Wi-Fi files

| File | Chip, boards | Version | Copyright | Licence |
| --- | --- | --- | --- | --- |
| `cypress/cyfmac43455-sdio-standard.bin` | CYW43455: Pi 4, Pi 5, Pi 3 B+/A+ | 7.45.286 | Cypress Semiconductor Corporation | [LICENCE.cypress](LICENCE.cypress) |
| `cypress/cyfmac43455-sdio.clm_blob` | CYW43455, regulatory data | | Cypress Semiconductor Corporation | [LICENCE.cypress](LICENCE.cypress) |
| `brcm/brcmfmac43455-sdio.txt` | CYW43455, board settings (NVRAM) | | Cypress Semiconductor Corporation | [LICENCE.cypress](LICENCE.cypress) |
| `brcm/brcmfmac43456-sdio.bin` | CYW43456: Pi 400, some Compute Module 4 | 7.45.96.252 | Synaptics | [LICENCE.synaptics](LICENCE.synaptics) |
| `brcm/brcmfmac43456-sdio.clm_blob` | CYW43456, regulatory data | | Synaptics | [LICENCE.synaptics](LICENCE.synaptics) |
| `brcm/brcmfmac43456-sdio.txt` | CYW43456, board settings (NVRAM) | | Synaptics | [LICENCE.synaptics](LICENCE.synaptics) |
| `brcm/brcmfmac43436s-sdio.bin` | Pi Zero 2 W and Pi 3 Model B (chip `0xa9a6` rev 1) | 7.45.96.s1 | Synaptics | [LICENCE.synaptics](LICENCE.synaptics) |
| `brcm/brcmfmac43436s-sdio.txt` | Pi Zero 2 W, board settings (NVRAM) | | Synaptics | [LICENCE.synaptics](LICENCE.synaptics) |
| `cypress/cyfmac43430-sdio.clm_blob` | Pi 3 Model B (chip `0xa9a6` rev 1), regulatory data | | Cypress Semiconductor Corporation | [LICENCE.cypress](LICENCE.cypress) |
| `brcm/brcmfmac43430-sdio.txt` | Pi 3 Model B, board settings (NVRAM) | | Cypress Semiconductor Corporation | [LICENCE.cypress](LICENCE.cypress) |

Copyright holder and licence per file are taken from `debian/copyright` of the source repository (stanzas `debian/added-firmware/*/*43455*`, `*43456*`, `*43436*`, `*43430*`).

The module asks `firmware(9)` for `brcmfmac<chip>-sdio.<board>.<suffix>`. `drivers/wifi/tools/fetch-firmware.sh` copies the files under those names: into this folder (ignored by git), and with `-i` into `/boot/firmware`.

## Bluetooth patch files

| File | Radio, boards | Size (bytes) | Copyright | Licence |
| --- | --- | --- | --- | --- |
| `broadcom/BCM43430A1.hcd` | 43430 family, A1 silicon: Pi Zero 2 W | 30049 | Broadcom Corporation | [LICENCE.cypress](LICENCE.cypress) |
| `broadcom/BCM43430B0.hcd` | 43430 family, B0 silicon | 44376 | Broadcom Corporation | [LICENCE.cypress](LICENCE.cypress) |
| `broadcom/BCM4345C0.hcd` | CYW43455: Pi 4 Model B, Pi 5 Model B | 63806 | Broadcom Corporation | [LICENCE.cypress](LICENCE.cypress) |

The radio reports an LMP subversion in its answer to `Read_Local_Version`, and `rpibtfw` picks the file from it: `0x2209` takes `BCM43430A1.hcd`, `0x410C` takes `BCM43430B0.hcd`, `0x6119` takes `BCM4345C0.hcd`. Format and use of the files: [drivers/bluetooth/docs/chip.md](../drivers/bluetooth/docs/chip.md).

Copyright holder and licence are taken from `debian/copyright` of the source repository (stanza `debian/firmware/broadcom/*`: "Copyright (c) 2000-2003 Broadcom Corporation", licence "Cypress Wireless Connectivity Devices Driver End User License Agreement (Source and Binary Distribution)"). The file `LICENSE.cypress` that sits next to the patch files upstream holds a web page, not the text, so it was not used. The same `debian/copyright` quotes the distributor of the files: "The firmwares are released to us ... by Cypress, on the expectation that we will release them to our users, both directly in our own images and indirectly via places such as the bluez-firmware repo."

`make install` of the Bluetooth driver copies the three files and `LICENCE.cypress`, flat and under their own names, into `/usr/local/share/rpibt/firmware`.

## What the licences say

The two licence texts here are copied from `debian/copyright` word for word; Wi-Fi and Bluetooth use the same `LICENCE.cypress`. Both texts have the same terms. In short, and not as legal advice:

- You may reproduce and distribute the files in object code form only.
- Only for use with the integrated circuits of the licensor.
- You may not modify them, make derivative works, decompile, disassemble or reverse engineer them.
- No warranty. The licence ends if its terms are broken.
- Export control laws apply.

Read the full text before you pass these files on. If you do not accept the terms, delete this folder: the drivers' sources do not need it, and `fetch-firmware.sh` then downloads the files instead.

## Checks

Each driver's `tools/firmware.list` names the upstream commit and holds the SHA-256 of every file. `common/fetch-firmware.sh` (run by each driver's `tools/fetch-firmware.sh` and `make firmware`) and `drivers/wifi/tools/prepare-card.ps1` check the sum before they use a file, whether it comes from here or from the network. `make test` in each driver checks the files in this folder against its list.
