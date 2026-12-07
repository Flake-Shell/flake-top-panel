// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime.
// See NOTICE.md in the shell directory.

pragma Singleton
pragma ComponentBehavior: Bound
import QtQuick
import Flake.Runtime

/**
 * Dismisses popups and sidebars when the user clicks elsewhere.
 * "Persistent" is for windows that should always be included but not closed on dismiss, like bar and onscreen keyboard.
 * "Dismissable" is for stuff like sidebars
 */ 
Singleton {
    id: root

    signal dismissed()

    property list<var> persistent: []
    property list<var> dismissable: []

    function dismiss() {
        root.dismissable = [];
        root.dismissed();
    }

    Component.onCompleted: {
        console.log("[GlobalFocusGrab] Initialized");
    }

    function addPersistent(window) {
        if (root.persistent.indexOf(window) === -1) {
            root.persistent = [...root.persistent, window];
        }
    }

    function removePersistent(window) {
        root.persistent = root.persistent.filter(w => w !== window);
    }

    function addDismissable(window) {
        if (root.dismissable.indexOf(window) === -1) {
            root.dismissable = [...root.dismissable, window];
        }
    }

    function removeDismissable(window) {
        root.dismissable = root.dismissable.filter(w => w !== window);
    }

    function hasActive(element) {
        return element?.activeFocus || Array.from(
            element?.children
        ).some(
            (child) => hasActive(child)
        );
    }

    // Compositor-agnostic replacement for a Hyprland focus grab: while a
    // dismissable window is open, a transparent window under it catches
    // clicks on the rest of the screen. It respects exclusive zones, so
    // persistent windows such as the bar stay usable.
    Instantiator {
        model: root.dismissable.length > 0 ? Shell.screens : []
        delegate: PanelWindow {
            required property var modelData
            screen: modelData
            color: "transparent"
            layer: WlrLayer.Top
            layerNamespace: "flakeshell:focusGrab"
            keyboardFocus: WlrKeyboardFocus.None
            exclusionMode: ExclusionMode.Normal
            exclusiveZone: 0
            anchors {
                top: true
                bottom: true
                left: true
                right: true
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onPressed: root.dismiss()
            }
        }
    }
}
