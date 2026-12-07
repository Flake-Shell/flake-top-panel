// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Part of HuskyPanel's Flake.Runtime: an independent implementation of the
// QML API the shell expects. It contains no Quickshell code.

import QtQuick

// Audio nodes are always tracked; kept for source compatibility.
QtObject {
    property list<QtObject> objects
}
