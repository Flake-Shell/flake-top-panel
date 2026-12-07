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

#include "src/runtime/menu_model.h"

#include <QAction>
#include <QActionGroup>
#include <QEvent>
#include <QMenu>
#include <QTimer>

namespace panel {
namespace runtime {

/* ---------- IconCacheProvider ---------- */

IconCacheProvider::IconCacheProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

IconCacheProvider* IconCacheProvider::Instance() {
  static IconCacheProvider* instance = new IconCacheProvider();
  return instance;
}

QString IconCacheProvider::Url(const QIcon& icon) {
  if (icon.isNull()) return QString();
  if (!icon.name().isEmpty()) {
    return QStringLiteral("image://icon/") + icon.name();
  }
  const qint64 key = icon.cacheKey();
  {
    QWriteLocker locker(&lock_);
    icons_.insert(key, icon);
  }
  return QStringLiteral("image://qicon/%1").arg(key);
}

QPixmap IconCacheProvider::requestPixmap(const QString& id, QSize* size,
    const QSize& requested) {
  QIcon icon;
  {
    QReadLocker locker(&lock_);
    icon = icons_.value(id.toLongLong());
  }
  const int extent = (requested.isValid() && requested.width() > 0)
    ? requested.width() : 32;
  const QPixmap pixmap = icon.pixmap(extent, extent);
  if (size != nullptr) *size = pixmap.size();
  return pixmap;
}


/* ---------- MenuEntry ---------- */

MenuEntry::MenuEntry(QAction* action, QObject* parent)
    : QObject(parent), action_(action) {
  connect(action, &QAction::changed, this, &MenuEntry::changed);
  connect(this, &MenuEntry::triggered, this, [this]() {
    if (action_) action_->trigger();
  });
}

MenuEntry::MenuEntry(QMenu* menu, QObject* parent)
    : QObject(parent), menu_(menu) {}

QString MenuEntry::Text() const {
  if (!action_) return QString();
  QString text = action_->text();
  // Drop mnemonic markers but keep escaped ampersands.
  text.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
  text.remove('&');
  text.replace(QStringLiteral("\x01"), QStringLiteral("&"));
  return text;
}

QString MenuEntry::Icon() const {
  if (!action_) return QString();
  const QString name = action_->property("_dbusmenu_icon_name").toString();
  if (!name.isEmpty()) return QStringLiteral("image://icon/") + name;
  return IconCacheProvider::Instance()->Url(action_->icon());
}

bool MenuEntry::IsSeparator() const {
  return action_ && action_->isSeparator();
}

bool MenuEntry::Enabled() const {
  return !action_ || action_->isEnabled();
}

int MenuEntry::ButtonType() const {
  if (!action_ || !action_->isCheckable()) return MenuButtonType::None;
  return (action_->actionGroup() != nullptr &&
    action_->actionGroup()->isExclusive())
    ? MenuButtonType::RadioButton : MenuButtonType::CheckBox;
}

int MenuEntry::CheckState() const {
  return (action_ && action_->isChecked()) ? Qt::Checked : Qt::Unchecked;
}

bool MenuEntry::HasChildren() const {
  return Menu() != nullptr;
}

QMenu* MenuEntry::Menu() const {
  if (menu_) return menu_;
  return action_ ? action_->menu() : nullptr;
}


/* ---------- MenuOpener ---------- */

MenuOpener::MenuOpener(QObject* parent)
    : QObject(parent), children_(new ObjectListModel(this)) {}

void MenuOpener::SetMenu(QObject* menu) {
  auto* entry = qobject_cast<MenuEntry*>(menu);
  if (handle_ == entry) return;
  if (menu_) {
    menu_->removeEventFilter(this);
    QMetaObject::invokeMethod(menu_, "aboutToHide");
  }
  handle_ = entry;
  menu_ = entry ? entry->Menu() : nullptr;
  if (menu_) {
    menu_->installEventFilter(this);
    // Lets D-Bus menus fetch their current layout.
    QMetaObject::invokeMethod(menu_, "aboutToShow");
  }
  Rebuild();
  emit menuChanged();
}

bool MenuOpener::eventFilter(QObject* watched, QEvent* event) {
  if (watched == menu_ && (event->type() == QEvent::ActionAdded ||
      event->type() == QEvent::ActionRemoved ||
      event->type() == QEvent::ActionChanged)) {
    ScheduleRebuild();
  }
  return QObject::eventFilter(watched, event);
}

void MenuOpener::ScheduleRebuild() {
  if (rebuild_pending_) return;
  rebuild_pending_ = true;
  QTimer::singleShot(0, this, [this]() {
    rebuild_pending_ = false;
    Rebuild();
  });
}

void MenuOpener::Rebuild() {
  QList<QObject*> list;
  QHash<QAction*, MenuEntry*> kept;
  if (menu_) {
    for (QAction* action : menu_->actions()) {
      if (!action->isVisible()) continue;
      MenuEntry* entry = entries_.take(action);
      if (entry == nullptr) entry = new MenuEntry(action, this);
      kept.insert(action, entry);
      list.append(entry);
    }
  }
  children_->Set(list);
  for (MenuEntry* stale : std::as_const(entries_)) stale->deleteLater();
  entries_ = kept;
}

}  // namespace runtime
}  // namespace panel
