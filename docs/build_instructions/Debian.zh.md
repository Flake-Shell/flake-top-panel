# 在基于Debian的发行版上构建flake-top-panel

> ⚠️ **注意**: 对于Debian，确保你正在使用基于Trixie的发行版（或 Ubuntu 26.04）。

> ℹ️ **注意**: 对于GXDE用户，我们使用了GXDE25测试了构建。一些会话选项在默认桌面上不可用，但是编译应该没问题。您需要使用`QT_QPA_PLATFORMTHEME=QT_QUICK_CONTROLS_STYLE=Basic flake-top-panel`指令来启动面板。

> ℹ️ **注意**: 似乎Debian仓库没有`libdbusmenu-lxqt`的devel包。幸运的是我们集成了这个库，下面每条 `bazel` 命令都加上 `--//:vendored_dbusmenu` 即可（构建 `.deb` 时会自动加上）。

## 安装依赖
在项目根目录下：
```bash
sudo apt install build-essential devscripts
sudo apt build-dep ./
```

`apt build-dep` 会安装 `debian/control` 中的 `Build-Depends`。Debian 和 Ubuntu 没有较新的 Bazel 软件包，请把 Bazelisk 安装为 `bazel`，它会运行 `.bazelversion` 中指定的 Bazel 版本：
```bash
sudo scripts/install_bazelisk.sh
```

## 构建 .deb 软件包（推荐）
```bash
dpkg-buildpackage -us -uc -b
sudo apt install ../flake-top-panel_*.deb
```

## 构建与安装（不通过软件包）
### 构建面板自身
```bash
bazel build --config=release --//:vendored_dbusmenu //:flake-top-panel
```

首次构建会下载所需的 Bazel 规则，可能会持续数分钟...想不安装直接试用，运行 `bazel run --//:vendored_dbusmenu //:flake-top-panel` 即可，它会直接使用源码树中的 shell。

### (可选) 安装到系统
```bash
bazel build --config=release --//:vendored_dbusmenu //:install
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
