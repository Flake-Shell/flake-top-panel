// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// Split out of modules/ii/sidebarLeft/aiChat/MessageCodeBlock.qml of
// illogical-impulse.
// See NOTICE.md in the shell directory.

import QtQuick
import org.kde.syntaxhighlighting

// Kept in its own file and loaded on demand, so that the chat still works
// when KSyntaxHighlighting's QML module is not installed.
SyntaxHighlighter {
    property string language: "plaintext"
    repository: Repository
    definition: Repository.definitionForName(language || "plaintext")
}
