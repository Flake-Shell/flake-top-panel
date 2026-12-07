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

#ifndef SRC_RUNTIME_MPRIS_H_
#define SRC_RUNTIME_MPRIS_H_

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include "src/runtime/models.h"

namespace panel {
namespace runtime {

class MprisPlaybackState : public QObject {
  Q_OBJECT

 public:
  enum Enum { Stopped = 0, Playing = 1, Paused = 2 };
  Q_ENUM(Enum)
};

class MprisLoopState : public QObject {
  Q_OBJECT

 public:
  enum Enum { None = 0, Track = 1, Playlist = 2 };
  Q_ENUM(Enum)
};


/**
 * @brief One MPRIS media player found on the session bus.
 */
class MprisPlayer : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString dbusName READ DbusName CONSTANT)
  Q_PROPERTY(QString identity READ Identity NOTIFY metadataChanged)
  Q_PROPERTY(QString desktopEntry READ DesktopEntry NOTIFY metadataChanged)
  Q_PROPERTY(int uniqueId READ UniqueId NOTIFY trackChanged)
  Q_PROPERTY(QString trackTitle READ TrackTitle NOTIFY trackChanged)
  Q_PROPERTY(QString trackArtist READ TrackArtist NOTIFY trackChanged)
  Q_PROPERTY(QStringList trackArtists READ TrackArtists NOTIFY trackChanged)
  Q_PROPERTY(QString trackAlbum READ TrackAlbum NOTIFY trackChanged)
  Q_PROPERTY(QString trackAlbumArtist READ TrackAlbumArtist
    NOTIFY trackChanged)
  Q_PROPERTY(QString trackArtUrl READ TrackArtUrl NOTIFY trackArtUrlChanged)
  Q_PROPERTY(QVariantMap metadata READ Metadata NOTIFY trackChanged)
  Q_PROPERTY(qreal length READ Length NOTIFY trackChanged)
  Q_PROPERTY(bool lengthSupported READ LengthSupported NOTIFY trackChanged)
  Q_PROPERTY(qreal position READ Position WRITE SetPosition
    NOTIFY positionChanged)
  Q_PROPERTY(bool positionSupported READ PositionSupported
    NOTIFY capabilitiesChanged)
  Q_PROPERTY(int playbackState READ PlaybackState WRITE SetPlaybackState
    NOTIFY playbackStateChanged)
  Q_PROPERTY(bool isPlaying READ IsPlaying WRITE SetIsPlaying
    NOTIFY playbackStateChanged)
  Q_PROPERTY(bool canControl READ CanControl NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool canPlay READ CanPlay NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool canPause READ CanPause NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool canTogglePlaying READ CanTogglePlaying
    NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool canGoNext READ CanGoNext NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool canGoPrevious READ CanGoPrevious NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool canSeek READ CanSeek NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool canRaise READ CanRaise NOTIFY capabilitiesChanged)
  Q_PROPERTY(qreal volume READ Volume WRITE SetVolume NOTIFY volumeChanged)
  Q_PROPERTY(bool volumeSupported READ VolumeSupported
    NOTIFY capabilitiesChanged)
  Q_PROPERTY(int loopState READ LoopState WRITE SetLoopState
    NOTIFY loopStateChanged)
  Q_PROPERTY(bool loopSupported READ LoopSupported NOTIFY capabilitiesChanged)
  Q_PROPERTY(bool shuffle READ Shuffle WRITE SetShuffle NOTIFY shuffleChanged)
  Q_PROPERTY(bool shuffleSupported READ ShuffleSupported
    NOTIFY capabilitiesChanged)

 public:
  MprisPlayer(const QString& service, QObject* parent);

  QString DbusName() const { return service_; }
  QString Identity() const { return root_.value("Identity").toString(); }
  QString DesktopEntry() const {
    return root_.value("DesktopEntry").toString();
  }
  int UniqueId() const { return unique_id_; }
  QString TrackTitle() const;
  QString TrackArtist() const;
  QStringList TrackArtists() const;
  QString TrackAlbum() const;
  QString TrackAlbumArtist() const;
  QString TrackArtUrl() const;
  QVariantMap Metadata() const { return metadata_; }
  qreal Length() const;
  bool LengthSupported() const { return metadata_.contains("mpris:length"); }
  qreal Position() const;
  void SetPosition(qreal seconds);
  bool PositionSupported() const { return player_.contains("Position"); }
  int PlaybackState() const;
  void SetPlaybackState(int state);
  bool IsPlaying() const { return PlaybackState() == MprisPlaybackState::Playing; }
  void SetIsPlaying(bool playing);
  bool CanControl() const { return player_.value("CanControl", true).toBool(); }
  bool CanPlay() const { return CanControl() && player_.value("CanPlay").toBool(); }
  bool CanPause() const {
    return CanControl() && player_.value("CanPause").toBool();
  }
  bool CanTogglePlaying() const { return IsPlaying() ? CanPause() : CanPlay(); }
  bool CanGoNext() const {
    return CanControl() && player_.value("CanGoNext").toBool();
  }
  bool CanGoPrevious() const {
    return CanControl() && player_.value("CanGoPrevious").toBool();
  }
  bool CanSeek() const { return CanControl() && player_.value("CanSeek").toBool(); }
  bool CanRaise() const { return root_.value("CanRaise").toBool(); }
  qreal Volume() const { return player_.value("Volume", 1.0).toDouble(); }
  void SetVolume(qreal volume);
  bool VolumeSupported() const { return player_.contains("Volume"); }
  int LoopState() const;
  void SetLoopState(int state);
  bool LoopSupported() const { return player_.contains("LoopStatus"); }
  bool Shuffle() const { return player_.value("Shuffle").toBool(); }
  void SetShuffle(bool shuffle);
  bool ShuffleSupported() const { return player_.contains("Shuffle"); }

  Q_INVOKABLE void play();
  Q_INVOKABLE void pause();
  Q_INVOKABLE void togglePlaying();
  Q_INVOKABLE void stop();
  Q_INVOKABLE void next();
  Q_INVOKABLE void previous();
  Q_INVOKABLE void seek(qreal offset_seconds);
  Q_INVOKABLE void raise();
  Q_INVOKABLE void quit();

 signals:
  void metadataChanged();
  void trackChanged();
  void postTrackChanged();
  void trackArtUrlChanged();
  void trackTitleChanged();
  void trackArtistChanged();
  void positionChanged();
  void playbackStateChanged();
  void capabilitiesChanged();
  void volumeChanged();
  void loopStateChanged();
  void shuffleChanged();
  void ready();

 private slots:
  void OnPropertiesChanged(const QString& iface, const QVariantMap& changed,
    const QStringList& invalidated);
  void OnSeeked(qlonglong position_us);

 private:
  void FetchAll();
  void ApplyPlayer(const QVariantMap& props, bool initial);
  void SetPlayerProperty(const QString& name, const QVariant& value);
  void Call(const QString& method, const QVariantList& args = {});

  QString service_;
  QVariantMap root_;
  QVariantMap player_;
  QVariantMap metadata_;
  int unique_id_ = 0;
  qlonglong position_us_ = 0;
  QElapsedTimer position_clock_;
};


/**
 * @brief Tracks every MPRIS player on the session bus.
 */
class Mpris : public QObject {
  Q_OBJECT
  Q_PROPERTY(panel::runtime::ObjectListModel* players READ Players CONSTANT)

 public:
  explicit Mpris(QObject* parent = nullptr);

  ObjectListModel* Players() const { return players_; }

 private slots:
  void OnNameOwnerChanged(const QString& name, const QString& old_owner,
    const QString& new_owner);

 private:
  void AddPlayer(const QString& service);
  void RemovePlayer(const QString& service);

  ObjectListModel* players_;
  QHash<QString, MprisPlayer*> by_service_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_MPRIS_H_
