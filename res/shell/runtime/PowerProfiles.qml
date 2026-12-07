// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Part of HuskyPanel's Flake.Runtime: an independent implementation of the
// QML API the shell expects. It contains no Quickshell code.

pragma Singleton
import QtQuick
import Flake.Runtime
import Flake.Backend

// power-profiles-daemon through the backend; `profile` is writable.
QtObject {
    id: root

    readonly property bool hasPerformanceProfile: true

    function fromBackend(name) {
        switch (name) {
        case "ECO": return PowerProfile.PowerSaver;
        case "Performance": return PowerProfile.Performance;
        default: return PowerProfile.Balanced;
        }
    }
    function toBackend(profile) {
        switch (profile) {
        case PowerProfile.PowerSaver: return "ECO";
        case PowerProfile.Performance: return "Performance";
        default: return "Balanced";
        }
    }

    property int profile: fromBackend(BatteryHandler.performance_profile)
    onProfileChanged: {
        if (profile !== fromBackend(BatteryHandler.performance_profile))
            BatteryHandler.setPerformanceProfile(toBackend(profile));
    }

    readonly property string backendProfile: BatteryHandler.performance_profile
    onBackendProfileChanged: root.profile = root.fromBackend(backendProfile)
}
