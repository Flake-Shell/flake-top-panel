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

#include "src/runtime/task_manager.h"

#include <QGuiApplication>
#include <wayland-client.h>

namespace panel {
namespace runtime {

namespace {

constexpr int kManagerVersion = 3;

wl_seat* Seat() {
  auto* app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
  return app != nullptr ? app->seat() : nullptr;
}

}  // namespace


/* ---------- ForeignToplevel ---------- */


ForeignToplevel::ForeignToplevel(
    struct ::zwlr_foreign_toplevel_handle_v1* handle, QObject* parent)
    : QObject(parent), QtWayland::zwlr_foreign_toplevel_handle_v1(handle) {}


ForeignToplevel::~ForeignToplevel() {
  if (isInitialized()) destroy();
}


void ForeignToplevel::activate() {
  wl_seat* seat = Seat();
  if (!isInitialized() || seat == nullptr) return;
  if (Minimized()) unset_minimized();
  QtWayland::zwlr_foreign_toplevel_handle_v1::activate(seat);
}


void ForeignToplevel::close() {
  if (isInitialized()) QtWayland::zwlr_foreign_toplevel_handle_v1::close();
}


void ForeignToplevel::setMinimized(bool minimized) {
  if (!isInitialized()) return;
  if (minimized) {
    set_minimized();
  } else {
    unset_minimized();
  }
}


void ForeignToplevel::zwlr_foreign_toplevel_handle_v1_title(
    const QString& title) {
  pending_title_ = title;
}


void ForeignToplevel::zwlr_foreign_toplevel_handle_v1_app_id(
    const QString& app_id) {
  pending_app_id_ = app_id;
}


void ForeignToplevel::zwlr_foreign_toplevel_handle_v1_state(wl_array* state) {
  pending_state_ = 0;
  const auto* entries = static_cast<const uint32_t*>(state->data);
  for (size_t i = 0; i < state->size / sizeof(uint32_t); ++i) {
    switch (entries[i]) {
      case state_maximized: pending_state_ |= kMaximized; break;
      case state_minimized: pending_state_ |= kMinimized; break;
      case state_activated: pending_state_ |= kActivated; break;
      case state_fullscreen: pending_state_ |= kFullscreen; break;
      default: break;
    }
  }
}


void ForeignToplevel::zwlr_foreign_toplevel_handle_v1_done() {
  const bool changed = app_id_ != pending_app_id_ ||
    title_ != pending_title_ || state_ != pending_state_;
  app_id_ = pending_app_id_;
  title_ = pending_title_;
  state_ = pending_state_;
  if (!ready_) {
    ready_ = true;
    emit ready();
  } else if (changed) {
    emit this->changed();
  }
}


void ForeignToplevel::zwlr_foreign_toplevel_handle_v1_closed() {
  destroy();
  emit closed();
  deleteLater();
}


/* ---------- ForeignToplevelManager ---------- */


ForeignToplevelManager::ForeignToplevelManager()
    : QWaylandClientExtensionTemplate<ForeignToplevelManager>(
        kManagerVersion) {
  initialize();
}


ForeignToplevelManager::~ForeignToplevelManager() {
  if (isInitialized()) stop();
}


void ForeignToplevelManager::zwlr_foreign_toplevel_manager_v1_toplevel(
    struct ::zwlr_foreign_toplevel_handle_v1* toplevel) {
  emit this->toplevel(new ForeignToplevel(toplevel));
}


/* ---------- TaskManager ---------- */


TaskManager::TaskManager(QObject* parent)
    : QObject(parent), manager_(std::make_unique<ForeignToplevelManager>()),
      toplevels_(new ObjectListModel(this)) {
  connect(manager_.get(), &ForeignToplevelManager::toplevel, this,
    &TaskManager::Add);
  connect(manager_.get(), &QWaylandClientExtension::activeChanged, this,
    [this]() {
      if (!manager_->isActive()) {
        // The windows went with the global.
        const QList<QObject*> toplevels = toplevels_->Values();
        toplevels_->Set({});
        qDeleteAll(toplevels);
        UpdateActive();
      }
      emit availableChanged();
    });
}


TaskManager::~TaskManager() {
  const QList<QObject*> toplevels = toplevels_->Values();
  toplevels_->Set({});
  qDeleteAll(toplevels);
}


bool TaskManager::Available() const { return manager_->isActive(); }


void TaskManager::Add(ForeignToplevel* toplevel) {
  toplevel->setParent(this);
  // Listed once it has something to show.
  connect(toplevel, &ForeignToplevel::ready, this, [this, toplevel]() {
    toplevels_->Append(toplevel);
    UpdateActive();
  });
  connect(toplevel, &ForeignToplevel::changed, this,
    &TaskManager::UpdateActive);
  connect(toplevel, &ForeignToplevel::closed, this, [this, toplevel]() {
    toplevels_->Remove(toplevel);
    UpdateActive();
  });
}


void TaskManager::UpdateActive() {
  ForeignToplevel* active = nullptr;
  for (QObject* object : toplevels_->Values()) {
    auto* toplevel = static_cast<ForeignToplevel*>(object);
    if (toplevel->Activated()) {
      active = toplevel;
      break;
    }
  }
  if (active_ == active) return;
  active_ = active;
  emit activeToplevelChanged();
}

}  // namespace runtime
}  // namespace panel
