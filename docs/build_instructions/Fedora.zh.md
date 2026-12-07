# 在Fedora上构建HuskyPanel
> ⚠️ **严重警告**：Fedora 自带其构建的 Qt。混用不同版本的 Qt **会**导致 ABI 不匹配，可能损坏你的桌面会话，严重时甚至无法进入图形界面。**在安装任何依赖前，您应该手动执行一遍`sudo dnf upgrade --refresh`以升级所有软件包，您已经被警告过了。**

举个例子，一些Fedora Workstation，如FC43的出厂Qt版本是6.9, 你需要装devel包，从仓库上下载的版本往往是6.10+，但是DNF不会自动帮你更新剩下的旧Qt工具链，所以ABI不匹配了...

怎么解决呢？只需要手动执行一遍`sudo dnf upgrade --refresh`以升级所有软件包即可。

## 安装依赖
```bash
sudo dnf install gcc-c++ pkgconf-pkg-config wayland-devel libxcb-devel qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtwayland-devel layer-shell-qt-devel libdbusmenu-lxqt-devel kf6-kservice-devel pulseaudio-libs-devel glib2-devel
```

Fedora 没有打包 Bazel，请把 Bazelisk 安装为 `bazel`，它会运行 `.bazelversion` 中指定的 Bazel 版本：
```bash
sudo scripts/install_bazelisk.sh
```

## 构建 RPM 软件包（推荐）
如果你希望通过包管理器来管理安装，可以构建并安装 RPM 软件包。请确保您**位于项目根目录**。

首先安装打包工具：
```bash
sudo dnf install rpmdevtools rpm-build
```

然后创建源码包并构建 RPM：
```bash
rpmdev-setuptree
APP_VERSION=$(awk '/^%global app_version/ {print $3}' fedora/flake-top-panel.spec)
git archive --format=tar.gz --prefix="flake-top-panel-${APP_VERSION}/" \
    -o ~/rpmbuild/SOURCES/flake-top-panel-${APP_VERSION}.tar.gz HEAD
cp fedora/flake-top-panel.spec ~/rpmbuild/SPECS/
rpmbuild -ba ~/rpmbuild/SPECS/flake-top-panel.spec
```

然后安装构建好的软件包：
```bash
sudo dnf install ~/rpmbuild/RPMS/$(uname -m)/flake-top-panel-*.rpm
```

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
