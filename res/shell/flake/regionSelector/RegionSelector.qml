// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime and
// trimmed to screenshots (no search, OCR or recording).
// See NOTICE.md in the shell directory.

pragma ComponentBehavior: Bound
import flake
import QtQuick
import Flake.Runtime

Scope {
    id: root

    function dismiss() {
        GlobalStates.regionSelectorOpen = false
    }

    Connections {
        target: GlobalStates
        function onRegionSelectorOpenChanged() {
            // Drop the frozen pictures with the windows that showed them.
            if (!GlobalStates.regionSelectorOpen)
                ScreenCapture.clear();
        }
    }

    Instantiator {
        model: GlobalStates.regionSelectorOpen ? Shell.screens : []
        delegate: RegionSelection {
            required property var modelData
            screen: modelData
            onDismiss: root.dismiss()
        }
    }

    function screenshot() {
        GlobalStates.regionSelectorOpen = true
    }

    IpcHandler {
        target: "region"

        function screenshot() {
            root.screenshot()
        }
        function close() {
            root.dismiss()
        }
    }

    GlobalShortcut {
        name: "regionScreenshot"
        description: "Takes a screenshot of the selected region"
        onPressed: root.screenshot()
    }
}
