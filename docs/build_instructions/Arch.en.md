# Building Instruction: Arch Linux

## Install Dependencies
```bash
sudo pacman -S --needed base-devel bazel pkgconf qt6-base qt6-wayland qt6-declarative qt6-5compat layer-shell-qt kservice libdbusmenu-lxqt libpulse glib2 libxcb wayland
```

> ℹ️ **Note**: The `bazel` package is x86_64 only; on Arch Linux ARM install Bazelisk as `bazel` instead: `sudo scripts/install_bazelisk.sh`. It runs the Bazel version in `.bazelversion`.

## Build as Arch Package (Recommended)
If you prefer a proper system-managed installation, you can build and install a `.pkg.tar.zst` package using `makepkg`:

```bash
cd arch
makepkg -si
```

The package will be managed by `pacman`, so it can be removed cleanly with `sudo pacman -R flake-top-panel`.

## Build & Installation (Skipping Building The `.pkg.tar.zst` Package)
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
