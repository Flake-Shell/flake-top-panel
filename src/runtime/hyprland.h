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

#ifndef SRC_RUNTIME_HYPRLAND_H_
#define SRC_RUNTIME_HYPRLAND_H_

#include <functional>
#include <memory>

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QPointer>
#include <QVariantMap>

#include "src/runtime/models.h"

namespace panel {
namespace backend {
class CurrentWindowProvider;
}  // namespace backend

namespace runtime {

class HyprlandMonitor;

class HyprlandWorkspace : public QObject {
  Q_OBJECT
  Q_PROPERTY(int id READ Id NOTIFY changed)
  Q_PROPERTY(QString name READ Name NOTIFY changed)
  Q_PROPERTY(panel::runtime::HyprlandMonitor* monitor READ Monitor
    NOTIFY changed)
  Q_PROPERTY(bool active READ Active NOTIFY changed)
  Q_PROPERTY(bool focused READ Focused NOTIFY changed)
  Q_PROPERTY(QVariantMap lastIpcObject READ LastIpcObject NOTIFY changed)

 public:
  explicit HyprlandWorkspace(QObject* parent = nullptr) : QObject(parent) {}

  int Id() const { return id_; }
  QString Name() const { return name_; }
  HyprlandMonitor* Monitor() const { return monitor_; }
  bool Active() const;
  bool Focused() const;
  QVariantMap LastIpcObject() const { return ipc_; }

  void Update(const QJsonObject& json, HyprlandMonitor* monitor);
  void SetIdentity(int id, const QString& name);

  Q_INVOKABLE void activate();

 signals:
  void changed();

 private:
  int id_ = 1;
  QString name_ = QStringLiteral("1");
  QPointer<HyprlandMonitor> monitor_;
  QVariantMap ipc_;
};


class HyprlandMonitor : public QObject {
  Q_OBJECT
  Q_PROPERTY(int id READ Id NOTIFY changed)
  Q_PROPERTY(QString name READ Name NOTIFY changed)
  Q_PROPERTY(panel::runtime::HyprlandWorkspace* activeWorkspace
    READ ActiveWorkspace NOTIFY changed)
  Q_PROPERTY(bool focused READ Focused NOTIFY changed)
  Q_PROPERTY(qreal scale READ Scale NOTIFY changed)
  Q_PROPERTY(QVariantMap lastIpcObject READ LastIpcObject NOTIFY changed)

 public:
  explicit HyprlandMonitor(QObject* parent = nullptr) : QObject(parent) {}

  int Id() const { return id_; }
  QString Name() const { return name_; }
  HyprlandWorkspace* ActiveWorkspace() const { return active_workspace_; }
  bool Focused() const { return focused_; }
  qreal Scale() const { return scale_; }
  QVariantMap LastIpcObject() const { return ipc_; }

  void Update(const QJsonObject& json, HyprlandWorkspace* active);
  void SetIdentity(int id, const QString& name, HyprlandWorkspace* active);
  void SetFocused(bool focused);

 signals:
  void changed();

 private:
  int id_ = 0;
  QString name_;
  QPointer<HyprlandWorkspace> active_workspace_;
  bool focused_ = false;
  qreal scale_ = 1.0;
  QVariantMap ipc_;
};


/**
 * @brief Hyprland IPC client. On other compositors it exposes one monitor
 *        per screen, each with a single workspace, so that bindings stay
 *        valid.
 */
class Hyprland : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool available READ Available CONSTANT)
  Q_PROPERTY(panel::runtime::ObjectListModel* workspaces READ Workspaces
    CONSTANT)
  Q_PROPERTY(panel::runtime::ObjectListModel* monitors READ Monitors CONSTANT)
  Q_PROPERTY(panel::runtime::HyprlandMonitor* focusedMonitor
    READ FocusedMonitor NOTIFY focusedMonitorChanged)
  Q_PROPERTY(panel::runtime::HyprlandWorkspace* focusedWorkspace
    READ FocusedWorkspace NOTIFY focusedWorkspaceChanged)

 public:
  explicit Hyprland(QObject* parent = nullptr);
  static Hyprland* Instance();

  bool Available() const { return available_; }
  ObjectListModel* Workspaces() const { return workspaces_; }
  ObjectListModel* Monitors() const { return monitors_; }
  HyprlandMonitor* FocusedMonitor() const { return focused_monitor_; }
  HyprlandWorkspace* FocusedWorkspace() const;

  Q_INVOKABLE void dispatch(const QString& request);
  Q_INVOKABLE panel::runtime::HyprlandMonitor* monitorFor(QObject* screen);
  Q_INVOKABLE void refreshWorkspaces();
  Q_INVOKABLE void refreshMonitors();

  // Sends a raw request to the request socket.
  void Request(const QString& request,
    std::function<void(const QByteArray&)> callback);

 signals:
  void focusedMonitorChanged();
  void focusedWorkspaceChanged();
  void rawEvent(const QVariantMap& event);
  void activeWindowEvent(const QString& klass, const QString& title);
  void activeWindowAddressEvent(const QString& address);

 private:
  void ConnectEvents();
  void OnEvent(const QByteArray& line);
  void ApplyMonitors(const QJsonArray& monitors);
  void ApplyWorkspaces(const QJsonArray& workspaces);
  void BuildFallback();
  HyprlandWorkspace* WorkspaceById(int id, bool create);
  HyprlandMonitor* MonitorByName(const QString& name);

  bool available_ = false;
  QString socket_dir_;
  QLocalSocket* events_ = nullptr;
  QByteArray event_buffer_;
  ObjectListModel* workspaces_;
  ObjectListModel* monitors_;
  QPointer<HyprlandMonitor> focused_monitor_;
  QJsonArray last_monitors_;
};


class HyprlandToplevelInfo : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString address READ Address NOTIFY changed)

 public:
  explicit HyprlandToplevelInfo(QObject* parent = nullptr) : QObject(parent) {}

  QString Address() const { return address_; }
  void SetAddress(const QString& address) {
    if (address_ == address) return;
    address_ = address;
    emit changed();
  }

 signals:
  void changed();

 private:
  QString address_;
};


/**
 * @brief The active toplevel window.
 */
class Toplevel : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString appId READ AppId NOTIFY changed)
  Q_PROPERTY(QString title READ Title NOTIFY changed)
  Q_PROPERTY(bool activated READ Activated NOTIFY changed)
  Q_PROPERTY(panel::runtime::HyprlandToplevelInfo* HyprlandToplevel
    READ HyprlandInfo CONSTANT)

 public:
  explicit Toplevel(QObject* parent = nullptr);

  QString AppId() const { return app_id_; }
  QString Title() const { return title_; }
  bool Activated() const { return activated_; }
  HyprlandToplevelInfo* HyprlandInfo() const { return hyprland_; }

  void Set(const QString& app_id, const QString& title, bool activated);

 signals:
  void changed();

 private:
  QString app_id_;
  QString title_;
  bool activated_ = false;
  HyprlandToplevelInfo* hyprland_;
};


class ToplevelManager : public QObject {
  Q_OBJECT
  Q_PROPERTY(panel::runtime::Toplevel* activeToplevel READ ActiveToplevel
    NOTIFY activeToplevelChanged)
  Q_PROPERTY(panel::runtime::ObjectListModel* toplevels READ Toplevels
    CONSTANT)

 public:
  explicit ToplevelManager(QObject* parent = nullptr);
  ~ToplevelManager() override;

  Toplevel* ActiveToplevel() const;
  ObjectListModel* Toplevels() const { return toplevels_; }

 signals:
  void activeToplevelChanged();

 private:
  void UpdateFromProvider();

  Toplevel* active_;
  ObjectListModel* toplevels_;
  std::unique_ptr<backend::CurrentWindowProvider> provider_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_HYPRLAND_H_
