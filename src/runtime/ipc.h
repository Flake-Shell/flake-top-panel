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

#ifndef SRC_RUNTIME_IPC_H_
#define SRC_RUNTIME_IPC_H_

#include <QList>
#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QString>
#include <QStringList>

namespace panel {
namespace runtime {

inline constexpr char kIpcService[] = "org.flakeshell.Shell";
inline constexpr char kIpcPath[] = "/org/flakeshell/Shell";
inline constexpr char kIpcInterface[] = "org.flakeshell.Shell";

class IpcHandler;
class GlobalShortcut;

/**
 * @brief D-Bus endpoint dispatching calls to QML @c IpcHandler functions and
 *        @c GlobalShortcut objects.
 */
class IpcServer : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.flakeshell.Shell")

 public:
  static IpcServer* Instance();

  void Register(IpcHandler* handler);
  void Unregister(IpcHandler* handler);
  void Register(GlobalShortcut* shortcut);
  void Unregister(GlobalShortcut* shortcut);

 public slots:  // NOLINT: exported over D-Bus.
  QString Call(const QString& target, const QString& function,
    const QStringList& args);
  bool Shortcut(const QString& name, const QString& action);
  QStringList List();

 private:
  explicit IpcServer(QObject* parent = nullptr);
  void EnsureExported();

  bool exported_ = false;
  QList<QPointer<IpcHandler>> handlers_;
  QList<QPointer<GlobalShortcut>> shortcuts_;
};


/**
 * @brief Exposes the QML functions declared inside it under @c target.
 */
class IpcHandler : public QObject, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)
  Q_PROPERTY(QString target READ Target WRITE SetTarget NOTIFY targetChanged)
  Q_PROPERTY(bool enabled READ Enabled WRITE SetEnabled NOTIFY enabledChanged)

 public:
  explicit IpcHandler(QObject* parent = nullptr) : QObject(parent) {}
  ~IpcHandler() override;

  void classBegin() override {}
  void componentComplete() override;

  QString Target() const { return target_; }
  void SetTarget(const QString& target);
  bool Enabled() const { return enabled_; }
  void SetEnabled(bool enabled);

 signals:
  void targetChanged();
  void enabledChanged();

 private:
  QString target_;
  bool enabled_ = true;
};


/**
 * @brief A named shortcut triggered through IPC
 *        (@c flake-top-panel @c ipc @c shortcut @c <name>) and, when it has
 *        a @c key, by the compositor through KGlobalAccel.
 */
class GlobalShortcut : public QObject, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)
  Q_PROPERTY(QString name READ Name WRITE SetName NOTIFY nameChanged)
  Q_PROPERTY(QString description MEMBER description_
    NOTIFY descriptionChanged)
  Q_PROPERTY(QString appid MEMBER appid_ NOTIFY appidChanged)
  /**
   * The key to ask the compositor for, such as "Meta+Shift+S" or a bare
   * "Meta" (Super pressed and released on its own). Read when the shortcut
   * is created; empty means IPC only.
   */
  Q_PROPERTY(QString key MEMBER key_ NOTIFY keyChanged)

 public:
  explicit GlobalShortcut(QObject* parent = nullptr) : QObject(parent) {}
  ~GlobalShortcut() override;

  void classBegin() override {}
  void componentComplete() override;

  QString Name() const { return name_; }
  void SetName(const QString& name);
  QString Description() const { return description_; }
  QString Key() const { return key_; }

 signals:
  void keyChanged();
  void nameChanged();
  void descriptionChanged();
  void appidChanged();
  void pressed();
  void released();

 private:
  QString name_;
  QString description_;
  QString appid_;
  QString key_;
};


/**
 * @brief Runs the @c ipc command line client.
 *
 * @param args (const QStringList&) Arguments after @c ipc.
 * @return (int) Process exit code.
 */
int RunIpcClient(const QStringList& args);

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_IPC_H_
