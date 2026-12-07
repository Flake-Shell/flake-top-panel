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

#ifndef SRC_RUNTIME_NOTIFICATIONS_H_
#define SRC_RUNTIME_NOTIFICATIONS_H_

#include <QDateTime>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QQuickImageProvider>
#include <QReadWriteLock>
#include <QStringList>
#include <QVariantMap>

#include "src/runtime/models.h"

namespace panel {
namespace runtime {

class NotificationServer;

class NotificationUrgency : public QObject {
  Q_OBJECT

 public:
  enum Enum { Low = 0, Normal = 1, Critical = 2 };
  Q_ENUM(Enum)
};

class NotificationCloseReason : public QObject {
  Q_OBJECT

 public:
  enum Enum { Expired = 1, Dismissed = 2, CloseRequested = 3 };
  Q_ENUM(Enum)
};


/**
 * @brief One action button of a notification.
 */
class NotificationAction : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString identifier READ Identifier CONSTANT)
  Q_PROPERTY(QString text READ Text CONSTANT)

 public:
  NotificationAction(const QString& identifier, const QString& text,
    QObject* parent);

  QString Identifier() const { return identifier_; }
  QString Text() const { return text_; }

  Q_INVOKABLE void invoke();

 private:
  QString identifier_;
  QString text_;
};


/**
 * @brief A notification received over D-Bus.
 */
class Notification : public QObject {
  Q_OBJECT
  Q_PROPERTY(int id READ Id CONSTANT)
  Q_PROPERTY(bool tracked READ Tracked WRITE SetTracked NOTIFY trackedChanged)
  Q_PROPERTY(bool lastGeneration READ LastGeneration CONSTANT)
  Q_PROPERTY(QString appName READ AppName NOTIFY changed)
  Q_PROPERTY(QString appIcon READ AppIcon NOTIFY changed)
  Q_PROPERTY(QString summary READ Summary NOTIFY changed)
  Q_PROPERTY(QString body READ Body NOTIFY changed)
  Q_PROPERTY(int urgency READ Urgency NOTIFY changed)
  Q_PROPERTY(QList<QObject*> actions READ Actions NOTIFY changed)
  Q_PROPERTY(QString image READ Image NOTIFY changed)
  Q_PROPERTY(qreal expireTimeout READ ExpireTimeout NOTIFY changed)
  Q_PROPERTY(bool resident READ Resident NOTIFY changed)
  Q_PROPERTY(bool transient READ Transient NOTIFY changed)
  Q_PROPERTY(QString desktopEntry READ DesktopEntry NOTIFY changed)
  Q_PROPERTY(bool hasActionIcons READ HasActionIcons NOTIFY changed)
  Q_PROPERTY(QVariantMap hints READ Hints NOTIFY changed)

 public:
  Notification(int id, NotificationServer* server);

  int Id() const { return id_; }
  bool Tracked() const { return tracked_; }
  void SetTracked(bool tracked);
  bool LastGeneration() const { return false; }
  QString AppName() const { return app_name_; }
  QString AppIcon() const { return app_icon_; }
  QString Summary() const { return summary_; }
  QString Body() const { return body_; }
  int Urgency() const { return urgency_; }
  QList<QObject*> Actions() const { return actions_; }
  QString Image() const { return image_; }
  qreal ExpireTimeout() const { return expire_timeout_; }
  bool Resident() const { return hints_.value("resident").toBool(); }
  bool Transient() const { return hints_.value("transient").toBool(); }
  QString DesktopEntry() const {
    return hints_.value("desktop-entry").toString();
  }
  bool HasActionIcons() const { return hints_.value("action-icons").toBool(); }
  QVariantMap Hints() const { return hints_; }

  // Updates every field from a Notify call.
  void Update(const QString& app_name, const QString& app_icon,
    const QString& summary, const QString& body, const QStringList& actions,
    const QVariantMap& hints, int expire_timeout);

  Q_INVOKABLE void dismiss();
  Q_INVOKABLE void expire();

 signals:
  void changed();
  void trackedChanged();
  void closed(int reason);

 private:
  friend class NotificationServer;
  friend class NotificationAction;
  void Close(int reason);

  int id_;
  QPointer<NotificationServer> server_;
  bool tracked_ = false;
  bool closed_ = false;
  QString app_name_;
  QString app_icon_;
  QString summary_;
  QString body_;
  int urgency_ = NotificationUrgency::Normal;
  QList<QObject*> actions_;
  QString image_;
  int image_revision_ = 0;
  qreal expire_timeout_ = -1;
  QVariantMap hints_;
};


/**
 * @brief Serves raw @c image-data hints of notifications to QML.
 */
class NotificationImageProvider : public QQuickImageProvider {
 public:
  NotificationImageProvider();
  static NotificationImageProvider* Instance();

  void Store(int id, const QImage& image);
  void Drop(int id);
  QImage requestImage(const QString& id, QSize* size,
    const QSize& requested) override;

 private:
  QReadWriteLock lock_;
  QHash<int, QImage> images_;
};


/**
 * @brief An org.freedesktop.Notifications server.
 */
class NotificationServer : public QObject, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
  Q_PROPERTY(panel::runtime::ObjectListModel* trackedNotifications
    READ TrackedNotifications CONSTANT)
  Q_PROPERTY(bool actionsSupported MEMBER actions_supported_ NOTIFY capsChanged)
  Q_PROPERTY(bool actionIconsSupported MEMBER action_icons_supported_
    NOTIFY capsChanged)
  Q_PROPERTY(bool bodySupported MEMBER body_supported_ NOTIFY capsChanged)
  Q_PROPERTY(bool bodyHyperlinksSupported MEMBER body_hyperlinks_supported_
    NOTIFY capsChanged)
  Q_PROPERTY(bool bodyImagesSupported MEMBER body_images_supported_
    NOTIFY capsChanged)
  Q_PROPERTY(bool bodyMarkupSupported MEMBER body_markup_supported_
    NOTIFY capsChanged)
  Q_PROPERTY(bool imageSupported MEMBER image_supported_ NOTIFY capsChanged)
  Q_PROPERTY(bool persistenceSupported MEMBER persistence_supported_
    NOTIFY capsChanged)
  Q_PROPERTY(bool inlineReplySupported MEMBER inline_reply_supported_
    NOTIFY capsChanged)
  Q_PROPERTY(bool keepOnReload MEMBER keep_on_reload_ NOTIFY capsChanged)
  Q_PROPERTY(bool active READ Active NOTIFY activeChanged)

 public:
  explicit NotificationServer(QObject* parent = nullptr);
  ~NotificationServer() override;

  void classBegin() override {}
  void componentComplete() override;

  ObjectListModel* TrackedNotifications() const { return tracked_; }
  bool Active() const { return active_; }

  /** Deletes saved notification images whose URL @p keep does not list. */
  Q_INVOKABLE void pruneImages(const QStringList& keep);

  void OnTrackedChanged(Notification* notification);
  void Close(Notification* notification, int reason);
  void InvokeAction(Notification* notification, const QString& action);

 public slots:  // NOLINT: exported over D-Bus.
  Q_SCRIPTABLE QStringList GetCapabilities();
  Q_SCRIPTABLE uint Notify(const QString& app_name, uint replaces_id,
    const QString& app_icon, const QString& summary, const QString& body,
    const QStringList& actions, const QVariantMap& hints, int expire_timeout);
  Q_SCRIPTABLE void CloseNotification(uint id);
  Q_SCRIPTABLE QString GetServerInformation(QString& vendor, QString& version,
    QString& spec_version);

 signals:
  void notification(panel::runtime::Notification* notification);
  void capsChanged();
  void activeChanged();
  // D-Bus signals.
  Q_SCRIPTABLE void NotificationClosed(uint id, uint reason);
  Q_SCRIPTABLE void ActionInvoked(uint id, const QString& action_key);

 private:
  ObjectListModel* tracked_;
  QHash<int, Notification*> by_id_;
  int next_id_ = 1;
  bool active_ = false;
  bool actions_supported_ = false;
  bool action_icons_supported_ = false;
  bool body_supported_ = true;
  bool body_hyperlinks_supported_ = false;
  bool body_images_supported_ = false;
  bool body_markup_supported_ = false;
  bool image_supported_ = false;
  bool persistence_supported_ = false;
  bool inline_reply_supported_ = false;
  bool keep_on_reload_ = true;
  QDateTime started_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_NOTIFICATIONS_H_
