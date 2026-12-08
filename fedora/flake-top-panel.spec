%global app_name    flake-top-panel
%global app_version 1.0.4

Name:           %{app_name}
Version:        %{app_version}
Release:        3%{?dist}
Summary:        An integrated top bar that brings the look of Illogical Impulse
# The shell in res/shell bundles Apache-2.0 and MIT code; see NOTICE.md.
License:        GPL-3.0-only AND Apache-2.0 AND MIT
URL:            https://github.com/Flake-Shell/flake-top-panel

# Renamed from husky-panel.
Obsoletes:      husky-panel < 1.0.2
Provides:       husky-panel = %{version}-%{release}

Source0:        %{app_name}-%{app_version}.tar.gz

# Bazel builds without -g, so there is nothing for a debuginfo package.
%global debug_package %{nil}

# Built with Bazel, which Fedora does not package: put bazel (or Bazelisk,
# see scripts/install_bazelisk.sh) on PATH first.
BuildRequires:  gcc-c++
BuildRequires:  pkgconf-pkg-config
BuildRequires:  wayland-devel
BuildRequires:  libxcb-devel
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  qt6-qtwayland-devel
BuildRequires:  layer-shell-qt-devel
BuildRequires:  libdbusmenu-lxqt-devel
BuildRequires:  kf6-kservice-devel
BuildRequires:  pkgconfig(libpulse)
BuildRequires:  pkgconfig(gio-2.0)

Requires:       qt6-qtbase
Requires:       qt6-qtdeclarative
Requires:       qt6-qtwayland
Requires:       layer-shell-qt
Requires:       libdbusmenu-lxqt
Requires:       kf6-kservice
Requires:       pulseaudio-libs
Requires:       glib2
Requires:       qt6-qt5compat
Recommends:     NetworkManager
Recommends:     brightnessctl
Recommends:     libnotify
Suggests:       kf6-syntax-highlighting
Suggests:       ddcutil

%description
An integrated top bar that brings the look of Illogical Impulse while removing
dependencies on QuickShell and Hyprland so that you may use it for stacking
compositors.

The shell is a bar with two sliding sidebars, notification popups, on-screen
indicators (volume, brightness) and a session screen. Click the left end of the
bar for the left sidebar (AI chat, translator, anime boards) and the right end
for the right sidebar (quick toggles, sliders, notifications, calendar, to-do,
timer, Wi-Fi/Bluetooth/audio dialogs). Right-click a tray icon for its menu.

%prep
%autosetup -n %{app_name}-%{app_version}

%build
bazel build --config=release //:install

%install
bazel run --config=release //:install -- --prefix=%{_prefix} --destdir=%{buildroot}

%files
%license COPYING NOTICE.md res/shell/licenses/MIT-fuzzysort.txt res/shell/licenses/Apache-2.0.txt
%doc README.md CHANGELOG
%{_bindir}/flake-top-panel
%{_datadir}/flake-top-panel/
%{_datadir}/kwin/scripts/marcus-app-bridge/

%changelog
* Tue Dec 08 2026 CharOfString <root@charofstring.cc> - 1.0.4-3
- Find applications when KSycoca lists none (no applications.menu).

* Tue Dec 08 2026 CharOfString <root@charofstring.cc> - 1.0.4-2
- Fixed the build with LayerShellQt older than 6.6.

* Tue Dec 08 2026 CharOfString <root@charofstring.cc> - 1.0.4-1
- Port ii's search launcher and bind it to Super.
- Fixed blury battery icon.
- Added multi-screen support.

* Tue Apr 21 2026 CharOfString <root@charofstring.cc> - 1.0.3-1
- Removed reload topbar & Hyprland button from quick settings.
- Adapted Gamma control for FlakeWM.
- Keep notification images and find app icons by name.
- Keep the overflow menu open while the pointer is in it.
- Changed workspace view into a mini dock.
- Adapted app indicator to flakeWM.
- Adpted screenshot and on-screen keyboard to FlakeWM.

* Tue Apr 21 2026 CharOfString <root@charofstring.cc> - 1.0.2-4
- Migrated to Bazel.

* Tue Apr 21 2026 CharOfString <root@charofstring.cc> - 1.0.2-3
- Fixed the issue of program freezing and waiting for BlueZ on some units without a bluetooth device.

* Tue Apr 21 2026 CharOfString <root@charofstring.cc> - 1.0.2-2
- Fixed Ubuntu 26.04 build.

* Tue Apr 21 2026 CharOfString <root@charofstring.cc> - 1.0.1-1
- Fixed the issue that caused crash by module `Chameleon` is NOT found on some GXDE installations.
- Added *Post Installation Manual for Running Husky Panel on GXDE*
- Fixed keyboard focus issue on XOrg sessions.
- Fixed the alignment issue of the day of the week and date on calendar.
- Fixed the menu height overflow problem.

* Fri Apr 17 2026 CharOfString <root@charofstring.cc> - 1.0.0-1
- Implemented a battery manager
- Added a "About System" page in the config panel
- Fixed minor mistake on network manager flyout
- Fixed focus/keyboard issue on XOrg session
- Fixed App Indicator issue on some XOrg sessions
- Implemented a network manager
- Implemented a bluetooth control panel
- Fixed main window translation missing issue
- Implemented a volume control panel
- Added an exit panel button
- Added Xorg session support
- Fixed the month format issue under EN_US translation in calendar
- Added a config panel with backend for reading/writing config
- Implemented tray icon fold feature
- Added missing translations to the session options
- Added more QML animations to the side menu bar
- Redo the ripple and clip effects of AppIndicator
- Added wlroots WM support for AppIndicator

* Wed Apr 1 2026 CharOfString <root@charofstring.cc> - 0.9.4-1
- Re-implemented all elements w/ QML.
- Made a brand new calendar flyout.
- Enhanced AppDrawer style.
- Added tons of animations to the status bar, application drawer, and calendar.

* Tue Mar 10 2026 CharOfString <root@charofstring.cc> - 0.9.3-1
- Initial RPM packaging
