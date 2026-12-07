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

#include "src/runtime/workspace_manager.h"

#include <algorithm>

#include <wayland-client.h>

namespace panel {
namespace runtime {

namespace {

constexpr int kManagerVersion = 1;

}  // namespace


/* ---------- ExtWorkspace ---------- */


ExtWorkspace::ExtWorkspace(struct ::ext_workspace_handle_v1* handle)
    : QtWayland::ext_workspace_handle_v1(handle) {}


ExtWorkspace::~ExtWorkspace() {
  if (isInitialized()) destroy();
}


void ExtWorkspace::ext_workspace_handle_v1_name(const QString& name) {
  this->name = name;
}


void ExtWorkspace::ext_workspace_handle_v1_coordinates(
    wl_array* coordinates) {
  position = coordinates->size >= sizeof(uint32_t)
    ? static_cast<const uint32_t*>(coordinates->data)[0] : -1;
}


void ExtWorkspace::ext_workspace_handle_v1_state(uint32_t state) {
  active = (state & state_active) != 0;
  urgent = (state & state_urgent) != 0;
}


void ExtWorkspace::ext_workspace_handle_v1_removed() { removed = true; }


/* ---------- ExtWorkspaceGroup ---------- */


ExtWorkspaceGroup::ExtWorkspaceGroup(
    struct ::ext_workspace_group_handle_v1* handle)
    : QtWayland::ext_workspace_group_handle_v1(handle) {}


ExtWorkspaceGroup::~ExtWorkspaceGroup() {
  if (isInitialized()) destroy();
}


void ExtWorkspaceGroup::ext_workspace_group_handle_v1_removed() {
  removed = true;
}


/* ---------- ExtWorkspaceManager ---------- */


ExtWorkspaceManager::ExtWorkspaceManager()
    : QWaylandClientExtensionTemplate<ExtWorkspaceManager>(kManagerVersion) {
  initialize();
}


ExtWorkspaceManager::~ExtWorkspaceManager() {
  Reset();
  if (isInitialized()) stop();
}


void ExtWorkspaceManager::Reset() {
  const bool had = !workspaces_.empty();
  workspaces_.clear();
  groups_.clear();
  if (had) emit changed();
}


void ExtWorkspaceManager::ext_workspace_manager_v1_workspace_group(
    struct ::ext_workspace_group_handle_v1* group) {
  groups_.push_back(std::make_unique<ExtWorkspaceGroup>(group));
}


void ExtWorkspaceManager::ext_workspace_manager_v1_workspace(
    struct ::ext_workspace_handle_v1* workspace) {
  auto handle = std::make_unique<ExtWorkspace>(workspace);
  handle->serial = next_serial_++;
  workspaces_.push_back(std::move(handle));
}


/**
 * @brief Applies a batch of changes: drops removed handles and puts the
 *        workspaces back in order.
 */

void ExtWorkspaceManager::ext_workspace_manager_v1_done() {
  workspaces_.erase(std::remove_if(workspaces_.begin(), workspaces_.end(),
    [](const auto& w) { return w->removed; }), workspaces_.end());
  groups_.erase(std::remove_if(groups_.begin(), groups_.end(),
    [](const auto& g) { return g->removed; }), groups_.end());
  std::stable_sort(workspaces_.begin(), workspaces_.end(),
    [](const auto& a, const auto& b) {
      // Workspaces with coordinates first, by them; then in announce order.
      if ((a->position < 0) != (b->position < 0)) return b->position < 0;
      if (a->position != b->position) return a->position < b->position;
      return a->serial < b->serial;
    });
  emit changed();
}


void ExtWorkspaceManager::ext_workspace_manager_v1_finished() {
  // The compositor sends nothing more; the handles are still to destroy.
  Reset();
}


/* ---------- WorkspaceManager ---------- */


WorkspaceManager::WorkspaceManager(QObject* parent)
    : QObject(parent), manager_(std::make_unique<ExtWorkspaceManager>()) {
  connect(manager_.get(), &QWaylandClientExtension::activeChanged, this,
    [this]() {
      if (!manager_->isActive()) manager_->Reset();
      emit availableChanged();
    });
  connect(manager_.get(), &ExtWorkspaceManager::changed, this,
    &WorkspaceManager::workspacesChanged);
}


WorkspaceManager::~WorkspaceManager() = default;


bool WorkspaceManager::Available() const { return manager_->isActive(); }


int WorkspaceManager::Count() const {
  return static_cast<int>(manager_->Workspaces().size());
}


int WorkspaceManager::Active() const {
  const auto& workspaces = manager_->Workspaces();
  for (size_t i = 0; i < workspaces.size(); ++i) {
    if (workspaces[i]->active) return static_cast<int>(i) + 1;
  }
  return 0;
}


QStringList WorkspaceManager::Names() const {
  QStringList names;
  for (const auto& workspace : manager_->Workspaces()) {
    names << workspace->name;
  }
  return names;
}


QList<int> WorkspaceManager::Urgent() const {
  QList<int> urgent;
  const auto& workspaces = manager_->Workspaces();
  for (size_t i = 0; i < workspaces.size(); ++i) {
    if (workspaces[i]->urgent) urgent << static_cast<int>(i) + 1;
  }
  return urgent;
}


void WorkspaceManager::activate(int number) {
  const auto& workspaces = manager_->Workspaces();
  if (!manager_->isActive() || number < 1 ||
      number > static_cast<int>(workspaces.size())) {
    return;
  }
  workspaces[number - 1]->activate();
  manager_->commit();
}

}  // namespace runtime
}  // namespace panel
