// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime; the
// screen is frozen and cropped by the runtime's ScreenCapture (wlr-screencopy)
// instead of grim, and only rectangle screenshots remain (no window or content
// regions, search, OCR, annotation or recording).
// See NOTICE.md in the shell directory.

pragma ComponentBehavior: Bound
import flake.common
import flake.common.functions
import flake.common.widgets
import QtQuick
import Flake.Runtime

PanelWindow {
    id: root
    visible: false
    color: "transparent"
    layerNamespace: "flakeshell:regionSelector"
    layer: WlrLayer.Overlay
    keyboardFocus: WlrKeyboardFocus.Exclusive
    exclusionMode: ExclusionMode.Ignore
    anchors {
        left: true
        right: true
        top: true
        bottom: true
    }

    signal dismiss()

    // Styles
    property color overlayColor: ColorUtils.transparentize("#000000", 0.4)
    property color brightText: Appearance.m3colors.darkmode ? Appearance.colors.colOnLayer0 : Appearance.colors.colLayer0
    property color brightSecondary: Appearance.m3colors.darkmode ? Appearance.colors.colSecondary : Appearance.colors.colOnSecondary
    property color selectionBorderColor: ColorUtils.mix(brightText, brightSecondary, 0.5)

    // Interaction
    property real dragStartX: 0
    property real dragStartY: 0
    property real draggingX: 0
    property real draggingY: 0
    property bool dragging: false
    // A click wobbles by a pixel or so, more with fractional scaling.
    readonly property real clickSlop: 4
    property bool draggedAway: Math.abs(draggingX - dragStartX) >= clickSlop || Math.abs(draggingY - dragStartY) >= clickSlop

    property real regionWidth: Math.abs(draggingX - dragStartX)
    property real regionHeight: Math.abs(draggingY - dragStartY)
    property real regionX: Math.min(dragStartX, draggingX)
    property real regionY: Math.min(dragStartY, draggingY)

    // Freeze the screen first; show up once the picture is there.
    Component.onCompleted: ScreenCapture.capture(root.screen.name)
    Connections {
        target: ScreenCapture
        function onCaptured(screenName, url) {
            if (screenName !== root.screen.name)
                return;
            frozenScreen.source = url;
            root.visible = true;
        }
        function onFailed(screenName) {
            if (screenName !== root.screen.name)
                return;
            console.warn("[Region Selector] Could not capture", screenName);
            root.dismiss();
        }
    }

    // Execution after selection
    function snip() {
        // A click without dragging takes the whole screen.
        if (!root.draggedAway) {
            root.regionX = 0;
            root.regionY = 0;
            root.regionWidth = root.width;
            root.regionHeight = root.height;
        }
        // Clamp region to screen bounds
        const x = Math.max(0, Math.min(root.regionX, root.width));
        const y = Math.max(0, Math.min(root.regionY, root.height));
        const width = Math.min(root.regionWidth, root.width - x);
        const height = Math.min(root.regionHeight, root.height - y);
        if (width < 1 || height < 1) {
            console.warn("[Region Selector] Invalid region size, skipping snip.");
            root.dismiss();
            return;
        }
        ScreenCapture.save(root.screen.name, x, y, width, height, Config.options.screenSnip.savePath);
        root.dismiss();
    }

    Image {
        id: frozenScreen
        anchors.fill: parent
        fillMode: Image.Stretch
        smooth: true
        cache: false

        focus: root.visible
        Keys.onPressed: (event) => { // Esc to close
            if (event.key === Qt.Key_Escape) {
                root.dismiss();
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        cursorShape: Qt.CrossCursor
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        hoverEnabled: true

        onPressed: (mouse) => {
            if (mouse.button === Qt.RightButton) {
                root.dismiss();
                return;
            }
            root.dragStartX = mouse.x;
            root.dragStartY = mouse.y;
            root.draggingX = mouse.x;
            root.draggingY = mouse.y;
            root.dragging = true;
        }
        onReleased: (mouse) => {
            if (!root.dragging)
                return;
            root.dragging = false;
            root.snip();
        }
        onPositionChanged: (mouse) => {
            if (!root.dragging) return;
            root.draggingX = mouse.x;
            root.draggingY = mouse.y;
        }

        RectCornersSelectionDetails {
            z: 2
            anchors.fill: parent
            regionX: root.regionX
            regionY: root.regionY
            regionWidth: root.regionWidth
            regionHeight: root.regionHeight
            mouseX: mouseArea.mouseX
            mouseY: mouseArea.mouseY
            color: root.selectionBorderColor
            overlayColor: root.overlayColor
        }

        // The thing to the bottom-right with an icon
        CursorGuide {
            z: 9999
            x: root.dragging ? root.regionX + root.regionWidth : mouseArea.mouseX
            y: root.dragging ? root.regionY + root.regionHeight : mouseArea.mouseY
        }
    }
}
