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

#ifndef SRC_RUNTIME_SHELL_H_
#define SRC_RUNTIME_SHELL_H_

#include <QHash>
#include <QJSValue>
#include <QObject>
#include <QPointer>
#include <QScreen>
#include <QString>
#include <QVariant>

namespace panel {
namespace runtime {

/**
 * @brief QML-facing wrapper of a @c QScreen with flat geometry properties.
 *
 * @details There is exactly one wrapper per screen (see
 *          @c Shell::WrapperFor), so wrappers can be compared by identity.
 */
class ShellScreen : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString name READ Name NOTIFY Changed)
  Q_PROPERTY(QString model READ Model NOTIFY Changed)
  Q_PROPERTY(QString serialNumber READ SerialNumber NOTIFY Changed)
  Q_PROPERTY(int x READ X NOTIFY Changed)
  Q_PROPERTY(int y READ Y NOTIFY Changed)
  Q_PROPERTY(int width READ Width NOTIFY Changed)
  Q_PROPERTY(int height READ Height NOTIFY Changed)
  Q_PROPERTY(qreal devicePixelRatio READ DevicePixelRatio NOTIFY Changed)
  Q_PROPERTY(QScreen* screen READ GetScreen CONSTANT)

 public:
  explicit ShellScreen(QScreen* screen, QObject* parent = nullptr);

  QString Name() const;
  QString Model() const;
  QString SerialNumber() const;
  int X() const;
  int Y() const;
  int Width() const;
  int Height() const;
  qreal DevicePixelRatio() const;
  QScreen* GetScreen() const { return screen_; }

 signals:
  void Changed();

 private:
  QPointer<QScreen> screen_;
};


/**
 * @brief Process-wide helpers for the shell's QML code.
 *
 * @details Provides detached process launching, resolution of paths inside
 *          the shell's data directory, icon URLs, the clipboard, environment
 *          lookups and the list of screens.
 */
class Shell : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantList screens READ Screens NOTIFY ScreensChanged)
  Q_PROPERTY(QString clipboardText READ ClipboardText WRITE SetClipboardText
    NOTIFY ClipboardTextChanged)
  Q_PROPERTY(QString shellRoot READ ShellRoot CONSTANT)

 public:
  explicit Shell(QObject* parent = nullptr);

  static Shell* Instance();

  // Resolves the directory holding the shell's QML, assets and scripts.
  static QString ResolveShellRoot();

  QVariantList Screens();
  QString ClipboardText() const;
  void SetClipboardText(const QString& text);
  QString ShellRoot() const { return shell_root_; }

  // Returns the unique wrapper of @p screen (nullptr for nullptr).
  ShellScreen* WrapperFor(QScreen* screen);

  /**
   * @brief Starts a process that is not tracked by the shell.
   * @param command Either a list of strings (program and arguments) or an
   *        object with @c command, optional @c workingDirectory and optional
   *        @c environment keys.
   */
  Q_INVOKABLE void execDetached(const QJSValue& command);
  Q_INVOKABLE QString shellPath(const QString& relative) const;
  Q_INVOKABLE QString iconPath(const QString& icon,
    const QJSValue& fallback = QJSValue()) const;
  Q_INVOKABLE QString env(const QString& name) const;
  Q_INVOKABLE bool hasThemeIcon(const QString& icon) const;
  // Restarts the whole shell process.
  Q_INVOKABLE void reload(bool hard = true);

 signals:
  void ScreensChanged();
  void ClipboardTextChanged();

 private:
  QString shell_root_;
  QHash<QScreen*, ShellScreen*> wrappers_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_SHELL_H_
