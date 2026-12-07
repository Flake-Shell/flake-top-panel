// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime.
// See NOTICE.md in the shell directory.

pragma ComponentBehavior: Bound
import flake.common
import flake.common.widgets
import flake.services
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Flake.Runtime
Column {
    id: root

    property alias text: sliderName.text
    property alias from: sliderWidget.from
    property alias to: sliderWidget.to
    property alias value: sliderWidget.value
    property alias tooltipContent: sliderWidget.tooltipContent
    property alias stopIndicatorValues: sliderWidget.stopIndicatorValues

    signal moved()
    
    spacing: -2
    ContentSubsectionLabel {
        id: sliderName
        visible: text?.length > 0
        text: ""
        anchors {
            left: parent.left
            right: parent.right
        }
    }
    StyledSlider {
        id: sliderWidget
        anchors {
            left: parent.left
            right: parent.right
            leftMargin: 4
            rightMargin: 4
        }
        configuration: StyledSlider.Configuration.S
        onMoved: root.moved()
    }
}
