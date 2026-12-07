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

#ifndef SRC_RUNTIME_MENU_MODEL_H_
#define SRC_RUNTIME_MENU_MODEL_H_

#include <QAction>
#include <QHash>
#include <QIcon>
#include <QObject>
#include <QPointer>
#include <QQuickImageProvider>
#include <QReadWriteLock>

#include "src/runtime/models.h"

class QMenu;

namespace panel {
namespace runtime {

class MenuButtonType : public QObject {
  Q_OBJECT

 public:
  enum Enum { None = 0, CheckBox = 1, RadioButton = 2 };
  Q_ENUM(Enum)
};


/**
 * @brief Serves QIcons (e.g. icon data of D-Bus menus) to QML.
 */
class IconCacheProvider : public QQuickImageProvider {
 public:
  IconCacheProvider();
  static IconCacheProvider* Instance();

  // Returns an image:// URL showing @p icon.
  QString Url(const QIcon& icon);
  QPixmap requestPixmap(const QString& id, QSize* size,
    const QSize& requested) override;

 private:
  QReadWriteLock lock_;
  QHash<qint64, QIcon> icons_;
};


/**
 * @brief A menu entry backed by a @c QAction, or the root of a @c QMenu.
 *
 * @details Entries with children can be given to a @c QsMenuOpener.
 */
class MenuEntry : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString text READ Text NOTIFY changed)
  Q_PROPERTY(QString icon READ Icon NOTIFY changed)
  Q_PROPERTY(bool isSeparator READ IsSeparator NOTIFY changed)
  Q_PROPERTY(bool enabled READ Enabled NOTIFY changed)
  Q_PROPERTY(int buttonType READ ButtonType NOTIFY changed)
  Q_PROPERTY(int checkState READ CheckState NOTIFY changed)
  Q_PROPERTY(bool hasChildren READ HasChildren NOTIFY changed)

 public:
  // An entry for @p action.
  MenuEntry(QAction* action, QObject* parent);
  // The root entry of @p menu.
  MenuEntry(QMenu* menu, QObject* parent);

  QString Text() const;
  QString Icon() const;
  bool IsSeparator() const;
  bool Enabled() const;
  int ButtonType() const;
  int CheckState() const;
  bool HasChildren() const;

  QAction* Action() const { return action_; }
  QMenu* Menu() const;

 signals:
  void changed();
  // Emitting it from QML activates the entry.
  void triggered();

 private:
  QPointer<QAction> action_;
  QPointer<QMenu> menu_;
};


/**
 * @brief Lists the entries of a menu handle and keeps them up to date.
 */
class MenuOpener : public QObject {
  Q_OBJECT
  Q_PROPERTY(QObject* menu READ GetMenu WRITE SetMenu NOTIFY menuChanged)
  Q_PROPERTY(panel::runtime::ObjectListModel* children READ Children CONSTANT)

 public:
  explicit MenuOpener(QObject* parent = nullptr);

  QObject* GetMenu() const { return handle_; }
  void SetMenu(QObject* menu);
  ObjectListModel* Children() const { return children_; }

  bool eventFilter(QObject* watched, QEvent* event) override;

 signals:
  void menuChanged();

 private:
  void Rebuild();
  void ScheduleRebuild();

  QPointer<MenuEntry> handle_;
  QPointer<QMenu> menu_;
  ObjectListModel* children_;
  QHash<QAction*, MenuEntry*> entries_;
  bool rebuild_pending_ = false;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_MENU_MODEL_H_
