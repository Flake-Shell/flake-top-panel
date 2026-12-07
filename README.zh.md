# Flake Top Panel
一个整体式的顶栏，带来`Illogical Impluse`的外观并移除了对QuickShell和Hyprland的依赖，以在堆叠式的FlakeWM使用。

![屏幕截图](./docs/screenshots/screenshot.png)

### 依赖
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

## 快速上手
### 构建
请阅读如下构建指南：
* 对于基于Archlinux的发行版: **[在基于Arch的发行版上构建](./docs/build_instructions/Arch.zh.md)**.
* 对于基于Debian的发行版: **[在基于Debian的发行版上构建](./docs/build_instructions/Debian.zh.md)**.
  * **[在GXDE上安装HuskyPanel后需要做的事](./docs/build_instructions/GXDE_Post_Install.zh.md)**
* 对于Fedora: **[在基于Fedora上构建](./docs/build_instructions/Fedora.zh.md)**.

## 如何使用
本 Shell 包含状态栏、左右两个滑动侧边栏、通知弹窗、屏幕指示器（音量、亮度）、会话界面、屏幕键盘、区域截图和搜索启动器。点击状态栏左端打开左侧栏（AI 对话、翻译、动漫图库），点击右端打开右侧栏（快捷开关、滑块、通知、日历、待办、计时器、Wi-Fi/蓝牙/音频对话框）。右键托盘图标即可打开其菜单。

QML 位于 `res/shell`（安装到 `share/flake-top-panel/shell`；可用 `FLAKE_SHELL_DIR` 指定其他位置），运行在项目内置的 `Flake.Runtime` 模块（`src/runtime`）之上，不依赖 Quickshell。设置保存在 `~/.config/flakeshell/config.json`。

在合成器中将快捷键绑定到 IPC 命令，例如：
```sh
flake-top-panel ipc call sidebarRight toggle
flake-top-panel ipc call sidebarLeft toggle
flake-top-panel ipc call session toggle
flake-top-panel ipc call osk toggle            # 屏幕键盘
flake-top-panel ipc call region screenshot     # 拖动截取区域，单击截取整个屏幕
flake-top-panel ipc call search toggle         # 应用、计算（=）、命令（$）、网页（?）、剪贴板（;）、表情（:）
flake-top-panel ipc shortcut barToggle
flake-top-panel ipc list            # 列出所有目标与快捷键
```

工作区、当前窗口和夜间模式在 Hyprland 下读取 Hyprland 的状态。其他环境下使用合成器提供的接口：

| 功能 | Hyprland 以外 |
| --- | --- |
| 当前窗口（状态栏左侧） | wlr-foreign-toplevel：上行为 app id，下行为 `.desktop` 文件中的应用名，而非窗口标题；GXDE 桌面视为没有窗口 |
| 工作区编号 | ext-workspace（`ext_workspace_manager_v1`） |
| 应用指示器（状态栏中间） | wlr-foreign-toplevel，Hyprland 下同样如此；右键或 `bar.apps.pinnedApps` 固定应用 |
| 夜间模式、亮度 | FlakeWM 的 D-Bus（`top.gxde.Wlcom.NightMode`、`top.gxde.Wlcom.Screen`） |
| 屏幕键盘 | `zwp_virtual_keyboard_v1`，按美式键盘布局 |
| 区域截图 | wlr-screencopy；复制到剪贴板，设置了 `screenSnip.savePath` 时另存一份 |
| 按 Super 打开搜索 | KGlobalAccel（`org.kde.kglobalaccel`，FlakeWM 或 KWin）：面板为 `flake-top-panel` 组件的 `searchToggle` 动作申请单独的 Super 键。按键已被占用时请用 IPC 命令；合成器里为该动作设置的按键优先 |

当没有其他通知守护进程时，本 Shell 会接管 `org.freedesktop.Notifications`。

### D-Bus颜色控制
对于D-Bus控制，请参阅[D-Bus.zh.md](./docs/dbus/D-Bus.zh.md).

## 里程碑
- [ ] 控制中心

## 贡献者
请参阅[CONTRIBUTING.md](CONTRIBUTING.md).

### 最活跃的贡献者
<a href="https://github.com/Flake-Shell/flake-top-panel/contributors">
  <img src="https://contrib.rocks/image?repo=Flake-Shell/flake-top-panel" alt="contrib.rocks image" />
</a>

## 许可证
本项目以GNU GENERAL PUBLIC LICENSE Version 3许可发行，请参阅`COPYING`以获取更多许可证信息。

对于所有集成的第三方库的许可证，请参阅`lib/3rdparty/VERSION.md`。

本软件包含来自 `Illogical Impluse` 的源代码，该代码采用 [GNU 通用公共许可证第 3 版 (GNU General Public License Version 3)](https://github.com/end-4/dots-hyprland/blob/main/LICENSE) 授权。更多许可信息请参阅 [NOTICE.md](./NOTICE.md)。

## 联系我们
请善用Issue功能。

## 特别鸣谢
### 第三方库作者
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
* **illogical-impulse**（`res/shell` 中的 Shell，GPL-3.0）：end-4 及 dots-hyprland 贡献者。
* **rounded-polygon-qmljs**（Apache-2.0）：end-4。
* **fuzzysort**（MIT）：Stephen Kamenar。

### 模板与参考
* [Best-README-Template](https://github.com/othneildrew/Best-README-Template.git)
* [LXQt-Panel](https://github.com/lxqt/lxqt-panel.git)
* [PAUVControl-Qt](https://github.com/lxqt/pavucontrol-qt.git)
