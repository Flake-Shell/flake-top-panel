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

#include "src/runtime/audio.h"

#include <QSet>

#include "src/components/volume_control/volume_control_handler.h"

namespace panel {
namespace runtime {

namespace {

const char* KindPrefix(AudioNode::Kind kind) {
  switch (kind) {
    case AudioNode::Kind::kSink: return "sink";
    case AudioNode::Kind::kSource: return "source";
    case AudioNode::Kind::kSinkInput: return "sink-input";
    case AudioNode::Kind::kSourceOutput: return "source-output";
  }
  return "node";
}

}  // namespace


/* ---------- AudioNodeAudio ---------- */

AudioNodeAudio::AudioNodeAudio(AudioNode* node) : QObject(node), node_(node) {}

void AudioNodeAudio::SetVolume(qreal volume) {
  if (qIsNaN(volume)) return;
  volume = qMax<qreal>(0.0, volume);
  if (qFuzzyCompare(volume_ + 1, volume + 1)) return;
  volume_ = volume;
  emit volumeChanged();
  node_->WriteVolume(volume);
}

void AudioNodeAudio::SetMuted(bool muted) {
  if (muted_ == muted) return;
  muted_ = muted;
  emit mutedChanged();
  node_->WriteMuted(muted);
}

void AudioNodeAudio::Sync(qreal volume, bool muted) {
  // The backend reports whole percents; ignore echoes of our own writes.
  if (qAbs(volume - volume_) >= 0.005) {
    volume_ = volume;
    emit volumeChanged();
  }
  if (muted != muted_) {
    muted_ = muted;
    emit mutedChanged();
  }
}


/* ---------- AudioNode ---------- */

AudioNode::AudioNode(Kind kind, int index,
    frontend::VolumeControlHandler* handler, QObject* parent)
    : QObject(parent), kind_(kind), index_(index), handler_(handler),
      audio_(new AudioNodeAudio(this)) {}

QString AudioNode::Id() const {
  return QStringLiteral("%1:%2").arg(QLatin1String(KindPrefix(kind_)))
    .arg(index_);
}

void AudioNode::Sync(const QVariantMap& entry) {
  const QString name = entry.value("name").toString();
  const QString description = entry.value("description").toString();
  QVariantMap properties;
  properties.insert("node.name", name);
  if (IsStream()) {
    properties.insert("application.name", name);
    properties.insert("application.icon-name", entry.value("icon_name"));
    properties.insert("media.name", entry.value("media_name"));
  }
  if (name != name_ || description != description_ ||
      properties != properties_) {
    name_ = name;
    description_ = description.isEmpty() ? name : description;
    properties_ = properties;
    emit changed();
  }
  audio_->Sync(entry.value("volume").toDouble() / 100.0,
    entry.value("muted").toBool());
}

void AudioNode::WriteVolume(qreal volume) {
  if (!handler_) return;
  const int percent = qRound(volume * 100);
  switch (kind_) {
    case Kind::kSink: handler_->setSinkVolume(index_, percent); break;
    case Kind::kSource: handler_->setSourceVolume(index_, percent); break;
    case Kind::kSinkInput: handler_->setSinkInputVolume(index_, percent); break;
    case Kind::kSourceOutput:
      handler_->setSourceOutputVolume(index_, percent);
      break;
  }
}

void AudioNode::WriteMuted(bool muted) {
  if (!handler_) return;
  switch (kind_) {
    case Kind::kSink: handler_->setSinkMute(index_, muted); break;
    case Kind::kSource: handler_->setSourceMute(index_, muted); break;
    case Kind::kSinkInput: handler_->setSinkInputMute(index_, muted); break;
    case Kind::kSourceOutput: handler_->setSourceOutputMute(index_, muted);
      break;
  }
}


/* ---------- AudioDevices ---------- */

AudioDevices::AudioDevices(frontend::VolumeControlHandler* handler,
    QObject* parent)
    : QObject(parent), handler_(handler), nodes_(new ObjectListModel(this)) {
  if (handler == nullptr) return;
  auto sync_sinks = [this]() {
    Sync(AudioNode::Kind::kSink, handler_->GetSinks());
  };
  auto sync_sources = [this]() {
    Sync(AudioNode::Kind::kSource, handler_->GetSources());
  };
  auto sync_inputs = [this]() {
    Sync(AudioNode::Kind::kSinkInput, handler_->GetSinkInputs());
  };
  auto sync_outputs = [this]() {
    Sync(AudioNode::Kind::kSourceOutput, handler_->GetSourceOutputs());
  };
  connect(handler, &frontend::VolumeControlHandler::SinksChanged, this,
    sync_sinks);
  connect(handler, &frontend::VolumeControlHandler::SourcesChanged, this,
    sync_sources);
  connect(handler, &frontend::VolumeControlHandler::SinkInputsChanged, this,
    sync_inputs);
  connect(handler, &frontend::VolumeControlHandler::SourceOutputsChanged,
    this, sync_outputs);
  sync_sinks();
  sync_sources();
  sync_inputs();
  sync_outputs();
}

void AudioDevices::Sync(AudioNode::Kind kind, const QVariantList& entries) {
  QSet<QString> seen;
  AudioNode* new_default = nullptr;
  for (const QVariant& value : entries) {
    const QVariantMap entry = value.toMap();
    // Monitors of output devices are not microphones.
    if (kind == AudioNode::Kind::kSource &&
        entry.value("name").toString().endsWith(QLatin1String(".monitor"))) {
      continue;
    }
    const int index = entry.value("index").toInt();
    const QString id = QStringLiteral("%1:%2").arg(
      QLatin1String(KindPrefix(kind))).arg(index);
    AudioNode* node = by_id_.value(id);
    if (node == nullptr) {
      node = new AudioNode(kind, index, handler_, this);
      node->Sync(entry);
      by_id_.insert(id, node);
      nodes_->Append(node);
    } else {
      node->Sync(entry);
    }
    seen.insert(id);
    if (entry.value("is_default").toBool()) new_default = node;
  }

  const QString prefix = QLatin1String(KindPrefix(kind)) + QLatin1Char(':');
  for (auto it = by_id_.begin(); it != by_id_.end();) {
    if (it.key().startsWith(prefix) && !seen.contains(it.key())) {
      nodes_->Remove(it.value());
      it.value()->deleteLater();
      it = by_id_.erase(it);
    } else {
      ++it;
    }
  }

  if (kind == AudioNode::Kind::kSink && new_default != default_sink_) {
    default_sink_ = new_default;
    emit defaultsChanged();
  } else if (kind == AudioNode::Kind::kSource &&
      new_default != default_source_) {
    default_source_ = new_default;
    emit defaultsChanged();
  }
}

void AudioDevices::setDefault(AudioNode* node) {
  if (node == nullptr || !handler_) return;
  if (node->GetKind() == AudioNode::Kind::kSink) {
    handler_->setDefaultSink(node->Name());
  } else if (node->GetKind() == AudioNode::Kind::kSource) {
    handler_->setDefaultSource(node->Name());
  }
}

}  // namespace runtime
}  // namespace panel
