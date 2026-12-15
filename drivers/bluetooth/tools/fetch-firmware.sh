#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
#
# Kept so that existing command lines work: the script is common/fetch-firmware.sh,
# shared with the other driver.  Options: see there.  It needs the whole
# repository (../../../common and the top-level firmware/), not only drivers/bluetooth.
exec sh "$(dirname "$0")/../../../common/fetch-firmware.sh" bluetooth "$@"
