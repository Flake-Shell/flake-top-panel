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

#ifndef SRC_RUNTIME_AUDIO_H_
#define SRC_RUNTIME_AUDIO_H_

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QVariantMap>

#include "src/runtime/models.h"

namespace panel {
namespace frontend {
class VolumeControlHandler;
}  // namespace frontend

namespace runtime {

class AudioNode;

/**
 * @brief Volume and mute state of an @c AudioNode; both are writable.
 */
class AudioNodeAudio : public QObject {
  Q_OBJECT
  Q_PROPERTY(qreal volume READ Volume WRITE SetVolume NOTIFY volumeChanged)
  Q_PROPERTY(bool muted READ Muted WRITE SetMuted NOTIFY mutedChanged)

 public:
  explicit AudioNodeAudio(AudioNode* node);

  qreal Volume() const { return volume_; }
  void SetVolume(qreal volume);
  bool Muted() const { return muted_; }
  void SetMuted(bool muted);

  // Applies values reported by the backend.
  void Sync(qreal volume, bool muted);

 signals:
  void volumeChanged();
  void mutedChanged();

 private:
  AudioNode* node_;
  qreal volume_ = 0;
  bool muted_ = false;
};


/**
 * @brief A sound device or application stream.
 */
class AudioNode : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString id READ Id CONSTANT)
  Q_PROPERTY(QString name READ Name NOTIFY changed)
  Q_PROPERTY(QString description READ Description NOTIFY changed)
  Q_PROPERTY(QString nickname READ Nickname NOTIFY changed)
  Q_PROPERTY(bool isSink READ IsSink CONSTANT)
  Q_PROPERTY(bool isStream READ IsStream CONSTANT)
  Q_PROPERTY(bool ready READ Ready CONSTANT)
  Q_PROPERTY(QVariantMap properties READ Properties NOTIFY changed)
  Q_PROPERTY(panel::runtime::AudioNodeAudio* audio READ Audio CONSTANT)

 public:
  enum class Kind { kSink, kSource, kSinkInput, kSourceOutput };

  AudioNode(Kind kind, int index, frontend::VolumeControlHandler* handler,
    QObject* parent);

  QString Id() const;
  QString Name() const { return name_; }
  QString Description() const { return description_; }
  QString Nickname() const { return QString(); }
  bool IsSink() const { return kind_ == Kind::kSink ||
    kind_ == Kind::kSinkInput; }
  bool IsStream() const { return kind_ == Kind::kSinkInput ||
    kind_ == Kind::kSourceOutput; }
  bool Ready() const { return true; }
  QVariantMap Properties() const { return properties_; }
  AudioNodeAudio* Audio() const { return audio_; }
  Kind GetKind() const { return kind_; }
  int Index() const { return index_; }

  // Updates the node from a backend entry.
  void Sync(const QVariantMap& entry);
  void WriteVolume(qreal volume);
  void WriteMuted(bool muted);

 signals:
  void changed();

 private:
  Kind kind_;
  int index_;
  QPointer<frontend::VolumeControlHandler> handler_;
  QString name_;
  QString description_;
  QVariantMap properties_;
  AudioNodeAudio* audio_;
};


/**
 * @brief Sound devices and streams of the PulseAudio/PipeWire server.
 */
class AudioDevices : public QObject {
  Q_OBJECT
  Q_PROPERTY(panel::runtime::ObjectListModel* nodes READ Nodes CONSTANT)
  Q_PROPERTY(panel::runtime::AudioNode* defaultAudioSink READ DefaultSink
    NOTIFY defaultsChanged)
  Q_PROPERTY(panel::runtime::AudioNode* defaultAudioSource READ DefaultSource
    NOTIFY defaultsChanged)
  // Writing these makes the node the server's default device.
  Q_PROPERTY(panel::runtime::AudioNode* preferredDefaultAudioSink
    READ DefaultSink WRITE setDefault NOTIFY defaultsChanged)
  Q_PROPERTY(panel::runtime::AudioNode* preferredDefaultAudioSource
    READ DefaultSource WRITE setDefault NOTIFY defaultsChanged)

 public:
  explicit AudioDevices(frontend::VolumeControlHandler* handler,
    QObject* parent = nullptr);

  ObjectListModel* Nodes() const { return nodes_; }
  AudioNode* DefaultSink() const { return default_sink_; }
  AudioNode* DefaultSource() const { return default_source_; }

  Q_INVOKABLE void setDefault(panel::runtime::AudioNode* node);

 signals:
  void defaultsChanged();

 private:
  void Sync(AudioNode::Kind kind, const QVariantList& entries);

  QPointer<frontend::VolumeControlHandler> handler_;
  ObjectListModel* nodes_;
  QHash<QString, AudioNode*> by_id_;
  QPointer<AudioNode> default_sink_;
  QPointer<AudioNode> default_source_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_AUDIO_H_
