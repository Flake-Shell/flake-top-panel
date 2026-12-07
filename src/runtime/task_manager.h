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

#ifndef SRC_RUNTIME_TASK_MANAGER_H_
#define SRC_RUNTIME_TASK_MANAGER_H_

#include <memory>

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtWaylandClient/QWaylandClientExtension>

#include "qwayland-wlr-foreign-toplevel-management-unstable-v1.h"
#include "src/runtime/models.h"

namespace panel {
namespace runtime {

/**
 * @brief One window, from a zwlr_foreign_toplevel_handle_v1.
 *
 * @details Its properties change together, on the handle's @c done event.
 */
class ForeignToplevel : public QObject,
    public QtWayland::zwlr_foreign_toplevel_handle_v1 {
  Q_OBJECT
  Q_PROPERTY(QString appId READ AppId NOTIFY changed)
  Q_PROPERTY(QString title READ Title NOTIFY changed)
  Q_PROPERTY(bool activated READ Activated NOTIFY changed)
  Q_PROPERTY(bool minimized READ Minimized NOTIFY changed)
  Q_PROPERTY(bool maximized READ Maximized NOTIFY changed)
  Q_PROPERTY(bool fullscreen READ Fullscreen NOTIFY changed)

 public:
  explicit ForeignToplevel(struct ::zwlr_foreign_toplevel_handle_v1* handle,
    QObject* parent = nullptr);
  ~ForeignToplevel() override;

  QString AppId() const { return app_id_; }
  QString Title() const { return title_; }
  bool Activated() const { return state_ & kActivated; }
  bool Minimized() const { return state_ & kMinimized; }
  bool Maximized() const { return state_ & kMaximized; }
  bool Fullscreen() const { return state_ & kFullscreen; }
  /** Whether the compositor has sent its first @c done. */
  bool Ready() const { return ready_; }

  /** Raises and focuses the window, restoring it when minimized. */
  Q_INVOKABLE void activate();
  /** Asks the window to close. */
  Q_INVOKABLE void close();
  Q_INVOKABLE void setMinimized(bool minimized);

 signals:
  void changed();
  /** The first @c done: the window has an app id and a title to show. */
  void ready();
  /** The window is gone; the object is deleted later. */
  void closed();

 protected:
  void zwlr_foreign_toplevel_handle_v1_title(const QString& title) override;
  void zwlr_foreign_toplevel_handle_v1_app_id(const QString& app_id) override;
  void zwlr_foreign_toplevel_handle_v1_state(wl_array* state) override;
  void zwlr_foreign_toplevel_handle_v1_done() override;
  void zwlr_foreign_toplevel_handle_v1_closed() override;

 private:
  enum : unsigned {
    kMaximized = 1 << 0,
    kMinimized = 1 << 1,
    kActivated = 1 << 2,
    kFullscreen = 1 << 3,
  };

  QString app_id_, title_;
  unsigned state_ = 0;
  QString pending_app_id_, pending_title_;
  unsigned pending_state_ = 0;
  bool ready_ = false;
};


class ForeignToplevelManager
    : public QWaylandClientExtensionTemplate<ForeignToplevelManager>,
      public QtWayland::zwlr_foreign_toplevel_manager_v1 {
  Q_OBJECT

 public:
  ForeignToplevelManager();
  ~ForeignToplevelManager() override;

 signals:
  void toplevel(panel::runtime::ForeignToplevel* toplevel);

 protected:
  void zwlr_foreign_toplevel_manager_v1_toplevel(
    struct ::zwlr_foreign_toplevel_handle_v1* toplevel) override;
};


/**
 * @brief The open windows, for the @c TaskManager QML singleton (the bar's
 *        app indicator).
 *
 * @details Follows wlr-foreign-toplevel-management, which wlroots compositors
 *          such as FlakeWM, and Hyprland, offer. @c toplevels lists the
 *          windows in the order they opened.
 */
class TaskManager : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool available READ Available NOTIFY availableChanged)
  Q_PROPERTY(panel::runtime::ObjectListModel* toplevels READ Toplevels
    CONSTANT)
  Q_PROPERTY(panel::runtime::ForeignToplevel* activeToplevel
    READ ActiveToplevel NOTIFY activeToplevelChanged)

 public:
  explicit TaskManager(QObject* parent = nullptr);
  ~TaskManager() override;

  bool Available() const;
  ObjectListModel* Toplevels() const { return toplevels_; }
  ForeignToplevel* ActiveToplevel() const { return active_; }

 signals:
  void availableChanged();
  void activeToplevelChanged();

 private:
  void Add(ForeignToplevel* toplevel);
  void UpdateActive();

  std::unique_ptr<ForeignToplevelManager> manager_;
  ObjectListModel* toplevels_;
  QPointer<ForeignToplevel> active_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_TASK_MANAGER_H_
