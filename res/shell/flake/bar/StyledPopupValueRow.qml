// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime.
// See NOTICE.md in the shell directory.

import QtQuick
import QtQuick.Layouts
import flake.common
import flake.common.widgets
RowLayout {
    id: root
    required property string icon
    required property string label
    required property string value
    spacing: 4

    MaterialSymbol {
        text: root.icon
        color: Appearance.colors.colOnSurfaceVariant
        iconSize: Appearance.font.pixelSize.large
    }
    StyledText {
        text: root.label
        color: Appearance.colors.colOnSurfaceVariant
    }
    StyledText {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignRight
        visible: root.value !== ""
        color: Appearance.colors.colOnSurfaceVariant
        text: root.value
    }
}
