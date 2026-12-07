// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime.
// See NOTICE.md in the shell directory.

pragma Singleton
pragma ComponentBehavior: Bound
import flake
import flake.common
import QtQuick
import Flake.Runtime

/**
 * A nice wrapper for date and time strings.
 */
Singleton {
    property QtObject clock: QtObject {
        id: clock
        readonly property bool seconds: Config.options.time.secondPrecision || GlobalStates.screenLocked
        property date date: new Date()
        readonly property int hours: date.getHours()
        readonly property int minutes: date.getMinutes()
        readonly property int seconds_: date.getSeconds()
        property Timer ticker: Timer {
            running: true
            repeat: true
            // Wake up right after the next second or minute boundary.
            interval: {
                const now = clock.date;
                return clock.seconds ? 1000 - now.getMilliseconds() + 5
                    : (60 - now.getSeconds()) * 1000 - now.getMilliseconds() + 5;
            }
            onTriggered: clock.date = new Date()
        }
        onSecondsChanged: clock.date = new Date()
    }
    property string time: Qt.locale().toString(clock.date, Config.options?.time.format ?? "hh:mm")
    property string shortDate: Qt.locale().toString(clock.date, Config.options?.time.shortDateFormat ?? "dd/MM")
    property string date: Qt.locale().toString(clock.date, Config.options?.time.dateWithYearFormat ?? "dd/MM/yyyy")
    property string longDate: Qt.locale().toString(clock.date, Config.options?.time.dateFormat ?? "dddd, dd/MM")
    property string collapsedCalendarFormat: Qt.locale().toString(clock.date, "dddd, MMMM dd")
    property string uptime: "0h, 0m"

    Timer {
        interval: 10
        running: true
        repeat: true
        onTriggered: {
            fileUptime.reload();
            const textUptime = fileUptime.text();
            const uptimeSeconds = Number(textUptime.split(" ")[0] ?? 0);

            // Convert seconds to days, hours, and minutes
            const days = Math.floor(uptimeSeconds / 86400);
            const hours = Math.floor((uptimeSeconds % 86400) / 3600);
            const minutes = Math.floor((uptimeSeconds % 3600) / 60);

            // Build the formatted uptime string
            let formatted = "";
            if (days > 0)
                formatted += `${days}d`;
            if (hours > 0)
                formatted += `${formatted ? ", " : ""}${hours}h`;
            if (minutes > 0 || !formatted)
                formatted += `${formatted ? ", " : ""}${minutes}m`;
            uptime = formatted;
            interval = Config.options?.resources?.updateInterval ?? 3000;
        }
    }

    FileView {
        id: fileUptime

        path: "/proc/uptime"
    }
}
