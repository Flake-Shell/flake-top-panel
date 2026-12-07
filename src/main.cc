/*
 * Copyright (C) 2025 CharOfString <root@charofstring.cc>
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

#include <gio/gio.h>

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QUrl>

#include "absl/log/initialize.h"
#include "absl/log/globals.h"
#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

#include "src/font_loader/font_loader.h"
#include "src/info_server/tray_handler/tray_def.h"
#include "src/runtime/ipc.h"
#include "src/runtime/runtime.h"
#include "src/runtime/shell.h"
#include "src/info_server/current_window/current_window_provider_factory.h"


void LoadIconFonts() {
  panel::loader::FontLoader::GetOutlinedMaterialSymbolFont();
  panel::loader::FontLoader::GetSharpMaterialSymbolFont();
  panel::loader::FontLoader::GetRoundedMaterialSymbolFont();
}


QString ReadGSettingsString(const char* schema_id, const char* key) {
  GSettingsSchemaSource* source = g_settings_schema_source_get_default();
  if (source == nullptr) {
    return {};
  }

  GSettingsSchema* schema = g_settings_schema_source_lookup(
    source, schema_id, true);
  if (schema == nullptr || !g_settings_schema_has_key(schema, key)) {
    if (schema != nullptr) {
      g_settings_schema_unref(schema);
    }
    return {};
  }

  GSettings* settings = g_settings_new_full(schema, nullptr, nullptr);
  gchar* value = g_settings_get_string(settings, key);
  const QString result = QString::fromUtf8(value);
  g_free(value);
  g_object_unref(settings);
  g_settings_schema_unref(schema);
  return result;
}


void LoadWaylandIconTheme() {
  if (!QGuiApplication::platformName().contains(
      QStringLiteral("wayland"), Qt::CaseInsensitive)) {
    return;
  }

  QString icon_theme = ReadGSettingsString(
    "com.deepin.dde.appearance", "icon-theme");
  if (icon_theme.isEmpty()) {
    icon_theme = ReadGSettingsString(
      "org.gnome.desktop.interface", "icon-theme");
  }
  if (icon_theme.isEmpty()) {
    LOG(WARNING) << absl::StrCat("No Wayland icon theme found in GSettings.");
    return;
  }

  QIcon::setThemeName(icon_theme);
  LOG(INFO) << absl::StrCat("Loaded Wayland icon theme from GSettings: ",
    icon_theme.toStdString(), ".");
}


/**
 * @brief Moves state and cache directories left by the old executable name.
 *
 * @details The program was called husky-panel before, and Qt derives the
 *          per-application state and cache directories from that name. The
 *          old directory is renamed only when the new one does not exist yet,
 *          so this runs once and never overwrites anything.
 */
void MigrateLegacyDataDirs() {
  for (const auto location : {QStandardPaths::StateLocation,
      QStandardPaths::CacheLocation}) {
    const QString current = QStandardPaths::writableLocation(location);
    if (current.isEmpty() || QFileInfo::exists(current)) {
      continue;
    }
    const QString legacy = QFileInfo(current).absolutePath()
      + QStringLiteral("/husky-panel");
    if (!QFileInfo(legacy).isDir()) {
      continue;
    }
    if (QDir().rename(legacy, current)) {
      LOG(INFO) << absl::StrCat("Moved \"", legacy.toStdString(), "\" to \"",
        current.toStdString(), "\".");
    } else {
      LOG(WARNING) << absl::StrCat("Could not move \"", legacy.toStdString(),
        "\" to \"", current.toStdString(), "\".");
    }
  }
}


int main(int argc, char *argv[]) {
  // `flake-top-panel ipc ...` talks to a running shell and exits.
  if (argc >= 2 && qstrcmp(argv[1], "ipc") == 0) {
    QCoreApplication client(argc, argv);
    return panel::runtime::RunIpcClient(
      QCoreApplication::arguments().mid(2));
  }

  absl::InitializeLog();
  absl::SetMinLogLevel(absl::LogSeverityAtLeast::kInfo);

  // GXDE-Wlcom is a native Wayland compositor. Desktop-wide compatibility
  // settings may put DXcb before Wayland, so override them before QApplication
  // selects its QPA plugin.
  if (panel::backend::IsGxdeWlcom()) {
    qputenv("QT_QPA_PLATFORM", "wayland");
    LOG(INFO) << absl::StrCat("GXDE-Wlcom detected via gxde-identifier-v1. ",
      "Enforcing the native Wayland QPA backend.");
  }

  if (!qEnvironmentVariableIsSet("QSG_USE_SIMPLE_ANIMATION_DRIVER")) {
    qputenv("QSG_USE_SIMPLE_ANIMATION_DRIVER", "1");
  }

  // The shell styles every control itself.
  qputenv("QT_QPA_PLATFORMTHEME", "");
  QQuickStyle::setStyle(QStringLiteral("Basic"));

  panel::backend::InitSystemTrayTypes();

  QApplication application(argc, argv);
  application.setApplicationName(QStringLiteral("flake-top-panel"));
  application.setQuitOnLastWindowClosed(false);
  MigrateLegacyDataDirs();
  LoadWaylandIconTheme();
  LoadIconFonts();

  const QString shell_root = panel::runtime::Shell::ResolveShellRoot();
  if (!QDir(shell_root).exists(QStringLiteral("shell.qml"))) {
    LOG(ERROR) << absl::StrCat("No shell.qml found in \"",
      shell_root.toStdString(), "\". Set FLAKE_SHELL_DIR to the shell ",
      "directory.");
    return 1;
  }

  // Destroyed after the engine and before the application.
  QObject runtime_owner;
  QQmlApplicationEngine engine;
  engine.addImportPath(shell_root);
  panel::runtime::RegisterRuntime(&runtime_owner, engine, shell_root);

  QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
    &application, []() { QCoreApplication::exit(1); },
    Qt::QueuedConnection);
  engine.load(QUrl::fromLocalFile(shell_root + QStringLiteral("/shell.qml")));
  if (engine.rootObjects().isEmpty()) {
    LOG(ERROR) << absl::StrCat("Failed to load the shell.");
    return 1;
  }

  return application.exec();
}
