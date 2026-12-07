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

#include "src/runtime/hyprland.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QScreen>
#include <QTimer>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

#include "src/info_server/current_window/current_window_provider.h"
#include "src/info_server/current_window/current_window_provider_factory.h"
#include "src/runtime/shell.h"

namespace panel {
namespace runtime {

namespace {
Hyprland* g_hyprland = nullptr;
}  // namespace


/* ---------- HyprlandWorkspace ---------- */

bool HyprlandWorkspace::Active() const {
  return monitor_ && monitor_->ActiveWorkspace() == this;
}

bool HyprlandWorkspace::Focused() const {
  return Active() && monitor_->Focused();
}

void HyprlandWorkspace::Update(const QJsonObject& json,
    HyprlandMonitor* monitor) {
  id_ = json.value("id").toInt();
  name_ = json.value("name").toString();
  monitor_ = monitor;
  ipc_ = json.toVariantMap();
  emit changed();
}

void HyprlandWorkspace::SetIdentity(int id, const QString& name) {
  id_ = id;
  name_ = name;
  emit changed();
}

void HyprlandWorkspace::activate() {
  if (g_hyprland != nullptr) {
    g_hyprland->dispatch(QStringLiteral("workspace %1").arg(id_));
  }
}


/* ---------- HyprlandMonitor ---------- */

void HyprlandMonitor::Update(const QJsonObject& json,
    HyprlandWorkspace* active) {
  id_ = json.value("id").toInt();
  name_ = json.value("name").toString();
  focused_ = json.value("focused").toBool();
  scale_ = json.value("scale").toDouble(1.0);
  active_workspace_ = active;
  ipc_ = json.toVariantMap();
  emit changed();
}

void HyprlandMonitor::SetIdentity(int id, const QString& name,
    HyprlandWorkspace* active) {
  id_ = id;
  name_ = name;
  active_workspace_ = active;
  emit changed();
}

void HyprlandMonitor::SetFocused(bool focused) {
  if (focused_ == focused) return;
  focused_ = focused;
  emit changed();
}


/* ---------- Hyprland ---------- */

Hyprland::Hyprland(QObject* parent)
    : QObject(parent),
      workspaces_(new ObjectListModel(this)),
      monitors_(new ObjectListModel(this)) {
  g_hyprland = this;
  const QString signature = qEnvironmentVariable(
    "HYPRLAND_INSTANCE_SIGNATURE");
  if (!signature.isEmpty()) {
    QString runtime_dir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    socket_dir_ = runtime_dir + "/hypr/" + signature;
    if (!QFileInfo::exists(socket_dir_ + "/.socket.sock")) {
      socket_dir_ = "/tmp/hypr/" + signature;
    }
    available_ = QFileInfo::exists(socket_dir_ + "/.socket.sock");
  }

  if (!available_) {
    LOG(INFO) << absl::StrCat("Hyprland not detected, workspaces are ",
      "emulated.");
    BuildFallback();
    connect(qApp, &QGuiApplication::screenAdded, this,
      &Hyprland::BuildFallback);
    connect(qApp, &QGuiApplication::screenRemoved, this,
      &Hyprland::BuildFallback);
    return;
  }

  LOG(INFO) << absl::StrCat("Hyprland IPC at ", socket_dir_.toStdString());
  ConnectEvents();
  refreshMonitors();
  refreshWorkspaces();
}

Hyprland* Hyprland::Instance() {
  return g_hyprland;
}

HyprlandWorkspace* Hyprland::FocusedWorkspace() const {
  return focused_monitor_ ? focused_monitor_->ActiveWorkspace() : nullptr;
}

void Hyprland::BuildFallback() {
  const QList<QScreen*> screens = QGuiApplication::screens();
  HyprlandWorkspace* workspace = WorkspaceById(1, true);
  QList<QObject*> monitors;
  int id = 0;
  for (QScreen* screen : screens) {
    HyprlandMonitor* monitor = MonitorByName(screen->name());
    if (monitor == nullptr) monitor = new HyprlandMonitor(this);
    monitor->SetIdentity(id++, screen->name(), workspace);
    monitor->SetFocused(screen == QGuiApplication::primaryScreen());
    monitors.append(monitor);
    if (monitor->Focused()) focused_monitor_ = monitor;
  }
  monitors_->Set(monitors);
  if (focused_monitor_ == nullptr && !monitors.isEmpty()) {
    focused_monitor_ = static_cast<HyprlandMonitor*>(monitors.first());
  }
  workspace->Update(QJsonObject{{"id", 1}, {"name", "1"}}, focused_monitor_);
  emit focusedMonitorChanged();
  emit focusedWorkspaceChanged();
}

void Hyprland::ConnectEvents() {
  events_ = new QLocalSocket(this);
  connect(events_, &QLocalSocket::readyRead, this, [this]() {
    event_buffer_.append(events_->readAll());
    qsizetype index;
    while ((index = event_buffer_.indexOf('\n')) != -1) {
      const QByteArray line = event_buffer_.left(index);
      event_buffer_.remove(0, index + 1);
      OnEvent(line);
    }
  });
  connect(events_, &QLocalSocket::disconnected, this, [this]() {
    QTimer::singleShot(1000, this, [this]() {
      events_->connectToServer(socket_dir_ + "/.socket2.sock");
    });
  });
  events_->connectToServer(socket_dir_ + "/.socket2.sock");
}

void Hyprland::OnEvent(const QByteArray& line) {
  const qsizetype sep = line.indexOf(">>");
  if (sep < 0) return;
  const QString name = QString::fromUtf8(line.left(sep));
  const QString data = QString::fromUtf8(line.mid(sep + 2));

  emit rawEvent(QVariantMap{{"name", name}, {"data", data}});

  if (name == QLatin1String("activewindow")) {
    const qsizetype comma = data.indexOf(',');
    emit activeWindowEvent(data.left(comma), comma < 0 ? QString()
      : data.mid(comma + 1));
  } else if (name == QLatin1String("activewindowv2")) {
    emit activeWindowAddressEvent(data);
  }

  static const QStringList kWorkspaceEvents = {
    "workspace", "workspacev2", "focusedmon", "focusedmonv2",
    "createworkspace", "createworkspacev2", "destroyworkspace",
    "destroyworkspacev2", "moveworkspace", "moveworkspacev2",
    "renameworkspace", "activespecial", "activespecialv2", "monitoradded",
    "monitoraddedv2", "monitorremoved", "monitorremovedv2",
  };
  if (kWorkspaceEvents.contains(name)) {
    refreshMonitors();
    refreshWorkspaces();
  }
}

void Hyprland::Request(const QString& request,
    std::function<void(const QByteArray&)> callback) {
  if (!available_) return;
  auto* socket = new QLocalSocket(this);
  auto buffer = std::make_shared<QByteArray>();
  connect(socket, &QLocalSocket::connected, socket, [socket, request]() {
    socket->write(request.toUtf8());
  });
  connect(socket, &QLocalSocket::readyRead, socket, [socket, buffer]() {
    buffer->append(socket->readAll());
  });
  connect(socket, &QLocalSocket::disconnected, socket,
    [socket, buffer, callback]() {
      buffer->append(socket->readAll());
      if (callback) callback(*buffer);
      socket->deleteLater();
    });
  connect(socket, &QLocalSocket::errorOccurred, socket,
    [socket](QLocalSocket::LocalSocketError error) {
      if (error != QLocalSocket::PeerClosedError) socket->deleteLater();
    });
  socket->connectToServer(socket_dir_ + "/.socket.sock");
}

void Hyprland::dispatch(const QString& request) {
  Request(QStringLiteral("dispatch ") + request, nullptr);
}

void Hyprland::refreshMonitors() {
  Request(QStringLiteral("j/monitors"), [this](const QByteArray& data) {
    ApplyMonitors(QJsonDocument::fromJson(data).array());
  });
}

void Hyprland::refreshWorkspaces() {
  Request(QStringLiteral("j/workspaces"), [this](const QByteArray& data) {
    ApplyWorkspaces(QJsonDocument::fromJson(data).array());
  });
}

HyprlandWorkspace* Hyprland::WorkspaceById(int id, bool create) {
  for (QObject* object : workspaces_->Values()) {
    auto* ws = static_cast<HyprlandWorkspace*>(object);
    if (ws->Id() == id) return ws;
  }
  if (!create) return nullptr;
  auto* ws = new HyprlandWorkspace(this);
  ws->SetIdentity(id, QString::number(id));
  workspaces_->Append(ws);
  return ws;
}

HyprlandMonitor* Hyprland::MonitorByName(const QString& name) {
  for (QObject* object : monitors_->Values()) {
    auto* monitor = static_cast<HyprlandMonitor*>(object);
    if (monitor->Name() == name) return monitor;
  }
  return nullptr;
}

void Hyprland::ApplyMonitors(const QJsonArray& monitors) {
  last_monitors_ = monitors;
  QList<QObject*> list;
  HyprlandMonitor* focused = nullptr;
  for (const QJsonValue& value : monitors) {
    const QJsonObject json = value.toObject();
    HyprlandMonitor* monitor = MonitorByName(json.value("name").toString());
    if (monitor == nullptr) monitor = new HyprlandMonitor(this);
    const int ws_id = json.value("activeWorkspace").toObject()
      .value("id").toInt();
    monitor->Update(json, WorkspaceById(ws_id, true));
    if (monitor->Focused()) focused = monitor;
    list.append(monitor);
  }
  monitors_->Set(list);
  if (focused != nullptr && focused != focused_monitor_) {
    focused_monitor_ = focused;
    emit focusedMonitorChanged();
  }
  emit focusedWorkspaceChanged();
}

void Hyprland::ApplyWorkspaces(const QJsonArray& workspaces) {
  QList<QObject*> list;
  for (const QJsonValue& value : workspaces) {
    const QJsonObject json = value.toObject();
    HyprlandWorkspace* ws = WorkspaceById(json.value("id").toInt(), true);
    ws->Update(json, MonitorByName(json.value("monitor").toString()));
    list.append(ws);
  }
  // Keep the active workspaces of monitors alive even when Hyprland has not
  // listed them yet.
  for (QObject* object : monitors_->Values()) {
    auto* monitor = static_cast<HyprlandMonitor*>(object);
    if (monitor->ActiveWorkspace() != nullptr &&
        !list.contains(monitor->ActiveWorkspace())) {
      list.append(monitor->ActiveWorkspace());
    }
  }
  std::sort(list.begin(), list.end(), [](QObject* a, QObject* b) {
    return static_cast<HyprlandWorkspace*>(a)->Id() <
      static_cast<HyprlandWorkspace*>(b)->Id();
  });
  const QList<QObject*> previous = workspaces_->Values();
  workspaces_->Set(list);
  for (QObject* object : previous) {
    if (!list.contains(object)) object->deleteLater();
  }
  emit focusedWorkspaceChanged();
}

HyprlandMonitor* Hyprland::monitorFor(QObject* screen) {
  QString name;
  if (auto* wrapper = qobject_cast<ShellScreen*>(screen)) {
    name = wrapper->Name();
  } else if (auto* qscreen = qobject_cast<QScreen*>(screen)) {
    name = qscreen->name();
  }
  HyprlandMonitor* monitor = MonitorByName(name);
  return monitor != nullptr ? monitor : focused_monitor_.data();
}


/* ---------- Toplevel ---------- */

Toplevel::Toplevel(QObject* parent)
    : QObject(parent), hyprland_(new HyprlandToplevelInfo(this)) {}

void Toplevel::Set(const QString& app_id, const QString& title,
    bool activated) {
  if (app_id_ == app_id && title_ == title && activated_ == activated) return;
  app_id_ = app_id;
  title_ = title;
  activated_ = activated;
  emit changed();
}


/* ---------- ToplevelManager ---------- */

ToplevelManager::ToplevelManager(QObject* parent)
    : QObject(parent),
      active_(new Toplevel(this)),
      toplevels_(new ObjectListModel(this)) {
  Hyprland* hyprland = Hyprland::Instance();
  if (hyprland != nullptr && hyprland->Available()) {
    connect(hyprland, &Hyprland::activeWindowEvent, this,
      [this](const QString& klass, const QString& title) {
        active_->Set(klass, title, !klass.isEmpty() || !title.isEmpty());
        emit activeToplevelChanged();
      });
    connect(hyprland, &Hyprland::activeWindowAddressEvent, this,
      [this](const QString& address) {
        active_->HyprlandInfo()->SetAddress(address);
      });
    hyprland->Request(QStringLiteral("j/activewindow"),
      [this](const QByteArray& data) {
        const QJsonObject json = QJsonDocument::fromJson(data).object();
        active_->HyprlandInfo()->SetAddress(json.value("address").toString()
          .remove(QStringLiteral("0x")));
        active_->Set(json.value("class").toString(),
          json.value("title").toString(), !json.isEmpty());
      });
    return;
  }

  provider_ = backend::InitCurrentWindowInfoServer(this);
  if (provider_) {
    connect(provider_.get(), &backend::CurrentWindowProvider::
      CurrentWindowChanged, this, &ToplevelManager::UpdateFromProvider);
    UpdateFromProvider();
  }
}

ToplevelManager::~ToplevelManager() = default;

Toplevel* ToplevelManager::ActiveToplevel() const {
  return active_;
}

void ToplevelManager::UpdateFromProvider() {
  if (!provider_) return;
  const QString app_id = provider_->GetPackageName();
  const QString title = provider_->GetApplicationName();
  active_->Set(app_id, title, !app_id.isEmpty() || !title.isEmpty());
  emit activeToplevelChanged();
}

}  // namespace runtime
}  // namespace panel
