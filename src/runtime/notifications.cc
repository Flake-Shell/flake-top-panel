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

#include "src/runtime/notifications.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

namespace panel {
namespace runtime {

namespace {

constexpr char kService[] = "org.freedesktop.Notifications";
constexpr char kPath[] = "/org/freedesktop/Notifications";

// Decodes an (iiibiiay) image-data hint.
QImage DecodeImageData(const QVariant& value) {
  if (!value.canConvert<QDBusArgument>()) return QImage();
  const QDBusArgument arg = value.value<QDBusArgument>();
  int width = 0;
  int height = 0;
  int rowstride = 0;
  bool has_alpha = false;
  int bits_per_sample = 0;
  int channels = 0;
  QByteArray data;
  arg.beginStructure();
  arg >> width >> height >> rowstride >> has_alpha >> bits_per_sample
      >> channels >> data;
  arg.endStructure();
  if (width <= 0 || height <= 0 || bits_per_sample != 8 ||
      data.size() < rowstride * (height - 1) + width * channels) {
    return QImage();
  }
  const QImage::Format format = has_alpha ? QImage::Format_RGBA8888
    : QImage::Format_RGB888;
  return QImage(reinterpret_cast<const uchar*>(data.constData()), width,
    height, rowstride, format).copy();
}

// Turns an image path hint into something QML can load.
QString ImageUrl(const QString& path) {
  if (path.isEmpty()) return QString();
  if (path.startsWith('/')) return QUrl::fromLocalFile(path).toString();
  if (path.contains(QLatin1String("://"))) return path;
  return QStringLiteral("image://icon/") + path;
}

// Where image-data hints are kept, so that the shell's saved notification
// list still shows them after a restart.
QString ImageDir() {
  return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) +
    QStringLiteral("/notifications/images");
}

// Saves `image` under a name made from its contents (apps send the same
// avatar again and again) and returns its file URL, or an empty string.
QString SaveImage(const QImage& image) {
  QCryptographicHash hash(QCryptographicHash::Sha1);
  hash.addData(QByteArrayView(reinterpret_cast<const char*>(
    image.constBits()), image.sizeInBytes()));
  hash.addData(QStringLiteral("%1x%2:%3").arg(image.width())
    .arg(image.height()).arg(image.format()).toUtf8());
  const QString dir = ImageDir();
  const QString path = dir + QLatin1Char('/') +
    QString::fromLatin1(hash.result().toHex()) + QStringLiteral(".png");
  if (!QFileInfo::exists(path)) {
    QSaveFile file(path);
    if (!QDir().mkpath(dir) || !file.open(QIODevice::WriteOnly) ||
        !image.save(&file, "PNG") || !file.commit()) {
      LOG(WARNING) << absl::StrCat("Could not save a notification image to ",
        path.toStdString());
      return QString();
    }
  }
  return QUrl::fromLocalFile(path).toString();
}

}  // namespace


/* ---------- NotificationAction ---------- */

NotificationAction::NotificationAction(const QString& identifier,
    const QString& text, QObject* parent)
    : QObject(parent), identifier_(identifier), text_(text) {}

void NotificationAction::invoke() {
  auto* notification = qobject_cast<Notification*>(parent());
  if (notification == nullptr || notification->server_ == nullptr) return;
  notification->server_->InvokeAction(notification, identifier_);
}


/* ---------- Notification ---------- */

Notification::Notification(int id, NotificationServer* server)
    : QObject(server), id_(id), server_(server) {}

void Notification::SetTracked(bool tracked) {
  if (tracked_ == tracked) return;
  tracked_ = tracked;
  emit trackedChanged();
  if (server_) server_->OnTrackedChanged(this);
}

void Notification::Update(const QString& app_name, const QString& app_icon,
    const QString& summary, const QString& body, const QStringList& actions,
    const QVariantMap& hints, int expire_timeout) {
  app_name_ = app_name;
  app_icon_ = app_icon;
  summary_ = summary;
  body_ = body;
  hints_ = hints;
  expire_timeout_ = expire_timeout;

  bool ok = false;
  const int urgency = hints.value(QStringLiteral("urgency")).toInt(&ok);
  urgency_ = ok ? qBound(0, urgency, 2) : NotificationUrgency::Normal;

  if (app_icon_.isEmpty()) {
    app_icon_ = hints.value(QStringLiteral("desktop-entry")).toString();
  }

  qDeleteAll(actions_);
  actions_.clear();
  for (int i = 0; i + 1 < actions.size(); i += 2) {
    actions_.append(new NotificationAction(actions.at(i), actions.at(i + 1),
      this));
  }

  image_.clear();
  for (const char* key : {"image-data", "image_data", "icon_data"}) {
    const QImage image = DecodeImageData(hints.value(QLatin1String(key)));
    if (!image.isNull()) {
      image_ = SaveImage(image);
      if (image_.isEmpty()) {
        // Shown while the notification lives, but lost on restart.
        NotificationImageProvider::Instance()->Store(id_, image);
        image_ = QStringLiteral("image://notifimage/%1/%2").arg(id_)
          .arg(++image_revision_);
      }
      break;
    }
  }
  if (image_.isEmpty()) {
    for (const char* key : {"image-path", "image_path"}) {
      const QString path = hints.value(QLatin1String(key)).toString();
      if (!path.isEmpty()) {
        image_ = ImageUrl(path);
        break;
      }
    }
  }
  // Some apps put an image file into app_icon instead of an icon name.
  if (image_.isEmpty() && (app_icon.startsWith('/') ||
      app_icon.startsWith(QLatin1String("file://")))) {
    image_ = ImageUrl(app_icon.startsWith('/') ? app_icon
      : QUrl(app_icon).toLocalFile());
  }

  emit changed();
}

void Notification::dismiss() {
  Close(NotificationCloseReason::Dismissed);
}

void Notification::expire() {
  Close(NotificationCloseReason::Expired);
}

void Notification::Close(int reason) {
  if (closed_) return;
  closed_ = true;
  if (server_) server_->Close(this, reason);
}


/* ---------- NotificationImageProvider ---------- */

NotificationImageProvider::NotificationImageProvider()
    : QQuickImageProvider(QQuickImageProvider::Image) {}

NotificationImageProvider* NotificationImageProvider::Instance() {
  // Owned by the QML engine once added; created once.
  static NotificationImageProvider* instance = new NotificationImageProvider();
  return instance;
}

void NotificationImageProvider::Store(int id, const QImage& image) {
  QWriteLocker locker(&lock_);
  images_.insert(id, image);
}

void NotificationImageProvider::Drop(int id) {
  QWriteLocker locker(&lock_);
  images_.remove(id);
}

QImage NotificationImageProvider::requestImage(const QString& id, QSize* size,
    const QSize& requested) {
  QReadLocker locker(&lock_);
  QImage image = images_.value(id.section('/', 0, 0).toInt());
  if (size != nullptr) *size = image.size();
  if (!image.isNull() && requested.isValid() && requested.width() > 0 &&
      requested.height() > 0) {
    image = image.scaled(requested, Qt::KeepAspectRatio,
      Qt::SmoothTransformation);
  }
  return image;
}


/* ---------- NotificationServer ---------- */

NotificationServer::NotificationServer(QObject* parent)
    : QObject(parent), tracked_(new ObjectListModel(this)),
      started_(QDateTime::currentDateTime()) {}


/**
 * @brief Deletes the saved notification images that @p keep does not list.
 *
 * @details Images saved since the server started are kept too: their
 *          notifications may not be in the shell's list yet.
 * @param keep (QStringList) Image URLs still in use.
 */

void NotificationServer::pruneImages(const QStringList& keep) {
  QSet<QString> used;
  for (const QString& url : keep) {
    const QUrl parsed(url);
    if (parsed.isLocalFile()) used.insert(parsed.toLocalFile());
  }
  QDir dir(ImageDir());
  int removed = 0;
  for (const QFileInfo& file : dir.entryInfoList({QStringLiteral("*.png")},
      QDir::Files)) {
    if (used.contains(file.absoluteFilePath()) ||
        file.lastModified() >= started_) {
      continue;
    }
    if (QFile::remove(file.absoluteFilePath())) ++removed;
  }
  if (removed > 0) {
    LOG(INFO) << absl::StrCat("Removed ", removed,
      " unused notification images.");
  }
}

NotificationServer::~NotificationServer() {
  if (active_) {
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.unregisterObject(QString::fromLatin1(kPath));
    bus.unregisterService(QString::fromLatin1(kService));
  }
}

void NotificationServer::componentComplete() {
  QDBusConnection bus = QDBusConnection::sessionBus();
  if (!bus.isConnected()) return;
  if (!bus.registerObject(QString::fromLatin1(kPath), this,
      QDBusConnection::ExportScriptableSlots |
      QDBusConnection::ExportScriptableSignals)) {
    LOG(WARNING) << absl::StrCat("Notifications: could not export object.");
    return;
  }
  auto reply = bus.interface()->registerService(QString::fromLatin1(kService),
    QDBusConnectionInterface::ReplaceExistingService,
    QDBusConnectionInterface::AllowReplacement);
  if (!reply.isValid() ||
      reply.value() != QDBusConnectionInterface::ServiceRegistered) {
    LOG(WARNING) << absl::StrCat("Notifications: ", kService, " is owned by ",
      "another notification daemon; the notification center stays empty ",
      "until it is stopped.");
    return;
  }
  active_ = true;
  emit activeChanged();
  LOG(INFO) << absl::StrCat("Notifications: serving ", kService, ".");
}

QStringList NotificationServer::GetCapabilities() {
  QStringList caps;
  if (actions_supported_) caps << QStringLiteral("actions");
  if (action_icons_supported_) caps << QStringLiteral("action-icons");
  if (body_supported_) caps << QStringLiteral("body");
  if (body_hyperlinks_supported_) caps << QStringLiteral("body-hyperlinks");
  if (body_images_supported_) caps << QStringLiteral("body-images");
  if (body_markup_supported_) caps << QStringLiteral("body-markup");
  if (image_supported_) caps << QStringLiteral("icon-static");
  if (persistence_supported_) caps << QStringLiteral("persistence");
  if (inline_reply_supported_) caps << QStringLiteral("inline-reply");
  return caps;
}

uint NotificationServer::Notify(const QString& app_name, uint replaces_id,
    const QString& app_icon, const QString& summary, const QString& body,
    const QStringList& actions, const QVariantMap& hints,
    int expire_timeout) {
  if (replaces_id != 0) {
    if (Notification* existing = by_id_.value(static_cast<int>(replaces_id))) {
      existing->Update(app_name, app_icon, summary, body, actions, hints,
        expire_timeout);
      return replaces_id;
    }
  }

  const int id = next_id_++;
  auto* notif = new Notification(id, this);
  notif->Update(app_name, app_icon, summary, body, actions, hints,
    expire_timeout);
  by_id_.insert(id, notif);

  emit notification(notif);

  if (!notif->Tracked()) {
    // Nobody kept it: it is gone right away.
    by_id_.remove(id);
    NotificationImageProvider::Instance()->Drop(id);
    notif->deleteLater();
  }
  return static_cast<uint>(id);
}

void NotificationServer::CloseNotification(uint id) {
  if (Notification* notif = by_id_.value(static_cast<int>(id))) {
    notif->Close(NotificationCloseReason::CloseRequested);
  }
}

QString NotificationServer::GetServerInformation(QString& vendor,
    QString& version, QString& spec_version) {
  vendor = QStringLiteral("FlakeShell");
  version = QStringLiteral("1.0");
  spec_version = QStringLiteral("1.2");
  return QStringLiteral("flake-top-panel");
}

void NotificationServer::OnTrackedChanged(Notification* notif) {
  if (notif->Tracked()) {
    tracked_->Append(notif);
  } else {
    notif->dismiss();
  }
}

void NotificationServer::Close(Notification* notif, int reason) {
  const int id = notif->Id();
  tracked_->Remove(notif);
  by_id_.remove(id);
  NotificationImageProvider::Instance()->Drop(id);
  emit notif->closed(reason);
  emit NotificationClosed(static_cast<uint>(id), static_cast<uint>(reason));
  notif->deleteLater();
}

void NotificationServer::InvokeAction(Notification* notif,
    const QString& action) {
  emit ActionInvoked(static_cast<uint>(notif->Id()), action);
  if (!notif->Resident()) notif->Close(NotificationCloseReason::Dismissed);
}

}  // namespace runtime
}  // namespace panel
