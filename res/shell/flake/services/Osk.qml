// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02) services/Ydotool.qml,
// modified for HuskyPanel in December 2026: renamed, and types through the
// runtime's VirtualKeyboard (zwp_virtual_keyboard_v1) instead of ydotool.
// See NOTICE.md in the shell directory.

pragma Singleton

import Flake.Runtime

/**
 * Key state of the on-screen keyboard. Key codes are Linux evdev codes
 * (linux/input-event-codes.h).
 */
Singleton {
    id: root
    readonly property bool available: VirtualKeyboard.available
    property int shiftMode: 0 // 0: off, 1: on, 2: lock
    property list<int> shiftKeys: [42, 54] // Keycodes for Shift keys (left and right)
    property list<int> altKeys: [56, 100] // Keycodes for Alt keys (left and right)
    property list<int> ctrlKeys: [29, 97] // Keycodes for Ctrl keys (left and right)

    function releaseAllKeys() {
        VirtualKeyboard.releaseAll();
        root.shiftMode = 0; // Reset shift mode
    }

    function releaseShiftKeys() {
        root.shiftKeys.forEach(keycode => VirtualKeyboard.release(keycode));
        root.shiftMode = 0; // Reset shift mode
    }

    function press(keycode) {
        VirtualKeyboard.press(keycode);
    }

    function release(keycode) {
        VirtualKeyboard.release(keycode);
    }
}
