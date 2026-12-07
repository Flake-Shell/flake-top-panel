# Flake Top Panel
An integrated top bar that brings the look of `Illogical Impulse` while removing dependencies on QuickShell and Hyprland so that you may use it for stacking FlakeWM compositors.

![Screenshot](./docs/screenshots/screenshot.png)

## Built With
* Qt 6.8+
* Layer-Shell-Qt
* Abseil
* Google Test
* Libdbusmenu
* Material-Color-Utilities
* QWindowKit
* KDE Framework 6
* KServices
* PulseAudio (libpulse)

## Getting Started
Ensure that you have Qt version 6.8+ avaliable in your system. This bar uses a new API provided by Qt 6.5+ to aware the change in light/dark scheme. Without the proper version of Qt, the bar could NOT be complied.

### Building
Please read the build instructions: 
* For Arch-based distros: **[Arch Build Instructions](./docs/build_instructions/Arch.en.md)**.
* For Debian-based distros: **[Debian Build Instructions](./docs/build_instructions/Debian.en.md)**.
  * **[Post Installation Manual for Running Husky Panel on GXDE](./docs/build_instructions/GXDE_Post_Install.en.md)**
* For Fedora: **[Fedora Build Instructions](./docs/build_instructions/Fedora.en.md)**.

## Usage
The shell is a bar with two sliding sidebars, notification popups, on-screen indicators (volume, brightness), a session screen, an on-screen keyboard, a region screenshot tool and a search launcher. Click the left end of the bar for the left sidebar (AI chat, translator, anime boards) and the right end for the right sidebar (quick toggles, sliders, notifications, calendar, to-do, timer, Wi-Fi/Bluetooth/audio dialogs). Right-click a tray icon for its menu.

The QML lives in `res/shell` (installed to `share/flake-top-panel/shell`; set `FLAKE_SHELL_DIR` to use another copy). It runs on the in-tree `Flake.Runtime` module (`src/runtime`), with no Quickshell dependency. Settings are kept in `~/.config/flakeshell/config.json`.

Bind keys in your compositor to the IPC commands, for example:
```sh
flake-top-panel ipc call sidebarRight toggle
flake-top-panel ipc call sidebarLeft toggle
flake-top-panel ipc call session toggle
flake-top-panel ipc call osk toggle            # on-screen keyboard
flake-top-panel ipc call region screenshot     # drag for a region, click for the screen
flake-top-panel ipc call search toggle         # apps, math (=), commands ($), web (?), clipboard (;), emoji (:)
flake-top-panel ipc shortcut barToggle
flake-top-panel ipc list            # every target and shortcut
```

Workspaces, the active window and night light read Hyprland when it is running. Elsewhere the shell uses what the compositor offers:

| Feature | Outside Hyprland |
| --- | --- |
| Active window (left of the bar) | wlr-foreign-toplevel: the app id over the app's name from its `.desktop` file, not the window title; the GXDE desktop counts as no window |
| Workspace number | ext-workspace (`ext_workspace_manager_v1`) |
| App indicator (middle of the bar) | wlr-foreign-toplevel, on Hyprland too; pin apps with right-click or `bar.apps.pinnedApps` |
| Night light, brightness | FlakeWM's D-Bus (`top.gxde.Wlcom.NightMode`, `top.gxde.Wlcom.Screen`) |
| On-screen keyboard | `zwp_virtual_keyboard_v1`, with a US layout |
| Region screenshot | wlr-screencopy; copied to the clipboard, and saved to `screenSnip.savePath` when set |
| Super opens the search | KGlobalAccel (`org.kde.kglobalaccel`, FlakeWM or KWin): the panel asks for a bare Super as the `searchToggle` action of its `flake-top-panel` component. If the key is taken, use the IPC command; a key set for the action in the compositor wins |

The shell serves `org.freedesktop.Notifications` when no other notification daemon owns it.

### Colors over D-Bus
For D-Bus reference, please refer to [D-Bus.md](./docs/dbus/D-Bus.md).

## Roadmap
- [ ] Settings center.



<!-- CONTRIBUTING -->
## Contributing
Please read [CONTRIBUTING.md](CONTRIBUTING.md).

### Top contributors
<a href="https://github.com/Flake-Shell/flake-top-panel/contributors">
  <img src="https://contrib.rocks/image?repo=Flake-Shell/flake-top-panel" alt="contrib.rocks image" />
</a>

## License

Distributed under the GNU GENERAL PUBLIC LICENSE Version 3. See `COPYING` for more information.

For all the vendored libraries' version, please read `lib/3rdparty/VERSION.md`.

This software contains the source code from `Illogical Impluse`, which is licensed under [GNU GENERAL PUBLIC LICENSE Version 3](https://github.com/end-4/dots-hyprland/blob/main/LICENSE). Additional licensing info could be found at [NOTICE.md](./NOTICE.md).

## Contact
To contact me, please utilize the issue.

## Acknowledgments
### Authors of Third Party Libraries Used
* **End4 Dots**: Clsty.
* **Layershell-Qt**: KDE.
* **Material Color Utility**: Material Foundation.
* **Abseil**: Google Inc.
* **Google Test**: Google Inc.
* **QWindowKit**: Stdware Collections.
* **Qmsetup**: Stdware Collections.
* **Syscmdline**: SineStriker.
* **libdbusmenu-lxqt**: lxqt.
* **KDE Frameworks 6**: KDE.
* **illogical-impulse** (the shell in `res/shell`, GPL-3.0): end-4 and the dots-hyprland contributors.
* **rounded-polygon-qmljs** (Apache-2.0): end-4.
* **fuzzysort** (MIT): Stephen Kamenar.


### Template & Reference
* [Best-README-Template](https://github.com/othneildrew/Best-README-Template.git)
* [LXQt-Panel](https://github.com/lxqt/lxqt-panel.git)
* [PAUVControl-Qt](https://github.com/lxqt/pavucontrol-qt.git)
