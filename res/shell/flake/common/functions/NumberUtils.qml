// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime.
// See NOTICE.md in the shell directory.

pragma Singleton
import Flake.Runtime
Singleton {
    id: root

    /**
     * Rounds the given number to the nearest even integer.
     *
     * @param {number} num - The number to round.
     * @returns {number} The nearest even integer.
     */
    function roundToEven(num) {
        return Math.round(num / 2) * 2;
    }
}
