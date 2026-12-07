// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), unmodified
// apart from this header.
// See NOTICE.md in the shell directory.

import QtQuick

MouseArea {
    anchors.fill: parent
    acceptedButtons: Qt.NoButton // Only for hover
    hoverEnabled: true
    cursorShape: parent.hoveredLink !== "" ? Qt.PointingHandCursor : Qt.ArrowCursor
}
