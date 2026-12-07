# Building Instruction: Fedora
> ⚠️ **WARNING**: Fedora ships its own Qt build. Mixing Qt versions **will** cause ABI mismatches, which can corrupt your desktop session and potentially make your system unbootable into a graphical environment. Before installing dependency you will have run `sudo dnf upgrade --refresh` manually. YOU HAVE BEEN WARNED.

For example, some Fedora Workstation, e.g. FC43 ships with Qt 6.9, your devel package downloaded from the repo will be 6.10+, this will cause a ABI mismatch and DNF will NOT upgrade the rest of the Qt toolchain for you...

How to resolve it? Simply upgrade your system's softwares with `sudo dnf upgrade --refresh`.

## Install Dependencies
```bash
sudo dnf install gcc-c++ pkgconf-pkg-config wayland-devel libxcb-devel qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtwayland-devel layer-shell-qt-devel libdbusmenu-lxqt-devel kf6-kservice-devel pulseaudio-libs-devel glib2-devel
```

Bazel itself is not packaged for Fedora. Install Bazelisk as `bazel`, which runs the Bazel version in `.bazelversion`:
```bash
sudo scripts/install_bazelisk.sh
```

## Build as RPM Package (Recommended)
If you prefer a proper system-managed installation, you can build and install an RPM package. Make sure you are **on the project root**.

First, install following packaging tools:
```bash
sudo dnf install rpmdevtools rpm-build
```

Then create the source tarball and build the RPM:
```bash
rpmdev-setuptree
APP_VERSION=$(awk '/^%global app_version/ {print $3}' fedora/flake-top-panel.spec)
git archive --format=tar.gz --prefix="flake-top-panel-${APP_VERSION}/" \
    -o ~/rpmbuild/SOURCES/flake-top-panel-${APP_VERSION}.tar.gz HEAD
cp fedora/flake-top-panel.spec ~/rpmbuild/SPECS/
rpmbuild -ba ~/rpmbuild/SPECS/flake-top-panel.spec
```

Then install the built package:
```bash
sudo dnf install ~/rpmbuild/RPMS/$(uname -m)/flake-top-panel-*.rpm
```

## Build & Installation (Skipping Building The RPM Package)
### Build the Bar Itself
```bash
bazel build --config=release //:flake-top-panel
```

The first build downloads the Bazel rules it needs and could last for minutes. To try the panel without installing it, run `bazel run //:flake-top-panel`; it finds the shell in the source tree.

### (Optional) Install to System
```bash
bazel build --config=release //:install
sudo bazel-bin/install --prefix=/usr/local
```

`--prefix` defaults to `/usr/local`; `--destdir=DIR` stages the files under `DIR` instead.

> **Note**: Currently flake-top-panel does NOT autostart itself after you login, you may want to add it to your desktop environment's autostart settings MANUALLY.

### (KWin Only) Install the Plugin
The KWin app-bridge script plugin is installed together with the panel, by the package or by `bazel-bin/install`. If you do **not** want the plugin, pass `--no-kwin-plugin` to `bazel-bin/install`. To install it on its own, turn to the README in `plugins/kde/app-bridge`.

Navigate to *KDE Settings*, search "*KWin*", and enable the script named "*Husky-Panel App Bridge*" in the *KWin Script* section. You may need to restart KWin or log out and back in. If the plugin does not work because it is the first time you install, simply restart your device.

## Side Notes
> ⚠️ **Note**: This panel is NOT compatible with Mutter, hence there is no way to run this panel on GNOME. (On X11 session it may, but we do not officially support GNOME).

Qt 6, KDE Frameworks, LayerShellQt and the other system libraries are found with `pkg-config` (see `bazel/system_libs.bzl`); set `PKG_CONFIG_PATH` to build against another prefix. Some third-party libraries (abseil, gtest, material-color-utilities) are always vendored and do NOT need to be installed separately. `--//:vendored_dbusmenu` and `--//:vendored_layershellqt` link the vendored libdbusmenu-lxqt and layer-shell-qt instead of the system ones (the vendored layer-shell-qt needs Qt ≥ 6.9 with its private headers and `wayland-protocols`).
