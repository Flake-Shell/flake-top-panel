// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02)
// modules/ii/bar/Workspaces.qml, with the click handling of
// modules/ii/dock/DockAppButton.qml, modified for HuskyPanel in December 2026:
// ported from Quickshell to Flake.Runtime; one slot per open or pinned app
// instead of per workspace, the occupied band joining running apps and the
// trailing pill marking the active one, paged like workspace groups; clicking
// the active app's only window minimizes it, scrolling goes through the open
// apps; no numbers, special workspace or overview.
// See NOTICE.md in the shell directory.

pragma ComponentBehavior: Bound
import flake
import flake.services
import flake.common
import flake.common.models
import flake.common.widgets
import flake.common.functions
import QtQuick
import QtQuick.Layouts
import Flake.Runtime

/**
 * The open apps, in the style of the workspace indicator: pinned apps first,
 * a band behind running apps and the pill under the active one.
 *
 * Click to focus an app, again to go through its windows, or to minimize
 * its only window; middle-click to open another; right-click to pin.
 */
ButtonMouseArea {
    id: root

    property bool vertical: Config.options.bar.vertical
    readonly property var allApps: TaskbarApps.apps
    readonly property int globalActiveIndex: allApps.findIndex(app => app.toplevels.some(t => t.activated))

    // Pages of `shown` apps, like the workspace groups: the page follows the
    // active app and stays put on the desktop.
    readonly property int shown: Math.max(1, Config.options.bar.apps.shown)
    readonly property int pageCount: Math.max(1, Math.ceil(allApps.length / shown))
    property int page: 0
    readonly property int shownPage: Math.min(page, pageCount - 1)
    onGlobalActiveIndexChanged: {
        if (globalActiveIndex >= 0)
            page = Math.floor(globalActiveIndex / shown);
    }
    readonly property var apps: allApps.slice(shownPage * shown, (shownPage + 1) * shown)
    // As wide as a full page once there is more than one.
    readonly property int count: Math.max(1, pageCount > 1 ? shown : apps.length)
    // The active app's slot on this page, or -1.
    readonly property int activeIndex: {
        const slot = globalActiveIndex - shownPage * shown;
        return globalActiveIndex >= 0 && slot >= 0 && slot < shown ? slot : -1;
    }

    property real buttonWidth: 26
    property real activeMargin: 2
    property real activeSize: buttonWidth - activeMargin * 2
    property real iconSize: buttonWidth * 0.69

    Layout.alignment: vertical ? Qt.AlignHCenter : Qt.AlignVCenter
    Layout.fillWidth: vertical
    Layout.fillHeight: !vertical
    readonly property real barThickness: vertical ? Appearance.sizes.verticalBarWidth : Appearance.sizes.barHeight
    implicitWidth: vertical ? barThickness : occupiedIndicators.implicitWidth
    implicitHeight: vertical ? occupiedIndicators.implicitHeight : barThickness

    // Interactions
    acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
    hoverEnabled: true
    property int hoverIndex: {
        const position = root.vertical ? mouseY : mouseX;
        return Math.floor(position / root.buttonWidth);
    }

    function focusApp(app) {
        const toplevels = app.toplevels;
        if (toplevels.length === 0) {
            DesktopEntries.heuristicLookup(app.appId)?.execute();
            return;
        }
        const active = toplevels.findIndex(t => t.activated);
        if (active === -1)
            (toplevels.find(t => !t.minimized) ?? toplevels[0]).activate();
        else if (toplevels.length === 1)
            toplevels[0].setMinimized(true);
        else
            toplevels[(active + 1) % toplevels.length].activate();
    }

    // The previous (-1) or next (1) open app, stopping at the ends.
    function focusRelative(delta) {
        const from = root.globalActiveIndex >= 0 ? root.globalActiveIndex : (delta > 0 ? root.shownPage * root.shown - 1 : (root.shownPage + 1) * root.shown);
        for (let i = from + delta; i >= 0 && i < root.allApps.length; i += delta) {
            const app = root.allApps[i];
            if (app.toplevels.length > 0) {
                (app.toplevels.find(t => !t.minimized) ?? app.toplevels[0]).activate();
                return;
            }
        }
    }
    onWheel: event => {
        if (event.angleDelta.y < 0)
            root.focusRelative(1);
        else if (event.angleDelta.y > 0)
            root.focusRelative(-1);
    }

    onPressed: mouse => {
        const app = root.apps[root.hoverIndex];
        if (!app)
            return;
        if (mouse.button === Qt.LeftButton)
            root.focusApp(app);
        else if (mouse.button === Qt.MiddleButton)
            DesktopEntries.heuristicLookup(app.appId)?.execute();
        else if (mouse.button === Qt.RightButton)
            TaskbarApps.togglePin(app.appId);
    }

    /////////////////// Occupied indicators ///////////////////
    StyledRectangle {
        id: occupiedIndicatorsBg
        anchors.fill: parent
        contentLayer: StyledRectangle.ContentLayer.Group
        color: ColorUtils.transparentize(Appearance.m3colors.m3secondaryContainer, 0.4)
        visible: false
    }

    AppLayout {
        id: occupiedIndicators
        anchors.centerIn: parent

        layer.enabled: true
        visible: false

        Repeater {
            model: root.count
            delegate: Item {
                id: appBg
                required property int index
                function running(i) {
                    return (root.apps[i]?.toplevels.length ?? 0) > 0;
                }
                property bool currentOccupied: running(index)
                property bool previousOccupied: index > 0 && running(index - 1)
                property bool nextOccupied: index < root.count - 1 && running(index + 1)
                implicitWidth: root.buttonWidth
                implicitHeight: root.buttonWidth

                // Over-stretch to occupied sides; the mask hides the overlaps.
                Pill {
                    property real undirectionalWidth: root.buttonWidth * appBg.currentOccupied
                    property real undirectionalLength: root.buttonWidth * (1 + 0.5 * appBg.previousOccupied + 0.5 * appBg.nextOccupied) * appBg.currentOccupied
                    property real undirectionalOffset: (!appBg.currentOccupied ? 0.5 : -0.5 * appBg.previousOccupied) * root.buttonWidth
                    anchors.verticalCenter: root.vertical ? undefined : parent.verticalCenter
                    anchors.horizontalCenter: root.vertical ? parent.horizontalCenter : undefined
                    x: root.vertical ? 0 : undirectionalOffset
                    y: root.vertical ? undirectionalOffset : 0
                    implicitWidth: root.vertical ? undirectionalWidth : undirectionalLength
                    implicitHeight: root.vertical ? undirectionalLength : undirectionalWidth

                    Behavior on undirectionalWidth {
                        animation: Appearance.animation.elementMoveSmall.numberAnimation.createObject(this)
                    }
                    Behavior on undirectionalLength {
                        animation: Appearance.animation.elementMoveSmall.numberAnimation.createObject(this)
                    }
                    Behavior on undirectionalOffset {
                        animation: Appearance.animation.elementMoveSmall.numberAnimation.createObject(this)
                    }
                }
            }
        }
    }

    MaskMultiEffect {
        z: 1
        anchors.centerIn: parent
        implicitWidth: occupiedIndicators.implicitWidth
        implicitHeight: occupiedIndicators.implicitHeight
        source: occupiedIndicatorsBg
        maskSource: occupiedIndicators
    }

    /////////////////// Active indicator ///////////////////
    TrailingIndicator {
        z: 2
        index: Math.max(0, root.activeIndex)
        opacity: root.activeIndex >= 0 ? 1 : 0
        Behavior on opacity {
            animation: Appearance.animation.elementMoveFast.numberAnimation.createObject(this)
        }
    }

    /////////////////// Hover ///////////////////
    TrailingIndicator {
        id: interactionIndicator
        z: 3
        index: root.containsMouse ? Math.min(root.hoverIndex, root.count - 1) : Math.max(0, root.activeIndex)
        color: "transparent"
        StateOverlay {
            anchors.fill: interactionIndicator.indicatorRectangle
            radius: root.activeSize / 2
            hover: root.containsMouse && root.hoverIndex < root.apps.length
            press: root.containsPress
            drag: true // There are too many layers so we need to force this to be a lil more opaque
            contentColor: Appearance.colors.colPrimary
        }
    }

    /////////////////// App icons ///////////////////
    AppLayout {
        z: 6
        anchors.centerIn: parent

        Repeater {
            // As many slots as the band, empty past the last app, so the
            // icons line up with it on a partial page.
            model: root.count
            delegate: AppItem {
                id: appItem
                readonly property var app: root.apps[index] ?? null
                readonly property bool running: (app?.toplevels.length ?? 0) > 0

                AppIcon {
                    id: appIcon
                    anchors.centerIn: parent
                    visible: false // The colorizer shows it
                    source: appItem.app ? Shell.iconPath(AppSearch.guessIcon(appItem.app.appId), "image-missing") : ""
                    implicitSize: NumberUtils.roundToEven(root.iconSize)
                }

                Circle {
                    id: iconMask
                    visible: false
                    layer.enabled: true
                    diameter: appIcon.implicitSize
                }

                Loader { // The multieffect only shows up from a loader
                    active: appItem.app !== null
                    anchors.fill: appIcon
                    sourceComponent: Colorizer {
                        implicitWidth: appIcon.implicitWidth
                        implicitHeight: appIcon.implicitHeight
                        colorizationColor: Appearance.m3colors.darkmode ? Appearance.colors.colOnSecondaryContainer : Appearance.colors.colOnPrimary
                        colorization: Config.options.bar.apps.monochromeIcons ? 0.8 : 0.5
                        brightness: 0
                        source: appIcon
                        // Pinned but not open.
                        opacity: appItem.running ? 1 : 0.5

                        maskEnabled: true
                        maskSource: iconMask
                        maskThresholdMin: 0.5
                        maskSpreadAtMin: 1
                    }
                }
            }
        }
    }

    component AppLayout: Box {
        rowSpacing: 0
        columnSpacing: 0
        vertical: root.vertical
    }

    component AppItem: Item {
        required property int index
        implicitWidth: root.vertical ? root.barThickness : root.buttonWidth
        implicitHeight: root.vertical ? root.buttonWidth : root.barThickness
    }

    component TrailingIndicator: Item {
        id: trailingIndicator
        anchors.fill: parent
        required property int index
        property alias indicatorRectangle: indicatorRect
        property alias color: indicatorRect.color

        property var indexPair: AnimatedTabIndexPair {
            id: idxPair
            index: trailingIndicator.index
        }

        StyledRectangle {
            id: indicatorRect

            anchors {
                verticalCenter: root.vertical ? undefined : parent.verticalCenter
                horizontalCenter: root.vertical ? parent.horizontalCenter : undefined
            }

            property real indicatorPosition: Math.min(idxPair.idx1, idxPair.idx2) * root.buttonWidth + root.activeMargin
            property real indicatorLength: Math.abs(idxPair.idx1 - idxPair.idx2) * root.buttonWidth + root.activeSize
            property real indicatorThickness: root.activeSize

            contentLayer: StyledRectangle.ContentLayer.Group
            radius: indicatorThickness / 2
            color: Appearance.colors.colPrimary

            x: root.vertical ? null : indicatorPosition
            y: root.vertical ? indicatorPosition : null
            implicitWidth: root.vertical ? indicatorThickness : indicatorLength
            implicitHeight: root.vertical ? indicatorLength : indicatorThickness
        }
    }
}
