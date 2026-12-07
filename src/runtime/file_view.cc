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

#include "src/runtime/file_view.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSValue>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMetaProperty>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QSaveFile>
#include <QUrl>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

namespace panel {
namespace runtime {

namespace {

QJsonValue VariantToJson(const QVariant& value);

QJsonValue VariantToJson(const QVariant& raw) {
  QVariant value = raw;
  if (value.metaType() == QMetaType::fromType<QJSValue>()) {
    value = value.value<QJSValue>().toVariant();
  }
  if (!value.isValid() || value.isNull()) return QJsonValue();

  if (value.metaType().flags() & QMetaType::PointerToQObject) {
    auto* object = value.value<QObject*>();
    if (auto* json_object = qobject_cast<JsonObject*>(object)) {
      return json_object->Serialize();
    }
    return QJsonValue();
  }

  switch (value.metaType().id()) {
    case QMetaType::QColor:
      return value.value<QColor>().name(QColor::HexArgb);
    case QMetaType::QUrl:
      return value.toUrl().toString();
    case QMetaType::QVariantMap: {
      QJsonObject object;
      const QVariantMap map = value.toMap();
      for (auto it = map.begin(); it != map.end(); ++it) {
        object.insert(it.key(), VariantToJson(it.value()));
      }
      return object;
    }
    case QMetaType::QStringList:
    case QMetaType::QVariantList: {
      QJsonArray array;
      for (const QVariant& v : value.toList()) array.append(VariantToJson(v));
      return array;
    }
    default:
      break;
  }

  if (value.canConvert<QVariantList>() &&
      value.metaType().id() != QMetaType::QString &&
      value.metaType().id() != QMetaType::QByteArray) {
    QJsonArray array;
    for (const QVariant& v : value.value<QVariantList>()) {
      array.append(VariantToJson(v));
    }
    return array;
  }

  QJsonValue json = QJsonValue::fromVariant(value);
  if (json.isNull() && value.canConvert<QString>()) {
    return value.toString();
  }
  return json;
}

// Returns the index of the first property declared after JsonObject's own.
int FirstUserProperty() {
  return JsonObject::staticMetaObject.propertyCount();
}

}  // namespace


/* ---------- JsonObject ---------- */

JsonObject::JsonObject(QObject* parent) : QObject(parent) {}

void JsonObject::componentComplete() {
  Watch();
}

void JsonObject::Watch() {
  if (watching_) return;
  watching_ = true;
  const QMetaObject* meta = metaObject();
  const int slot = staticMetaObject.indexOfSlot("OnPropertyChanged()");
  for (int i = FirstUserProperty(); i < meta->propertyCount(); ++i) {
    const QMetaProperty prop = meta->property(i);
    if (prop.hasNotifySignal()) {
      QMetaObject::connect(this, prop.notifySignalIndex(), this, slot);
    }
    if (auto* child = qobject_cast<JsonObject*>(prop.read(this)
        .value<QObject*>())) {
      child->Watch();
      connect(child, &JsonObject::changed, this, &JsonObject::changed);
    }
  }
}

void JsonObject::OnPropertyChanged() {
  emit changed();
}

QJsonObject JsonObject::Serialize() const {
  QJsonObject json;
  const QMetaObject* meta = metaObject();
  for (int i = FirstUserProperty(); i < meta->propertyCount(); ++i) {
    const QMetaProperty prop = meta->property(i);
    const QString name = QString::fromLatin1(prop.name());
    QQmlProperty qml_prop(const_cast<JsonObject*>(this), name);
    json.insert(name, VariantToJson(qml_prop.isValid() ? qml_prop.read()
      : prop.read(this)));
  }
  return json;
}

void JsonObject::Deserialize(const QJsonObject& json) {
  const QMetaObject* meta = metaObject();
  for (auto it = json.begin(); it != json.end(); ++it) {
    const int index = meta->indexOfProperty(it.key().toLatin1().constData());
    if (index < FirstUserProperty()) continue;

    const QMetaProperty prop = meta->property(index);
    QQmlProperty qml_prop(this, it.key(), qmlContext(this));
    const QVariant current = qml_prop.isValid() ? qml_prop.read()
      : prop.read(this);

    if (auto* child = qobject_cast<JsonObject*>(current.value<QObject*>())) {
      if (it.value().isObject()) child->Deserialize(it.value().toObject());
      continue;
    }
    if (VariantToJson(current) == it.value()) continue;

    const QVariant incoming = it.value().toVariant();
    const bool ok = qml_prop.isValid() ? qml_prop.write(incoming)
      : prop.write(this, incoming);
    if (!ok) {
      LOG(WARNING) << absl::StrCat("JsonObject: could not assign key '",
        it.key().toStdString(), "'.");
    }
  }
}


/* ---------- FileView ---------- */

FileView::FileView(QObject* parent) : QObject(parent) {}

void FileView::componentComplete() {
  completed_ = true;
  UpdateWatch();
  if (preload_ && !path_.isEmpty()) Load();
}

QString FileView::LocalPath() const {
  if (path_.startsWith(QLatin1String("file:"))) {
    return QUrl(path_).toLocalFile();
  }
  return path_;
}

void FileView::SetPath(const QString& path) {
  if (path_ == path) return;
  path_ = path;
  loaded_ = false;
  content_.clear();
  emit pathChanged();
  if (!completed_) return;
  UpdateWatch();
  if (preload_ && !path_.isEmpty()) Load();
}

void FileView::SetWatchChanges(bool watch) {
  if (watch_changes_ == watch) return;
  watch_changes_ = watch;
  emit watchChangesChanged();
  if (completed_) UpdateWatch();
}

void FileView::SetBlockWrites(bool block) {
  if (block_writes_ == block) return;
  block_writes_ = block;
  emit blockWritesChanged();
}

void FileView::SetAdapter(JsonObject* adapter) {
  if (adapter_ == adapter) return;
  if (adapter_) adapter_->disconnect(this);
  adapter_ = adapter;
  if (adapter_) {
    connect(adapter_, &JsonObject::changed, this, [this]() {
      if (!deserializing_) emit adapterUpdated();
    });
  }
  emit adapterChanged();
}

QString FileView::text() {
  if (!loaded_ && !path_.isEmpty()) Load();
  return QString::fromUtf8(content_);
}

QByteArray FileView::data() {
  if (!loaded_ && !path_.isEmpty()) Load();
  return content_;
}

void FileView::setText(const QString& text) {
  Write(text.toUtf8());
}

void FileView::setData(const QByteArray& data) {
  Write(data);
}

void FileView::reload() {
  Load();
}

void FileView::writeAdapter() {
  if (!adapter_) return;
  Write(QJsonDocument(adapter_->Serialize()).toJson(QJsonDocument::Indented));
}

void FileView::Load() {
  const QString local = LocalPath();
  if (local.isEmpty()) return;

  QFileInfo info(local);
  if (!info.exists()) {
    if (print_errors_) {
      LOG(INFO) << absl::StrCat("FileView: '", local.toStdString(),
        "' does not exist.");
    }
    emit loadFailed(FileViewError::FileNotFound);
    return;
  }
  if (!info.isFile() && !local.startsWith(QLatin1String("/proc/")) &&
      !local.startsWith(QLatin1String("/sys/"))) {
    emit loadFailed(FileViewError::NotAFile);
    return;
  }

  QFile file(local);
  if (!file.open(QIODevice::ReadOnly)) {
    emit loadFailed(file.error() == QFileDevice::PermissionsError
      ? FileViewError::PermissionDenied : FileViewError::Unknown);
    return;
  }
  content_ = file.readAll();
  loaded_ = true;

  if (adapter_) {
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(content_, &error);
    if (error.error == QJsonParseError::NoError && doc.isObject()) {
      deserializing_ = true;
      adapter_->Deserialize(doc.object());
      deserializing_ = false;
    } else if (print_errors_) {
      LOG(WARNING) << absl::StrCat("FileView: '", local.toStdString(),
        "' is not a valid JSON object: ", error.errorString().toStdString());
    }
  }

  emit loaded();
}

void FileView::Write(const QByteArray& data) {
  if (block_writes_) return;
  const QString local = LocalPath();
  if (local.isEmpty()) return;

  QDir().mkpath(QFileInfo(local).absolutePath());
  bool ok = false;
  if (atomic_writes_) {
    QSaveFile file(local);
    if (file.open(QIODevice::WriteOnly)) {
      file.write(data);
      ok = file.commit();
    }
  } else {
    QFile file(local);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
      ok = file.write(data) == data.size();
    }
  }

  if (!ok) {
    LOG(WARNING) << absl::StrCat("FileView: failed to write '",
      local.toStdString(), "'.");
    emit saveFailed(FileViewError::Unknown);
    return;
  }
  last_written_ = data;
  content_ = data;
  loaded_ = true;
  UpdateWatch();
  emit saved();
}

void FileView::UpdateWatch() {
  if (watcher_ != nullptr) {
    const QStringList files = watcher_->files();
    const QStringList dirs = watcher_->directories();
    if (!files.isEmpty()) watcher_->removePaths(files);
    if (!dirs.isEmpty()) watcher_->removePaths(dirs);
  }
  if (!watch_changes_ || path_.isEmpty()) return;

  if (watcher_ == nullptr) {
    watcher_ = new QFileSystemWatcher(this);
    connect(watcher_, &QFileSystemWatcher::fileChanged, this,
      &FileView::OnWatchedPathChanged);
    connect(watcher_, &QFileSystemWatcher::directoryChanged, this,
      &FileView::OnWatchedPathChanged);
  }
  const QString local = LocalPath();
  if (QFileInfo::exists(local)) {
    watcher_->addPath(local);
  } else {
    const QString dir = QFileInfo(local).absolutePath();
    if (QFileInfo::exists(dir)) watcher_->addPath(dir);
  }
}

void FileView::OnWatchedPathChanged() {
  const QString local = LocalPath();
  QFile file(local);
  QByteArray current;
  const bool exists = file.open(QIODevice::ReadOnly);
  if (exists) current = file.readAll();
  // Atomic writes replace the inode, so the watch has to be renewed.
  UpdateWatch();
  if (!exists && !loaded_) return;
  if (exists && (current == last_written_ || current == content_)) return;
  emit fileChanged();
}

}  // namespace runtime
}  // namespace panel
