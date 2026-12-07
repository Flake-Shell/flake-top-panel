// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime; reads
// the runtime's TaskManager (wlr-foreign-toplevel) and the bar.apps settings,
// keeps the app id's case for icon lookups, drops the separator entry, and
// rebuilds only when the set of app ids changes.
// See NOTICE.md in the shell directory.

pragma Singleton

import flake.common
import QtQuick
import Flake.Runtime

/**
 * Open windows grouped by app, pinned apps first: a list of
 * { appId, pinned, toplevels } for the bar's app indicator.
 */
Singleton {
    id: root

    readonly property list<string> pinnedApps: Config.options?.bar.apps.pinnedApps ?? []
    readonly property list<string> ignoredAppRegexes: Config.options?.bar.apps.ignoredAppRegexes ?? []

    function isPinned(appId) {
        const key = appId.toLowerCase();
        return root.pinnedApps.some(id => id.toLowerCase() === key);
    }

    function togglePin(appId) {
        const key = appId.toLowerCase();
        if (root.isPinned(appId))
            Config.options.bar.apps.pinnedApps = root.pinnedApps.filter(id => id.toLowerCase() !== key);
        else
            Config.options.bar.apps.pinnedApps = root.pinnedApps.concat([appId]);
    }

    // Titles change all the time; the grouping only when this does.
    readonly property string groupingKey: [
        TaskManager.toplevels.values.map(t => t.appId).join("\n"),
        root.pinnedApps.join("\n"),
        root.ignoredAppRegexes.join("\n"),
    ].join("\u0001")
    onGroupingKeyChanged: root.apps = root.group()
    Component.onCompleted: root.apps = root.group()

    property var apps: []

    function group() {
        const map = new Map();
        for (const appId of root.pinnedApps) {
            const key = appId.toLowerCase();
            if (!map.has(key))
                map.set(key, { appId: appId, pinned: true, toplevels: [] });
        }

        const ignored = root.ignoredAppRegexes.map(pattern => new RegExp(pattern, "i"));
        for (const toplevel of TaskManager.toplevels.values) {
            const appId = toplevel.appId;
            if (ignored.some(re => re.test(appId)))
                continue;
            const key = appId.toLowerCase();
            if (!map.has(key))
                map.set(key, { appId: appId, pinned: false, toplevels: [] });
            map.get(key).toplevels.push(toplevel);
        }
        return Array.from(map.values());
    }
}
