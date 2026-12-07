// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// Loads the shell's panels; modelled on shell.qml and
// panelFamilies/IllogicalImpulseFamily.qml of illogical-impulse.
// See NOTICE.md in the shell directory.

import QtQuick
import Flake.Runtime

import flake.common
import flake.services
import flake.bar
import flake.notificationPopup
import flake.onScreenDisplay
import flake.onScreenKeyboard
import flake.overview
import flake.regionSelector
import flake.sessionScreen
import flake.sidebarLeft
import flake.sidebarRight

Scope {
    id: root

    component PanelLoader: Loader {
        property bool extraCondition: true
        active: Config.ready && extraCondition
    }

    Component.onCompleted: {
        Hyprsunset.load();
    }

    PanelLoader { sourceComponent: Bar {} }
    PanelLoader { sourceComponent: NotificationPopup {} }
    PanelLoader { sourceComponent: OnScreenDisplay {} }
    PanelLoader { sourceComponent: OnScreenKeyboard {} }
    PanelLoader { sourceComponent: Overview {} }
    PanelLoader { sourceComponent: RegionSelector {} }
    PanelLoader { sourceComponent: SessionScreen {} }
    PanelLoader { sourceComponent: SidebarLeft {} }
    PanelLoader { sourceComponent: SidebarRight {} }
}
