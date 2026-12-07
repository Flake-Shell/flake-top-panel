#!/usr/bin/env bash
# SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
# SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
# SPDX-License-Identifier: GPL-3.0-only
#
# From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
# HuskyPanel in December 2026: config directory and keyring entry renamed.
# See NOTICE.md in the shell directory.


SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

data=$(secret-tool lookup 'application' 'flakeshell')
if [[ -z "$data" ]]; then
    if "${SCRIPT_DIR}/is_unlocked.sh"; then
        echo 'not found'
        exit 1
    else 
        echo 'locked'
        exit 2
    fi
fi
echo "$data"
