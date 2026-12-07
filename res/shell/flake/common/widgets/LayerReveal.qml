// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

QtObject {
    id: root

    property bool open: false
    property real progress: 0
    readonly property bool shown: root.open || root.progress > 0
    property QtObject window: null

    property int openDuration: 350
    property int closeDuration: 220
    property list<real> openCurve: [0.2, 0, 0, 1, 1, 1]
    property list<real> closeCurve: [0.3, 0, 0.8, 0.15, 1, 1]
    readonly property real popScale: 0.93 + 0.07 * root.progress
    readonly property real fade: Math.min(1, root.progress * 1.6)

    signal closed()

    property bool _waiting: false

    property NumberAnimation animation: NumberAnimation {
        target: root
        property: "progress"
        easing.type: Easing.BezierSpline
        onFinished: {
            if (!root.open)
                root.closed();
        }
    }

    property Timer _fallback: Timer {
        interval: 150
        onTriggered: root._start()
    }

    property Connections _frames: Connections {
        target: root._waiting ? root.window : null
        ignoreUnknownSignals: true
        function onFramePresented() {
            root._start();
        }
    }

    function _start() {
        root._fallback.stop();
        root._waiting = false;
        const to = root.open ? 1 : 0;
        root.animation.stop();
        if (root.progress === to)
            return;
        const base = root.open ? root.openDuration : root.closeDuration;
        root.animation.from = root.progress;
        root.animation.to = to;
        root.animation.duration = Math.max(1, Math.round(base * Math.abs(to - root.progress)));
        root.animation.easing.bezierCurve = root.open ? root.openCurve : root.closeCurve;
        root.animation.start();
    }

    function _run() {
        if (root.open && root.progress === 0 && !root.animation.running) {
            root._waiting = true;
            root._fallback.restart();
            return;
        }
        root._start();
    }

    onOpenChanged: root._run()
    Component.onCompleted: {
        if (root.open)
            root._run();
    }
}
