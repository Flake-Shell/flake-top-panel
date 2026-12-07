// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Part of HuskyPanel's Flake.Runtime: an independent implementation of the
// QML API the shell expects. It contains no Quickshell code.

import QtQuick
import Flake.Runtime

// An image sized by a single implicitSize, for icons.
Item {
    id: root
    property real implicitSize: 0
    property alias source: image.source
    property alias status: image.status
    property alias asynchronous: image.asynchronous
    property alias mipmap: image.mipmap
    property alias smooth: image.smooth
    property alias cache: image.cache
    property alias fillMode: image.fillMode
    property alias sourceSize: image.sourceSize
    property alias paintedWidth: image.paintedWidth
    property alias paintedHeight: image.paintedHeight

    implicitWidth: implicitSize
    implicitHeight: implicitSize

    Image {
        id: image
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        smooth: true
        // Rendered at the size it is shown at; mipmaps would only blur it.
        mipmap: false
        sourceSize {
            width: Math.ceil(Math.max(root.width, root.implicitSize, 16) * PixelRatio.value)
            height: Math.ceil(Math.max(root.height, root.implicitSize, 16) * PixelRatio.value)
        }
    }
}
