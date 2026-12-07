# 在Arch Linux上构建flake-top-panel

## 安装依赖
```bash
sudo pacman -S --needed base-devel bazel pkgconf qt6-base qt6-wayland qt6-declarative qt6-5compat layer-shell-qt kservice libdbusmenu-lxqt libpulse glib2 libxcb wayland
```

> ℹ️ **注意**: `bazel` 软件包只有 x86_64 版本，在 Arch Linux ARM 上请改为把 Bazelisk 安装为 `bazel`：`sudo scripts/install_bazelisk.sh`。它会运行 `.bazelversion` 中指定的 Bazel 版本。

## 构建软件包（推荐）

如果你希望通过包管理器来管理安装，请您使用 `makepkg`构建`.pkg.tar.zst` 包：

```bash
cd arch
makepkg -si
```

软件包会被`pacman`管理，可通过`sudo pacman -R flake-top-panel`干净卸载。

## 构建与安装（不通过软件包）
### 构建面板自身
```bash
bazel build --config=release //:flake-top-panel
```

首次构建会下载所需的 Bazel 规则，可能会持续数分钟...想不安装直接试用，运行 `bazel run //:flake-top-panel` 即可，它会直接使用源码树中的 shell。

### (可选) 安装到系统
```bash
bazel build --config=release //:install
sudo bazel-bin/install --prefix=/usr/local
```

`--prefix` 默认为 `/usr/local`；`--destdir=DIR` 会把文件放到 `DIR` 下（用于打包）。

> ⚠️ **注意**：当前flake-top-panel**不会**自动启动。要在登录时自动拉起，请在您的桌面环境中手动为它配置自动启动。

#### (仅限KWin/Plasma) 安装KWin脚本
KWin app-bridge 脚本插件会随面板一起安装（软件包或 `bazel-bin/install` 都会安装）。如果你**不需要**此插件，给 `bazel-bin/install` 加上 `--no-kwin-plugin`。如需单独安装，请参阅 `plugins/kde/app-bridge` 中的 README。

打开*KDE 设置*，搜索「*KWin*」，在*KWin 脚本*栏中启用名为「*Husky-Panel App Bridge*」的脚本。你可能需要重启 KWin 或重新登录；首次安装后插件不工作的话，重启设备即可。

## 注释
> ⚠️ **注意**: 此面板与Mutter不兼容，也就是无法在GNOME上运行此面板（X11上也许可以，但我们并不支持GNOME，也不会维护与GNOME相关的问题）

Qt 6、KDE Frameworks、LayerShellQt 等系统库通过 `pkg-config` 查找（见 `bazel/system_libs.bzl`），要使用其他前缀下的库，设置 `PKG_CONFIG_PATH` 即可。一些第三方库，例如abseil, gtest, material-color-utilities会默认集成，无需单独安装。`--//:vendored_dbusmenu` 与 `--//:vendored_layershellqt` 会改为静态链接集成的 libdbusmenu-lxqt 与 layer-shell-qt（集成的 layer-shell-qt 需要 Qt ≥ 6.9 及其私有头文件，以及 `wayland-protocols`）。
