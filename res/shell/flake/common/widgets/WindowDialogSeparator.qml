// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime.
// See NOTICE.md in the shell directory.

import QtQuick
import QtQuick.Layouts
import Flake.Runtime
import flake.common
import flake.common.functions
import flake.common.widgets
Rectangle {
    implicitHeight: 1
    color: Appearance.colors.colOutline
    Layout.fillWidth: true
    Layout.leftMargin: -Appearance.rounding.large
    Layout.rightMargin: -Appearance.rounding.large
    Layout.topMargin: -8
    Layout.bottomMargin: -8
}
