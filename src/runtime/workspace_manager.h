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

#ifndef SRC_RUNTIME_WORKSPACE_MANAGER_H_
#define SRC_RUNTIME_WORKSPACE_MANAGER_H_

#include <memory>
#include <vector>

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtWaylandClient/QWaylandClientExtension>

#include "qwayland-ext-workspace-v1.h"

namespace panel {
namespace runtime {

/** One ext_workspace_handle_v1; its pending state applies on @c done. */
class ExtWorkspace : public QtWayland::ext_workspace_handle_v1 {
 public:
  explicit ExtWorkspace(struct ::ext_workspace_handle_v1* handle);
  ~ExtWorkspace() override;

  QString name;
  // The first coordinate, or -1 when the compositor sent none.
  qint64 position = -1;
  bool active = false;
  bool urgent = false;
  bool removed = false;
  // When it was announced, to order workspaces without coordinates.
  quint64 serial = 0;

 protected:
  void ext_workspace_handle_v1_name(const QString& name) override;
  void ext_workspace_handle_v1_coordinates(wl_array* coordinates) override;
  void ext_workspace_handle_v1_state(uint32_t state) override;
  void ext_workspace_handle_v1_removed() override;
};


/** One ext_workspace_group_handle_v1, kept only to destroy it. */
class ExtWorkspaceGroup : public QtWayland::ext_workspace_group_handle_v1 {
 public:
  explicit ExtWorkspaceGroup(struct ::ext_workspace_group_handle_v1* handle);
  ~ExtWorkspaceGroup() override;

  bool removed = false;

 protected:
  void ext_workspace_group_handle_v1_removed() override;
};


class ExtWorkspaceManager
    : public QWaylandClientExtensionTemplate<ExtWorkspaceManager>,
      public QtWayland::ext_workspace_manager_v1 {
  Q_OBJECT

 public:
  ExtWorkspaceManager();
  ~ExtWorkspaceManager() override;

  /** The workspaces in the compositor's order. */
  const std::vector<std::unique_ptr<ExtWorkspace>>& Workspaces() const {
    return workspaces_;
  }
  /** Forgets every handle, as when the global goes away. */
  void Reset();

 signals:
  void changed();

 protected:
  void ext_workspace_manager_v1_workspace_group(
    struct ::ext_workspace_group_handle_v1* group) override;
  void ext_workspace_manager_v1_workspace(
    struct ::ext_workspace_handle_v1* workspace) override;
  void ext_workspace_manager_v1_done() override;
  void ext_workspace_manager_v1_finished() override;

 private:
  std::vector<std::unique_ptr<ExtWorkspace>> workspaces_;
  std::vector<std::unique_ptr<ExtWorkspaceGroup>> groups_;
  quint64 next_serial_ = 0;
};


/**
 * @brief The compositor's workspaces, for the @c WorkspaceManager QML
 *        singleton (the bar's workspace indicator outside Hyprland).
 *
 * @details Follows ext_workspace_manager_v1, which wlroots compositors such
 *          as FlakeWM offer. Workspaces are numbered from 1 in the
 *          compositor's order; every group is merged into that one list,
 *          since FlakeWM shares its workspaces between all outputs.
 */
class WorkspaceManager : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool available READ Available NOTIFY availableChanged)
  Q_PROPERTY(int count READ Count NOTIFY workspacesChanged)
  Q_PROPERTY(int active READ Active NOTIFY workspacesChanged)
  Q_PROPERTY(QStringList names READ Names NOTIFY workspacesChanged)
  Q_PROPERTY(QList<int> urgent READ Urgent NOTIFY workspacesChanged)

 public:
  explicit WorkspaceManager(QObject* parent = nullptr);
  ~WorkspaceManager() override;

  bool Available() const;
  int Count() const;
  /** The active workspace's number, or 0 when none is. */
  int Active() const;
  QStringList Names() const;
  /** The numbers of the workspaces asking for attention. */
  QList<int> Urgent() const;

  /** Switches to workspace @p number (from 1); others are ignored. */
  Q_INVOKABLE void activate(int number);

 signals:
  void availableChanged();
  void workspacesChanged();

 private:
  std::unique_ptr<ExtWorkspaceManager> manager_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_WORKSPACE_MANAGER_H_
