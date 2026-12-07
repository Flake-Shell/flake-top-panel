// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), modified for
// HuskyPanel in December 2026: ported from Quickshell to Flake.Runtime.
// See NOTICE.md in the shell directory.

pragma Singleton
import Flake.Runtime
import Flake.Backend
import flake.services
import flake.common
Singleton {
    id: root

    function closeAllWindows() {
        HyprlandData.windowList.map(w => w.pid).forEach(pid => {
            Shell.execDetached(["kill", pid]);
        });
    }

    function changePassword() {
        Shell.execDetached(["bash", "-c", `${Config.options.apps.changePassword}`]);
    }

    function lock() {
        SessionProvider.lock();
    }

    function suspend() {
        PowerProvider.suspend();
    }

    function logout() {
        // The backend asks the running desktop session to log out.
        SessionProvider.logout();
    }

    function launchTaskManager() {
        Shell.execDetached(["bash", "-c", `${Config.options.apps.taskManager}`]);
    }

    function hibernate() {
        PowerProvider.hibernate();
    }

    function poweroff() {
        PowerProvider.powerOff();
    }

    function reboot() {
        PowerProvider.reboot();
    }

    function rebootToFirmware() {
        Shell.execDetached(["bash", "-c", `systemctl reboot --firmware-setup || loginctl reboot --firmware-setup`]);
    }
}
