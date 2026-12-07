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

#include "src/runtime/shell.h"

#include <unistd.h>

#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QUrl>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

#ifndef FLAKE_SHELL_SOURCE_DIR
#define FLAKE_SHELL_SOURCE_DIR ""
#endif

namespace panel {
namespace runtime {

namespace {
Shell* g_instance = nullptr;
}  // namespace


/* ---------- ShellScreen ---------- */

ShellScreen::ShellScreen(QScreen* screen, QObject* parent)
    : QObject(parent), screen_(screen) {
  connect(screen, &QScreen::geometryChanged, this, &ShellScreen::Changed);
  connect(screen, &QScreen::physicalDotsPerInchChanged, this,
    &ShellScreen::Changed);
}

QString ShellScreen::Name() const {
  return screen_ ? screen_->name() : QString();
}

QString ShellScreen::Model() const {
  return screen_ ? screen_->model() : QString();
}

QString ShellScreen::SerialNumber() const {
  return screen_ ? screen_->serialNumber() : QString();
}

int ShellScreen::X() const {
  return screen_ ? screen_->geometry().x() : 0;
}

int ShellScreen::Y() const {
  return screen_ ? screen_->geometry().y() : 0;
}

int ShellScreen::Width() const {
  return screen_ ? screen_->geometry().width() : 0;
}

int ShellScreen::Height() const {
  return screen_ ? screen_->geometry().height() : 0;
}

qreal ShellScreen::DevicePixelRatio() const {
  return screen_ ? screen_->devicePixelRatio() : 1.0;
}


/* ---------- Shell ---------- */

Shell::Shell(QObject* parent) : QObject(parent) {
  g_instance = this;
  shell_root_ = ResolveShellRoot();
  LOG(INFO) << absl::StrCat("Shell root resolved to: ",
    shell_root_.toStdString());

  connect(qApp, &QGuiApplication::screenAdded, this, &Shell::ScreensChanged);
  connect(qApp, &QGuiApplication::screenRemoved, this, [this](QScreen* s) {
    if (ShellScreen* wrapper = wrappers_.take(s)) wrapper->deleteLater();
    emit ScreensChanged();
  });
  connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this,
    &Shell::ClipboardTextChanged);
}


/**
 * @brief Returns the single @c Shell instance, if one was created.
 * @return (Shell*) The instance or nullptr.
 */

Shell* Shell::Instance() {
  return g_instance;
}


/**
 * @brief Locates the shell data directory.
 *
 * @details Lookup order: the @c FLAKE_SHELL_DIR environment variable, the
 *          installed data directory next to the executable
 *          (<prefix>/share/flake-top-panel/shell), the XDG data directories and
 *          finally the Bazel runfiles of the binary, which link to res/shell.
 * @return (QString) Absolute path of the directory containing shell.qml.
 */

QString Shell::ResolveShellRoot() {
  auto has_shell = [](const QString& dir) {
    return !dir.isEmpty() && QFileInfo::exists(dir + "/shell.qml");
  };

  const QString from_env = qEnvironmentVariable("FLAKE_SHELL_DIR");
  if (has_shell(from_env)) return QDir(from_env).absolutePath();

  const QString next_to_exe = QDir(QCoreApplication::applicationDirPath()
    + "/../share/flake-top-panel/shell").absolutePath();
  if (has_shell(next_to_exe)) return next_to_exe;

  for (const QString& dir : QStandardPaths::standardLocations(
      QStandardPaths::GenericDataLocation)) {
    const QString candidate = dir + "/flake-top-panel/shell";
    if (has_shell(candidate)) return candidate;
  }

  // `bazel run //:flake-top-panel`: the shell is in the runfiles, which link
  // back to res/shell in the source tree.
  QString runfiles = qEnvironmentVariable("RUNFILES_DIR");
  if (runfiles.isEmpty()) {
    runfiles = QCoreApplication::applicationFilePath() + ".runfiles";
  }
  const QString from_runfiles = runfiles + "/_main/res/shell";
  if (has_shell(from_runfiles)) return from_runfiles;

  LOG(ERROR) << absl::StrCat("Could not locate the shell directory. Set ",
    "FLAKE_SHELL_DIR to the directory that holds shell.qml.");
  return next_to_exe;
}


ShellScreen* Shell::WrapperFor(QScreen* screen) {
  if (screen == nullptr) return nullptr;
  auto it = wrappers_.find(screen);
  if (it != wrappers_.end()) return it.value();
  auto* wrapper = new ShellScreen(screen, this);
  wrappers_.insert(screen, wrapper);
  return wrapper;
}


QVariantList Shell::Screens() {
  QVariantList list;
  for (QScreen* screen : QGuiApplication::screens()) {
    list.append(QVariant::fromValue<QObject*>(WrapperFor(screen)));
  }
  return list;
}


QString Shell::ClipboardText() const {
  return QGuiApplication::clipboard()->text();
}


void Shell::SetClipboardText(const QString& text) {
  QGuiApplication::clipboard()->setText(text);
}


void Shell::execDetached(const QJSValue& command) {
  QStringList argv;
  QString working_dir;
  QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();

  QJSValue cmd = command;
  if (command.isObject() && !command.isArray() &&
      command.hasProperty(QStringLiteral("command"))) {
    cmd = command.property(QStringLiteral("command"));
    if (command.hasProperty(QStringLiteral("workingDirectory"))) {
      working_dir = command.property(QStringLiteral("workingDirectory"))
        .toString();
    }
    const QVariantMap env = command.property(QStringLiteral("environment"))
      .toVariant().toMap();
    for (auto it = env.begin(); it != env.end(); ++it) {
      if (it.value().isNull()) {
        environment.remove(it.key());
      } else {
        environment.insert(it.key(), it.value().toString());
      }
    }
  }

  for (const QVariant& v : cmd.toVariant().toList()) argv.append(v.toString());
  if (argv.isEmpty()) {
    LOG(WARNING) << absl::StrCat("execDetached called with an empty command.");
    return;
  }

  QProcess process;
  process.setProgram(argv.takeFirst());
  process.setArguments(argv);
  process.setProcessEnvironment(environment);
  if (!working_dir.isEmpty()) {
    process.setWorkingDirectory(QUrl(working_dir).isLocalFile()
      ? QUrl(working_dir).toLocalFile() : working_dir);
  }
  process.setStandardInputFile(QProcess::nullDevice());
  process.setStandardOutputFile(QProcess::nullDevice());
  process.setStandardErrorFile(QProcess::nullDevice());
  if (!process.startDetached()) {
    LOG(WARNING) << absl::StrCat("Failed to start detached process: ",
      process.program().toStdString());
  }
}


QString Shell::shellPath(const QString& relative) const {
  return QDir(shell_root_).filePath(relative);
}


/**
 * @brief Returns an image URL for an icon of the current icon theme.
 *
 * @param icon (const QString&) Icon name, or an absolute file path.
 * @param fallback (const QJSValue&) Either a fallback icon name used when
 *        @p icon is not in the theme, or @c true to return an empty string
 *        in that case.
 * @return (QString) An @c image://icon/ URL, or empty.
 */

QString Shell::iconPath(const QString& icon, const QJSValue& fallback) const {
  if (icon.startsWith('/')) return QUrl::fromLocalFile(icon).toString();
  if (icon.startsWith(QLatin1String("file:")) ||
      icon.startsWith(QLatin1String("image:"))) {
    return icon;
  }

  const bool exists = !icon.isEmpty() && QIcon::hasThemeIcon(icon);
  if (!exists) {
    if (fallback.isBool() && fallback.toBool()) return QString();
    if (fallback.isString() && !fallback.toString().isEmpty()) {
      return QStringLiteral("image://icon/") + fallback.toString();
    }
  }
  return QStringLiteral("image://icon/") + icon;
}


QString Shell::env(const QString& name) const {
  return qEnvironmentVariable(name.toUtf8().constData());
}


bool Shell::hasThemeIcon(const QString& icon) const {
  return QIcon::hasThemeIcon(icon);
}


void Shell::reload(bool /*hard*/) {
  LOG(INFO) << absl::StrCat("Restarting the shell...");
  const QStringList args = QCoreApplication::arguments();
  QProcess::startDetached(QCoreApplication::applicationFilePath(),
    args.mid(1));
  QCoreApplication::quit();
}

}  // namespace runtime
}  // namespace panel
