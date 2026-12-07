// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime; can be
// held open by its user instead of by hover.
// See NOTICE.md in the shell directory.

import flake.common
import flake.common.widgets
import flake.common.functions
import QtQuick
import QtQuick.Effects
import Flake.Runtime

// Not an Item, so that it takes no room in the layout it is declared in.
Scope {
    id: root

    property Item hoverTarget
    default property Item contentItem
    property real popupBackgroundMargin: 0
    property alias active: popupLoader.active
    // Shown while this is true: by default while the target is hovered.
    property bool open: !!(root.hoverTarget && root.hoverTarget.containsMouse)
    readonly property alias item: popupLoader.item

    readonly property LayerReveal reveal: LayerReveal {
        open: root.open
        window: popupLoader.item
    }

  // Not the default property: that one holds the popup's content.
  readonly property Loader loader: Loader {
    id: popupLoader
    active: false
    Connections {
        target: root.reveal
        function onShownChanged() {
            if (root.reveal.shown)
                popupLoader.active = true;
        }
    }

    sourceComponent: PanelWindow {
        id: popupWindow
        visible: root.reveal.shown
        color: "transparent"
        screen: root.hoverTarget?.Window.window?.screen ?? null

        readonly property bool vertical: Config.options.bar.vertical
        readonly property bool atEnd: Config.options.bar.bottom

        anchors.left: !vertical || (vertical && !atEnd)
        anchors.right: vertical && atEnd
        anchors.top: vertical || (!vertical && !atEnd)
        anchors.bottom: !vertical && atEnd

        readonly property real neededWidth: popupBackground.implicitWidth + Appearance.sizes.elevationMargin * 2 + root.popupBackgroundMargin
        readonly property real neededHeight: popupBackground.implicitHeight + Appearance.sizes.elevationMargin * 2 + root.popupBackgroundMargin
        property real stableWidth: 0
        property real stableHeight: 0
        function updateStableSize() {
            const w = Math.ceil(neededWidth / 32) * 32;
            const h = Math.ceil(neededHeight / 32) * 32;
            if (!root.reveal.shown || w > stableWidth) stableWidth = w;
            if (!root.reveal.shown || h > stableHeight) stableHeight = h;
        }
        onNeededWidthChanged: updateStableSize()
        onNeededHeightChanged: updateStableSize()
        Connections {
            target: root.reveal
            function onShownChanged() {
                popupWindow.updateStableSize();
            }
        }
        Component.onCompleted: updateStableSize()

        implicitWidth: stableWidth
        implicitHeight: stableHeight

        mask: Region {
            item: popupBackground
        }

        exclusionMode: ExclusionMode.Ignore
        exclusiveZone: 0
        margins {
            // Centered on the hovered item.
            left: {
                if (!popupWindow.vertical) return root.hoverTarget.mapToItem(null,
                    (root.hoverTarget.width - popupWindow.stableWidth) / 2, 0
                ).x;
                return Appearance.sizes.verticalBarWidth
            }
            top: {
                if (!popupWindow.vertical) return Appearance.sizes.barHeight;
                return root.hoverTarget.mapToItem(null,
                    0, (root.hoverTarget.height - popupWindow.stableHeight) / 2
                ).y;
            }
            right: Appearance.sizes.verticalBarWidth
            bottom: Appearance.sizes.barHeight
        }
        layerNamespace: "flakeshell:popup"
        layer: WlrLayer.Overlay

        Item {
          id: popupContent
          anchors.fill: parent
          opacity: root.reveal.fade
          scale: root.reveal.popScale
          transformOrigin: popupWindow.vertical
              ? (popupWindow.atEnd ? Item.Right : Item.Left)
              : (popupWindow.atEnd ? Item.Bottom : Item.Top)

        StyledRectangularShadow {
            target: popupBackground
        }

        Rectangle {
            id: popupBackground
            readonly property real margin: 10
            readonly property real edgeGap: Appearance.sizes.elevationMargin + root.popupBackgroundMargin
            anchors {
                horizontalCenter: popupWindow.vertical ? undefined : parent.horizontalCenter
                verticalCenter: popupWindow.vertical ? parent.verticalCenter : undefined
                top: (!popupWindow.vertical && !popupWindow.atEnd) ? parent.top : undefined
                bottom: (!popupWindow.vertical && popupWindow.atEnd) ? parent.bottom : undefined
                left: (popupWindow.vertical && !popupWindow.atEnd) ? parent.left : undefined
                right: (popupWindow.vertical && popupWindow.atEnd) ? parent.right : undefined
                topMargin: edgeGap
                bottomMargin: edgeGap
                leftMargin: edgeGap
                rightMargin: edgeGap
            }
            width: implicitWidth
            height: implicitHeight
            implicitWidth: root.contentItem.implicitWidth + margin * 2
            implicitHeight: root.contentItem.implicitHeight + margin * 2
            color: Appearance.m3colors.m3surfaceContainer
            radius: Appearance.rounding.small
            children: [root.contentItem]

            border.width: 1
            border.color: Appearance.colors.colLayer0Border
        }
        }
    }
  }
}
