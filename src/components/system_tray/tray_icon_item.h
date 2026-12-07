/*
 * tray_icon_item.h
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

#ifndef SRC_COMPONENTS_SYSTEM_TRAY_TRAY_ICON_ITEM_H_
#define SRC_COMPONENTS_SYSTEM_TRAY_TRAY_ICON_ITEM_H_

#include <QObject>
#include <QString>
#include <QImage>
#include <QDBusInterface>

// libdbusmenu-lxqt: the system's, or lib/3rdparty/libdbusmenu with
// --//:vendored_dbusmenu.
#include <dbusmenuimporter.h>

namespace panel {
namespace frontend {

// Manages the D-Bus connection and icon data for a single StatusNotifierItem.
// Lives on the main thread; UpdateIcon/UpdateTooltip/UpdateStatus run there.
class TrayIconItem : public QObject {
  Q_OBJECT
  // QML-facing view of the item (mirrors a StatusNotifierItem).
  Q_PROPERTY(QString id READ GetAppId NOTIFY TooltipChanged)
  // What the shell pins the item by: the Id, or for the Id every Chromium
  // and Electron app shares, the program and the Id ("qq:chrome_status_icon_1").
  Q_PROPERTY(QString pinKey READ GetPinKey CONSTANT)
  Q_PROPERTY(QString title READ GetTitle NOTIFY TooltipChanged)
  Q_PROPERTY(QString tooltipTitle READ GetTooltip NOTIFY TooltipChanged)
  Q_PROPERTY(QString tooltipDescription READ GetTooltipDescription
    NOTIFY TooltipChanged)
  Q_PROPERTY(QString status READ GetStatus NOTIFY StatusChanged)
  Q_PROPERTY(QString icon READ GetIconUrl NOTIFY IconChanged)
  Q_PROPERTY(bool hasMenu READ HasMenu CONSTANT)
  Q_PROPERTY(QObject* menu READ GetMenu CONSTANT)

 public:
  explicit TrayIconItem(const QString& service, QObject* parent = nullptr);
  ~TrayIconItem() = default;

  /* ---------- For backend usage ---------- */

  // Returns a copy of the current icon image (copy-safe for cross-thread use).
  QImage GetImage() const { return icon_image_; }
  QString GetRealService() const { return real_service_; }
  QString GetTitle() const { return title_; }
  QString GetAppId() const { return app_id_; }
  QString GetPinKey() const { return pin_key_; }
  QString GetTooltip() const { return tooltip_; }
  bool IsVisible() const { return status_ != QLatin1String("Passive"); }
  bool NeedsAttention() const {
    return status_ == QLatin1String("NeedsAttention");
  }

  QString GetTooltipDescription() const { return QString(); }
  QString GetStatus() const { return status_; }
  QString GetIconUrl() const;
  bool HasMenu() const { return menu_importer_ != nullptr; }
  QObject* GetMenu();
  // Set by the owning handler so that the icon URL can be built.
  void SetIconKey(int key) { icon_key_ = key; }
  void BumpIconRevision() { ++icon_revision_; }

  Q_INVOKABLE void activate() { Activate(0, 0); }
  Q_INVOKABLE void secondaryActivate() { SecondaryActivate(0, 0); }
  Q_INVOKABLE void scroll(int delta, bool horizontal = false) {
    Q_UNUSED(horizontal);
    Scroll(delta);
  }

  void Activate(int x, int y);
  void ContextMenu(int x, int y);
  void SecondaryActivate(int x, int y);
  void Scroll(int delta);

 signals:
  void IconChanged();
  void TooltipChanged();
  void StatusChanged();

 private:
  QString real_service_;
  QString real_path_;

  QImage icon_image_;
  QString title_;
  QString app_id_;
  QString pin_key_;
  QString tooltip_;
  QString status_ = QStringLiteral("Active");

  QDBusInterface* dbus_ = nullptr;
  DBusMenuImporter* menu_importer_ = nullptr;
  QObject* menu_entry_ = nullptr;
  int icon_key_ = -1;
  int icon_revision_ = 0;

 private slots:
  void UpdateIcon();
  void UpdateTooltip();
  void UpdateStatus(const QString& status);
};

}  // namespace frontend
}  // namespace panel

#endif  // SRC_COMPONENTS_SYSTEM_TRAY_TRAY_ICON_ITEM_H_
