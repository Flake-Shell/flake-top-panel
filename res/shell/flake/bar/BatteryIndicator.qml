// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime; the
// progress bar, and the bolt and text in its mask, are snapped to device
// pixels; the bolt is a little larger, overlaps the text less and is drawn
// with curve rendering.
// See NOTICE.md in the shell directory.

import flake.common
import flake.common.widgets
import flake.services
import QtQuick
import Flake.Runtime

MouseArea {
    id: root
    property bool borderless: Config.options.bar.borderless
    readonly property var chargeState: Battery.chargeState
    readonly property bool isCharging: Battery.isCharging
    readonly property bool isPluggedIn: Battery.isPluggedIn
    readonly property real percentage: Battery.percentage
    readonly property bool isLow: percentage <= Config.options.battery.low / 100

    implicitWidth: batteryProgress.implicitWidth
    implicitHeight: Appearance.sizes.barHeight

    hoverEnabled: !Config.options.bar.tooltips.clickToShow

    // The window's ratio: Screen.devicePixelRatio is 2 at 125%.
    function snapped(length) {
        const dpr = root.PixelRatio.value;
        return Math.round(length * dpr) / dpr;
    }

    PixelSnap {
        id: snap
        target: batteryProgress
    }

    ClippedProgressBar {
        id: batteryProgress
        anchors.centerIn: parent
        transform: snap.translate
        value: percentage
        highlightColor: (isLow && !isCharging) ? Appearance.m3colors.m3error : Appearance.colors.colOnSecondaryContainer

        Item {
            id: textMask
            anchors.centerIn: parent
            width: batteryProgress.valueBarWidth
            height: batteryProgress.valueBarHeight

            // The mask is drawn into a texture: its glyphs must start on
            // device pixels or they come out blurred, so the row is laid out
            // by hand, bolt and text centered together. The bolt overlaps the
            // text by 1 (upstream's 2 on each side makes them touch).
            readonly property real boltAdvance: boltIcon.visible ? boltIcon.implicitWidth - 1 : 0
            readonly property real startX: root.snapped((width - boltAdvance - percentText.implicitWidth) / 2)

            MaterialSymbol {
                id: boltIcon
                x: textMask.startX
                y: root.snapped((textMask.height - implicitHeight) / 2)
                // Antialiased from the outline: FreeType's raster steps on
                // the bolt's diagonals at this size.
                renderType: Text.CurveRendering
                fill: 1
                text: "bolt"
                // A little larger than upstream's: at 12 the all-diagonal
                // bolt is mostly antialiased edge under fractional scaling.
                iconSize: root.snapped(Appearance.font.pixelSize.smaller + 1)
                visible: isCharging && percentage < 1 // TODO: animation
            }
            StyledText {
                id: percentText
                x: root.snapped(textMask.startX + textMask.boltAdvance)
                y: root.snapped((textMask.height - implicitHeight) / 2)
                font: batteryProgress.font
                text: batteryProgress.text
            }
        }
    }

    BatteryPopup {
        id: batteryPopup
        hoverTarget: root
    }
}
