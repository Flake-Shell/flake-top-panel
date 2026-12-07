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

#include "src/runtime/mpris.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

namespace panel {
namespace runtime {

namespace {

constexpr char kPrefix[] = "org.mpris.MediaPlayer2.";
constexpr char kPath[] = "/org/mpris/MediaPlayer2";
constexpr char kRootIface[] = "org.mpris.MediaPlayer2";
constexpr char kPlayerIface[] = "org.mpris.MediaPlayer2.Player";
constexpr char kPropsIface[] = "org.freedesktop.DBus.Properties";

// Unwraps D-Bus containers into plain Qt types.
QVariant Normalize(const QVariant& value) {
  if (value.canConvert<QDBusVariant>() &&
      value.metaType() == QMetaType::fromType<QDBusVariant>()) {
    return Normalize(value.value<QDBusVariant>().variant());
  }
  if (value.metaType() == QMetaType::fromType<QDBusArgument>()) {
    const QDBusArgument arg = value.value<QDBusArgument>();
    switch (arg.currentType()) {
      case QDBusArgument::MapType: {
        QVariantMap map;
        arg >> map;
        for (auto it = map.begin(); it != map.end(); ++it) {
          it.value() = Normalize(it.value());
        }
        return map;
      }
      case QDBusArgument::ArrayType: {
        QVariantList list;
        arg.beginArray();
        while (!arg.atEnd()) {
          QVariant item;
          arg >> item;
          list.append(Normalize(item));
        }
        arg.endArray();
        return list;
      }
      default:
        return arg.asVariant();
    }
  }
  if (value.metaType() == QMetaType::fromType<QDBusObjectPath>()) {
    return value.value<QDBusObjectPath>().path();
  }
  return value;
}

QVariantMap NormalizeMap(const QVariantMap& map) {
  QVariantMap result;
  for (auto it = map.begin(); it != map.end(); ++it) {
    result.insert(it.key(), Normalize(it.value()));
  }
  return result;
}

}  // namespace


/* ---------- MprisPlayer ---------- */

MprisPlayer::MprisPlayer(const QString& service, QObject* parent)
    : QObject(parent), service_(service) {
  QDBusConnection::sessionBus().connect(service_, QString::fromLatin1(kPath),
    QString::fromLatin1(kPropsIface), QStringLiteral("PropertiesChanged"),
    this, SLOT(OnPropertiesChanged(QString, QVariantMap, QStringList)));
  QDBusConnection::sessionBus().connect(service_, QString::fromLatin1(kPath),
    QString::fromLatin1(kPlayerIface), QStringLiteral("Seeked"), this,
    SLOT(OnSeeked(qlonglong)));
  position_clock_.start();
  FetchAll();
}

void MprisPlayer::FetchAll() {
  for (const char* iface : {kRootIface, kPlayerIface}) {
    QDBusMessage msg = QDBusMessage::createMethodCall(service_,
      QString::fromLatin1(kPath), QString::fromLatin1(kPropsIface),
      QStringLiteral("GetAll"));
    msg << QString::fromLatin1(iface);
    auto* watcher = new QDBusPendingCallWatcher(
      QDBusConnection::sessionBus().asyncCall(msg), this);
    const bool is_player = (iface == kPlayerIface);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
      [this, watcher, is_player]() {
        QDBusPendingReply<QVariantMap> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) return;
        if (is_player) {
          ApplyPlayer(NormalizeMap(reply.value()), true);
          emit ready();
        } else {
          root_ = NormalizeMap(reply.value());
          emit metadataChanged();
          emit capabilitiesChanged();
        }
      });
  }
}

void MprisPlayer::ApplyPlayer(const QVariantMap& props, bool initial) {
  bool track = false;
  bool art = false;
  for (auto it = props.begin(); it != props.end(); ++it) {
    if (it.key() == QLatin1String("Metadata")) {
      const QVariantMap metadata = it.value().toMap();
      const bool new_track = metadata.value("mpris:trackid") !=
          metadata_.value("mpris:trackid") ||
        metadata.value("xesam:title") != metadata_.value("xesam:title");
      art = metadata.value("mpris:artUrl") != metadata_.value("mpris:artUrl");
      metadata_ = metadata;
      if (new_track || initial) {
        ++unique_id_;
        track = true;
      }
    } else if (it.key() == QLatin1String("Position")) {
      position_us_ = it.value().toLongLong();
      position_clock_.restart();
      player_.insert(it.key(), it.value());
    } else {
      player_.insert(it.key(), it.value());
    }
  }

  if (track) {
    emit trackChanged();
    emit trackTitleChanged();
    emit trackArtistChanged();
    if (!initial) {
      position_us_ = 0;
      position_clock_.restart();
    }
  }
  if (art || track) emit trackArtUrlChanged();
  if (props.contains("PlaybackStatus")) {
    position_clock_.restart();
    emit playbackStateChanged();
  }
  if (props.contains("Volume")) emit volumeChanged();
  if (props.contains("LoopStatus")) emit loopStateChanged();
  if (props.contains("Shuffle")) emit shuffleChanged();
  if (props.contains("Position")) emit positionChanged();
  emit capabilitiesChanged();
  if (track) emit postTrackChanged();
}

void MprisPlayer::OnPropertiesChanged(const QString& iface,
    const QVariantMap& changed, const QStringList& invalidated) {
  if (iface == QLatin1String(kRootIface)) {
    for (auto it = changed.begin(); it != changed.end(); ++it) {
      root_.insert(it.key(), Normalize(it.value()));
    }
    emit metadataChanged();
    emit capabilitiesChanged();
    return;
  }
  if (iface != QLatin1String(kPlayerIface)) return;
  ApplyPlayer(NormalizeMap(changed), false);
  if (!invalidated.isEmpty()) FetchAll();
}

void MprisPlayer::OnSeeked(qlonglong position_us) {
  position_us_ = position_us;
  position_clock_.restart();
  emit positionChanged();
}

QString MprisPlayer::TrackTitle() const {
  return metadata_.value("xesam:title").toString();
}

QStringList MprisPlayer::TrackArtists() const {
  const QVariant artists = metadata_.value("xesam:artist");
  if (artists.canConvert<QStringList>()) return artists.toStringList();
  return {artists.toString()};
}

QString MprisPlayer::TrackArtist() const {
  return TrackArtists().join(QStringLiteral(", "));
}

QString MprisPlayer::TrackAlbum() const {
  return metadata_.value("xesam:album").toString();
}

QString MprisPlayer::TrackAlbumArtist() const {
  const QVariant artists = metadata_.value("xesam:albumArtist");
  if (artists.canConvert<QStringList>()) {
    return artists.toStringList().join(QStringLiteral(", "));
  }
  return artists.toString();
}

QString MprisPlayer::TrackArtUrl() const {
  return metadata_.value("mpris:artUrl").toString();
}

qreal MprisPlayer::Length() const {
  return metadata_.value("mpris:length").toLongLong() / 1e6;
}

qreal MprisPlayer::Position() const {
  qlonglong us = position_us_;
  if (IsPlaying()) {
    const qreal rate = player_.value("Rate", 1.0).toDouble();
    us += static_cast<qlonglong>(position_clock_.elapsed() * 1000 * rate);
  }
  const qlonglong length = metadata_.value("mpris:length").toLongLong();
  if (length > 0) us = qMin(us, length);
  return us / 1e6;
}

void MprisPlayer::SetPosition(qreal seconds) {
  const QString track = metadata_.value("mpris:trackid").toString();
  const qlonglong us = static_cast<qlonglong>(seconds * 1e6);
  if (!track.isEmpty()) {
    Call(QStringLiteral("SetPosition"), {QVariant::fromValue(
      QDBusObjectPath(track)), us});
  } else {
    Call(QStringLiteral("Seek"), {static_cast<qlonglong>(us -
      static_cast<qlonglong>(Position() * 1e6))});
  }
  position_us_ = us;
  position_clock_.restart();
  emit positionChanged();
}

int MprisPlayer::PlaybackState() const {
  const QString status = player_.value("PlaybackStatus").toString();
  if (status == QLatin1String("Playing")) return MprisPlaybackState::Playing;
  if (status == QLatin1String("Paused")) return MprisPlaybackState::Paused;
  return MprisPlaybackState::Stopped;
}

void MprisPlayer::SetPlaybackState(int state) {
  switch (state) {
    case MprisPlaybackState::Playing: play(); break;
    case MprisPlaybackState::Paused: pause(); break;
    default: stop(); break;
  }
}

void MprisPlayer::SetIsPlaying(bool playing) {
  if (playing) {
    play();
  } else {
    pause();
  }
}

void MprisPlayer::SetVolume(qreal volume) {
  SetPlayerProperty(QStringLiteral("Volume"), volume);
}

int MprisPlayer::LoopState() const {
  const QString loop = player_.value("LoopStatus").toString();
  if (loop == QLatin1String("Track")) return MprisLoopState::Track;
  if (loop == QLatin1String("Playlist")) return MprisLoopState::Playlist;
  return MprisLoopState::None;
}

void MprisPlayer::SetLoopState(int state) {
  QString value = QStringLiteral("None");
  if (state == MprisLoopState::Track) value = QStringLiteral("Track");
  if (state == MprisLoopState::Playlist) value = QStringLiteral("Playlist");
  SetPlayerProperty(QStringLiteral("LoopStatus"), value);
}

void MprisPlayer::SetShuffle(bool shuffle) {
  SetPlayerProperty(QStringLiteral("Shuffle"), shuffle);
}

void MprisPlayer::SetPlayerProperty(const QString& name,
    const QVariant& value) {
  QDBusMessage msg = QDBusMessage::createMethodCall(service_,
    QString::fromLatin1(kPath), QString::fromLatin1(kPropsIface),
    QStringLiteral("Set"));
  msg << QString::fromLatin1(kPlayerIface) << name
      << QVariant::fromValue(QDBusVariant(value));
  QDBusConnection::sessionBus().asyncCall(msg);
}

void MprisPlayer::Call(const QString& method, const QVariantList& args) {
  QDBusMessage msg = QDBusMessage::createMethodCall(service_,
    QString::fromLatin1(kPath), QString::fromLatin1(kPlayerIface), method);
  msg.setArguments(args);
  QDBusConnection::sessionBus().asyncCall(msg);
}

void MprisPlayer::play() { Call(QStringLiteral("Play")); }
void MprisPlayer::pause() { Call(QStringLiteral("Pause")); }
void MprisPlayer::togglePlaying() { Call(QStringLiteral("PlayPause")); }
void MprisPlayer::stop() { Call(QStringLiteral("Stop")); }
void MprisPlayer::next() { Call(QStringLiteral("Next")); }
void MprisPlayer::previous() { Call(QStringLiteral("Previous")); }

void MprisPlayer::seek(qreal offset_seconds) {
  Call(QStringLiteral("Seek"), {static_cast<qlonglong>(offset_seconds * 1e6)});
}

void MprisPlayer::raise() {
  QDBusMessage msg = QDBusMessage::createMethodCall(service_,
    QString::fromLatin1(kPath), QString::fromLatin1(kRootIface),
    QStringLiteral("Raise"));
  QDBusConnection::sessionBus().asyncCall(msg);
}

void MprisPlayer::quit() {
  QDBusMessage msg = QDBusMessage::createMethodCall(service_,
    QString::fromLatin1(kPath), QString::fromLatin1(kRootIface),
    QStringLiteral("Quit"));
  QDBusConnection::sessionBus().asyncCall(msg);
}


/* ---------- Mpris ---------- */

Mpris::Mpris(QObject* parent)
    : QObject(parent), players_(new ObjectListModel(this)) {
  QDBusConnection bus = QDBusConnection::sessionBus();
  // Listen to the bus itself: QDBusServiceWatcher does not reliably match
  // a wildcard like "org.mpris.MediaPlayer2.*", so players started after
  // the shell were missed.
  bus.connect(QStringLiteral("org.freedesktop.DBus"),
    QStringLiteral("/org/freedesktop/DBus"),
    QStringLiteral("org.freedesktop.DBus"),
    QStringLiteral("NameOwnerChanged"), this,
    SLOT(OnNameOwnerChanged(QString, QString, QString)));

  if (bus.interface() == nullptr) return;
  const QStringList names = bus.interface()->registeredServiceNames().value();
  for (const QString& name : names) {
    if (name.startsWith(QLatin1String(kPrefix))) AddPlayer(name);
  }
}

void Mpris::OnNameOwnerChanged(const QString& name,
    const QString& old_owner, const QString& new_owner) {
  if (!name.startsWith(QLatin1String(kPrefix))) return;
  if (!old_owner.isEmpty()) RemovePlayer(name);
  if (!new_owner.isEmpty()) AddPlayer(name);
}

void Mpris::AddPlayer(const QString& service) {
  if (by_service_.contains(service)) return;
  auto* player = new MprisPlayer(service, this);
  by_service_.insert(service, player);
  players_->Append(player);
}

void Mpris::RemovePlayer(const QString& service) {
  MprisPlayer* player = by_service_.take(service);
  if (player == nullptr) return;
  players_->Remove(player);
  player->deleteLater();
}

}  // namespace runtime
}  // namespace panel
