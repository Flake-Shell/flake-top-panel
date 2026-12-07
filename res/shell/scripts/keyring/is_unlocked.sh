#!/usr/bin/env bash
# SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
# SPDX-License-Identifier: GPL-3.0-only
#
# From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), unmodified
# apart from this header.
# See NOTICE.md in the shell directory.

locked_state=$(busctl --user get-property org.freedesktop.secrets \
    /org/freedesktop/secrets/collection/login \
    org.freedesktop.Secret.Collection Locked)
if [[ "${locked_state}" == "b false" ]]; then
    echo 'Keyring is unlocked' >&2
    exit 0
else
    echo 'Keyring is locked' >&2
    exit 1
fi
