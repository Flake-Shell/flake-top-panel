// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import Flake.Runtime

/**
 * Moves `target` by less than a device pixel so that it starts on one.
 *
 * Layered items (masks, effects) are drawn from a texture; under fractional
 * scaling they easily land between device pixels and come out blurred. Give
 * the target `transform: snap.translate`. The offset is checked after every
 * frame, so it follows layout changes anywhere above the target.
 */
Item {
    id: root
    required property Item target
    readonly property Translate translate: Translate {}
    visible: false

    function align() {
        const window = root.Window.window;
        if (!root.target || !window)
            return;
        const dpr = root.PixelRatio.value;
        const scene = root.target.mapToItem(null, 0, 0);
        // Where the target would be without the shift.
        const x = (scene.x - root.translate.x) * dpr;
        const y = (scene.y - root.translate.y) * dpr;
        const dx = (Math.round(x) - x) / dpr;
        const dy = (Math.round(y) - y) / dpr;
        if (Math.abs(dx - root.translate.x) > 0.001)
            root.translate.x = dx;
        if (Math.abs(dy - root.translate.y) > 0.001)
            root.translate.y = dy;
    }

    Connections {
        target: root.Window.window
        function onFrameSwapped() {
            root.align();
        }
    }
}
