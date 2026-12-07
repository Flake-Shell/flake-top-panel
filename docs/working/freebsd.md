# FreeBSD (EXPERIMENTAL)

- FreeBSD 14.0+
- KDE Plasma 6 桌面环境
- Qt 6.5+
- Wayland 会话（推荐）或 EWMH 兼容的 X11 窗口管理器

```sh
sudo pkg install \
    bazel \
    pkgconf \
    wayland \
    qt6-base \
    qt6-declarative \
    qt6-wayland \
    kf6-kservice \
    layer-shell-qt6 \
    libdbusmenu-lxqt \
    pulseaudio \
    glib \
    libxcb
```

### Build
```sh
git clone <repo-url>
cd flake-top-panel
bazel build --config=release //:install
```

Add `--//:vendored_dbusmenu` and/or `--//:vendored_layershellqt` to link the
vendored libraries instead of the system ones.

### Install

```sh
sudo bazel-bin/install --prefix=/usr/local
```
