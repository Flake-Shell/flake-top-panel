// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime; pins
// items by pinKey.
// See NOTICE.md in the shell directory.

pragma Singleton

import flake.common
import QtQuick
import Flake.Runtime
import Flake.Backend

Singleton {
    id: root

    property bool smartTray: Config.options.tray.filterPassive
    // Items are pinned by pinKey, not id: every Chromium and Electron app reports the id
    // chrome_status_icon_1, so pinning by id pinned them all.
    function inUserList(item) {
        const pins = Config.options.tray.pinnedItems;
        // Before pinKey the list held the shared id; it still counts until it is split.
        return pins.includes(item.pinKey) || (item.pinKey !== item.id && pins.includes(item.id));
    }
    property list<var> itemsInUserList: TrayHandler.items.filter(i => (root.inUserList(i) && (!smartTray || i.status !== "Passive")))
    property list<var> itemsNotInUserList: TrayHandler.items.filter(i => (!root.inUserList(i) && (!smartTray || i.status !== "Passive")))

    property bool invertPins: Config.options.tray.invertPinnedItems
    property list<var> pinnedItems: invertPins ? itemsNotInUserList : itemsInUserList
    property list<var> unpinnedItems: invertPins ? itemsInUserList : itemsNotInUserList

    function getTooltipForItem(item) {
        var result = item.tooltipTitle.length > 0 ? item.tooltipTitle
                : (item.title.length > 0 ? item.title : item.id);
        if (item.tooltipDescription.length > 0) result += " • " + item.tooltipDescription;
        if (Config.options.tray.showItemId) result += "\n[" + item.id + "]";
        return result;
    }

    // Pinning, by pinKey.
    function isPinned(pinKey) {
        return root.pinnedItems.some(item => item.pinKey === pinKey);
    }

    function togglePin(pinKey) {
        const item = TrayHandler.items.find(i => i.pinKey === pinKey);
        let pins = [...Config.options.tray.pinnedItems];
        if (item && item.pinKey !== item.id && pins.includes(item.id)) {
            // Split the old shared entry into one per app, so the others keep their state.
            pins = pins.filter(p => p !== item.id);
            TrayHandler.items.filter(i => i.id === item.id && i.pinKey !== i.id).forEach(i => {
                if (!pins.includes(i.pinKey)) pins.push(i.pinKey);
            });
        }
        Config.options.tray.pinnedItems = pins.includes(pinKey)
            ? pins.filter(p => p !== pinKey)
            : [...pins, pinKey];
    }

}
