/*
 * Copyright (C) 2026 CharOfString <root@charofstring.cc>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "src/runtime/runtime.h"

#include <QDir>
#include <QFile>
#include <QUrl>
#include <QtQml>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

#include "src/components/battery_indicator/battery_indicator.h"
#include "src/components/bluetooth/bluetooth_handler.h"
#include "src/components/network_control/network_control_handler.h"
#include "src/components/system_tray/system_tray_handler.h"
#include "src/components/system_tray/tray_icon_image_handler.h"
#include "src/components/system_tray/tray_icon_item.h"
#include "src/components/volume_control/volume_control_handler.h"
#include "src/info_server/power_options/power_options.h"
#include "src/info_server/session_handler/session_handler.h"
#include "src/info_server/user_info/user_info.h"
#include "src/runtime/audio.h"
#include "src/runtime/desktop_entries.h"
#include "src/runtime/enums.h"
#include "src/runtime/file_view.h"
#include "src/runtime/flake_wm.h"
#include "src/runtime/hyprland.h"
#include "src/runtime/ipc.h"
#include "src/runtime/material_scheme.h"
#include "src/runtime/menu_model.h"
#include "src/runtime/models.h"
#include "src/runtime/mpris.h"
#include "src/runtime/notifications.h"
#include "src/runtime/pixel_ratio.h"
#include "src/runtime/panel_window.h"
#include "src/runtime/process.h"
#include "src/runtime/scope.h"
#include "src/runtime/screen_capture.h"
#include "src/runtime/shell.h"
#include "src/runtime/task_manager.h"
#include "src/runtime/theme_service.h"
#include "src/runtime/virtual_keyboard.h"
#include "src/runtime/workspace_manager.h"
#include "src/utils/user_avatar_handler/user_avatar_handler.h"
#include "src/utils/xdg_icon_handler/xdg_icon_handler.h"

namespace panel {
namespace runtime {

namespace {

constexpr char kRuntime[] = "Flake.Runtime";
constexpr char kBackend[] = "Flake.Backend";
constexpr char kUncreatable[] = "Provided by the shell runtime.";

template <typename T>
void Uncreatable(const char* uri, const char* name) {
  qmlRegisterUncreatableType<T>(uri, 1, 0, name, kUncreatable);
}

template <typename T>
void Instance(const char* uri, const char* name, T* object) {
  QQmlEngine::setObjectOwnership(object, QQmlEngine::CppOwnership);
  qmlRegisterSingletonInstance<T>(uri, 1, 0, name, object);
}

// QML documents that are part of Flake.Runtime.
void RegisterQmlShims(const QString& shell_root) {
  const QDir dir(shell_root + QStringLiteral("/runtime"));
  for (const QString& file : dir.entryList({QStringLiteral("*.qml")},
      QDir::Files)) {
    const QString name = file.chopped(4);
    const QUrl url = QUrl::fromLocalFile(dir.filePath(file));
    QFile source(dir.filePath(file));
    const bool singleton = source.open(QIODevice::ReadOnly) &&
      source.readAll().contains("pragma Singleton");
    if (singleton) {
      qmlRegisterSingletonType(url, kRuntime, 1, 0,
        name.toUtf8().constData());
    } else {
      qmlRegisterType(url, kRuntime, 1, 0, name.toUtf8().constData());
    }
  }
}

}  // namespace


void RegisterRuntime(QObject* owner, QQmlEngine& engine,
    const QString& shell_root) {
  LOG(INFO) << absl::StrCat("Registering the shell runtime...");

  // Basic building blocks.
  qmlRegisterType<Scope>(kRuntime, 1, 0, "Scope");
  qmlRegisterType<Scope>(kRuntime, 1, 0, "Singleton");
  qmlRegisterType<Process>(kRuntime, 1, 0, "Process");
  qmlRegisterType<StdioCollector>(kRuntime, 1, 0, "StdioCollector");
  qmlRegisterType<SplitParser>(kRuntime, 1, 0, "SplitParser");
  Uncreatable<DataStreamParser>(kRuntime, "DataStreamParser");
  qmlRegisterType<FileView>(kRuntime, 1, 0, "FileView");
  qmlRegisterType<JsonAdapter>(kRuntime, 1, 0, "JsonAdapter");
  qmlRegisterType<JsonObject>(kRuntime, 1, 0, "JsonObject");
  Uncreatable<FileViewError>(kRuntime, "FileViewError");
  qmlRegisterType<ScriptModel>(kRuntime, 1, 0, "ScriptModel");
  Uncreatable<ObjectListModel>(kRuntime, "ObjectModel");

  // Windows.
  qmlRegisterType<PanelWindow>(kRuntime, 1, 0, "PanelWindow");
  qmlRegisterType<PopupWindow>(kRuntime, 1, 0, "PopupWindow");
  qmlRegisterType<Region>(kRuntime, 1, 0, "Region");
  Uncreatable<ShellWindow>(kRuntime, "ShellWindow");
  Uncreatable<PanelAnchors>(kRuntime, "PanelAnchors");
  Uncreatable<PanelEdges>(kRuntime, "PanelEdges");
  Uncreatable<PopupAnchor>(kRuntime, "PopupAnchor");
  Uncreatable<Edges>(kRuntime, "Edges");
  Uncreatable<ExclusionMode>(kRuntime, "ExclusionMode");
  Uncreatable<WlrLayer>(kRuntime, "WlrLayer");
  Uncreatable<WlrKeyboardFocus>(kRuntime, "WlrKeyboardFocus");
  Uncreatable<ShellScreen>(kRuntime, "ShellScreen");

  // IPC.
  qmlRegisterType<IpcHandler>(kRuntime, 1, 0, "IpcHandler");
  qmlRegisterType<GlobalShortcut>(kRuntime, 1, 0, "GlobalShortcut");

  // Notifications.
  qmlRegisterType<NotificationServer>(kRuntime, 1, 0, "NotificationServer");
  Uncreatable<Notification>(kRuntime, "Notification");
  Uncreatable<NotificationAction>(kRuntime, "NotificationAction");
  Uncreatable<NotificationUrgency>(kRuntime, "NotificationUrgency");
  Uncreatable<NotificationCloseReason>(kRuntime, "NotificationCloseReason");

  // Menus.
  qmlRegisterType<MenuOpener>(kRuntime, 1, 0, "QsMenuOpener");
  Uncreatable<MenuEntry>(kRuntime, "QsMenuEntry");
  Uncreatable<MenuEntry>(kRuntime, "QsMenuHandle");
  Uncreatable<MenuButtonType>(kRuntime, "QsMenuButtonType");

  // Media players, compositor, applications.
  Uncreatable<MprisPlayer>(kRuntime, "MprisPlayer");
  Uncreatable<MprisPlaybackState>(kRuntime, "MprisPlaybackState");
  Uncreatable<MprisLoopState>(kRuntime, "MprisLoopState");
  Uncreatable<HyprlandMonitor>(kRuntime, "HyprlandMonitor");
  Uncreatable<HyprlandWorkspace>(kRuntime, "HyprlandWorkspace");
  Uncreatable<ForeignToplevel>(kRuntime, "ForeignToplevel");
  Uncreatable<Toplevel>(kRuntime, "Toplevel");
  Uncreatable<DesktopEntry>(kRuntime, "DesktopEntry");
  Uncreatable<DesktopAction>(kRuntime, "DesktopAction");
  Uncreatable<PixelRatio>(kRuntime, "PixelRatio");
  Uncreatable<AudioNode>(kRuntime, "PwNode");
  Uncreatable<AudioNodeAudio>(kRuntime, "AudioNodeAudio");
  Uncreatable<frontend::TrayIconItem>(kRuntime, "SystemTrayItem");
  Uncreatable<PowerProfile>(kRuntime, "PowerProfile");
  Uncreatable<UPowerDeviceState>(kRuntime, "UPowerDeviceState");

  auto* shell = new Shell(owner);
  Instance(kRuntime, "Shell", shell);
  Instance(kRuntime, "Mpris", new Mpris(owner));
  // Hyprland first: ToplevelManager subscribes to its events.
  Instance(kRuntime, "Hyprland", new Hyprland(owner));
  Instance(kRuntime, "ToplevelManager", new ToplevelManager(owner));
  Instance(kRuntime, "DesktopEntries", new DesktopEntries(owner));
  auto* material_scheme = new MaterialScheme(owner);
  Instance(kRuntime, "MaterialScheme", material_scheme);
  Instance(kRuntime, "ThemeService",
    new ThemeService(material_scheme, owner));
  Instance(kRuntime, "FlakeWm", new FlakeWm(owner));
  Instance(kRuntime, "VirtualKeyboard", new VirtualKeyboard(owner));
  Instance(kRuntime, "WorkspaceManager", new WorkspaceManager(owner));
  Instance(kRuntime, "TaskManager", new TaskManager(owner));
  Instance(kRuntime, "ScreenCapture", new ScreenCapture(owner));

  RegisterQmlShims(shell_root);

  // System backends.
  auto* volume = new frontend::VolumeControlHandler(owner);
  Instance(kBackend, "VolumeHandler", volume);
  Instance(kRuntime, "Pipewire", new AudioDevices(volume, owner));
  Instance(kBackend, "BluetoothHandler",
    new frontend::BluetoothHandler(owner));
  Instance(kBackend, "NetworkHandler",
    new frontend::NetworkControlHandler(owner));
  Instance(kBackend, "BatteryHandler",
    new frontend::BatteryIndicator(owner));
  auto* tray = new frontend::SystemTrayHandler(owner);
  Instance(kBackend, "TrayHandler", tray);
  Instance(kBackend, "SessionProvider",
    new backend::SessionHandler(owner));
  Instance(kBackend, "PowerProvider", new backend::PowerOptions(owner));
  Instance(kBackend, "UserInfoProvider", new backend::UserInfo(owner));

  // Image providers (the engine takes ownership).
  engine.addImageProvider(QStringLiteral("icon"), new utils::XdgIconHandler());
  engine.addImageProvider(QStringLiteral("useravatar"),
    new utils::UserAvatarHandler());
  engine.addImageProvider(QStringLiteral("trayicon"),
    new frontend::TrayIconImageHandler(tray));
  engine.addImageProvider(QStringLiteral("notifimage"),
    NotificationImageProvider::Instance());
  engine.addImageProvider(QStringLiteral("qicon"),
    IconCacheProvider::Instance());
  engine.addImageProvider(QStringLiteral("screencapture"),
    ScreenCaptureImageProvider::Instance());

  LOG(INFO) << absl::StrCat("Shell runtime registered.");
}

}  // namespace runtime
}  // namespace panel
