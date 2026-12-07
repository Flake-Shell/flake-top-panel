// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime; outside
// Hyprland it shows the window from wlr-foreign-toplevel and the workspace from
// ext-workspace.
// See NOTICE.md in the shell directory.

import flake.services
import flake.common
import flake.common.widgets
import QtQuick
import QtQuick.Layouts
import Flake.Runtime


Item {
    id: root
    readonly property HyprlandMonitor monitor: Hyprland.monitorFor(root.Window.window?.screen)
    readonly property Toplevel activeWindow: ToplevelManager.activeToplevel

    property string activeWindowAddress: `0x${activeWindow?.HyprlandToplevel?.address}`
    property bool focusingThisMonitor: HyprlandData.activeWorkspace?.monitor == monitor?.name
    property var biggestWindow: HyprlandData.biggestWindowForWorkspace(HyprlandData.monitors[root.monitor?.id]?.activeWorkspace.id)

    // Outside Hyprland the active window comes from wlr-foreign-toplevel
    // (ToplevelManager's fallback) and the workspace from ext-workspace.
    readonly property bool hyprland: Hyprland.available
    // What GXDE reports when the desktop itself has the focus.
    readonly property string desktopAppId: "gxde-desktop-panel"
    readonly property bool windowShown: hyprland
        ? !!(focusingThisMonitor && activeWindow?.activated && biggestWindow)
        : !!(activeWindow?.activated && activeWindow.appId !== desktopAppId)
    readonly property int workspaceNumber: hyprland
        ? (monitor?.activeWorkspace?.id ?? 1)
        : Math.max(1, WorkspaceManager.active)

    implicitWidth: colLayout.implicitWidth

    ColumnLayout {
        id: colLayout

        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: -4

        StyledText {
            Layout.fillWidth: true
            font.pixelSize: Appearance.font.pixelSize.smaller
            color: Appearance.colors.colSubtext
            elide: Text.ElideRight
            text: root.windowShown ?
                root.activeWindow?.appId :
                (root.biggestWindow?.class) ?? Translation.tr("Desktop")

        }

        StyledText {
            Layout.fillWidth: true
            font.pixelSize: Appearance.font.pixelSize.small
            color: Appearance.colors.colOnLayer0
            elide: Text.ElideRight
            text: root.windowShown ?
                root.activeWindow?.title :
                (root.biggestWindow?.title) ?? `${Translation.tr("Workspace")} ${root.workspaceNumber}`
        }

    }

}
