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

#include "src/runtime/models.h"

#include <QJSValue>

namespace panel {
namespace runtime {

namespace {
constexpr int kModelDataRole = Qt::UserRole + 1;

QVariant Unwrap(const QVariant& value) {
  if (value.metaType() == QMetaType::fromType<QJSValue>()) {
    const QJSValue js = value.value<QJSValue>();
    if (js.isQObject()) return QVariant::fromValue(js.toQObject());
    return js.toVariant();
  }
  return value;
}
}  // namespace


/* ---------- ObjectListModel ---------- */

int ObjectListModel::rowCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : static_cast<int>(objects_.size());
}

QVariant ObjectListModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || index.row() >= objects_.size()) return {};
  if (role == kModelDataRole || role == Qt::DisplayRole) {
    return QVariant::fromValue(objects_.at(index.row()));
  }
  return {};
}

QHash<int, QByteArray> ObjectListModel::roleNames() const {
  return {{kModelDataRole, "modelData"}};
}

void ObjectListModel::Append(QObject* object) {
  Insert(static_cast<int>(objects_.size()), object);
}

void ObjectListModel::Insert(int index, QObject* object) {
  if (object == nullptr || objects_.contains(object)) return;
  index = qBound(0, index, static_cast<int>(objects_.size()));
  beginInsertRows(QModelIndex(), index, index);
  objects_.insert(index, object);
  endInsertRows();
  emit valuesChanged();
  emit objectInsertedPost(object, index);
}

void ObjectListModel::Remove(QObject* object) {
  const int index = static_cast<int>(objects_.indexOf(object));
  if (index < 0) return;
  beginRemoveRows(QModelIndex(), index, index);
  objects_.removeAt(index);
  endRemoveRows();
  emit valuesChanged();
  emit objectRemovedPost(object, index);
}

void ObjectListModel::Set(const QList<QObject*>& objects) {
  for (int i = static_cast<int>(objects_.size()) - 1; i >= 0; --i) {
    if (!objects.contains(objects_.at(i))) Remove(objects_.at(i));
  }
  for (int i = 0; i < objects.size(); ++i) {
    if (!objects_.contains(objects.at(i))) Insert(i, objects.at(i));
  }
}


/* ---------- ScriptModel ---------- */

int ScriptModel::rowCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : static_cast<int>(values_.size());
}

QVariant ScriptModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || index.row() >= values_.size()) return {};
  if (role == kModelDataRole || role == Qt::DisplayRole) {
    return values_.at(index.row());
  }
  return {};
}

QHash<int, QByteArray> ScriptModel::roleNames() const {
  return {{kModelDataRole, "modelData"}};
}

void ScriptModel::SetObjectProp(const QString& prop) {
  if (object_prop_ == prop) return;
  object_prop_ = prop;
  emit objectPropChanged();
}

bool ScriptModel::Same(const QVariant& a, const QVariant& b) const {
  if (!object_prop_.isEmpty()) {
    const QVariantMap ma = a.toMap();
    const QVariantMap mb = b.toMap();
    if (ma.contains(object_prop_) && mb.contains(object_prop_)) {
      return ma.value(object_prop_) == mb.value(object_prop_);
    }
  }
  return a == b;
}

void ScriptModel::SetValues(const QVariant& raw) {
  QVariantList incoming;
  const QVariant value = Unwrap(raw);
  if (value.canConvert<QVariantList>()) {
    for (const QVariant& v : value.value<QVariantList>()) {
      incoming.append(Unwrap(v));
    }
  }

  // Walk both lists, removing stale rows and inserting new ones in place.
  int i = 0;
  for (const QVariant& item : incoming) {
    if (i < values_.size() && Same(values_.at(i), item)) {
      values_[i] = item;
      ++i;
      continue;
    }
    int found = -1;
    for (int j = i + 1; j < values_.size(); ++j) {
      if (Same(values_.at(j), item)) {
        found = j;
        break;
      }
    }
    if (found != -1) {
      beginRemoveRows(QModelIndex(), i, found - 1);
      values_.erase(values_.begin() + i, values_.begin() + found);
      endRemoveRows();
      values_[i] = item;
      ++i;
    } else {
      beginInsertRows(QModelIndex(), i, i);
      values_.insert(i, item);
      endInsertRows();
      ++i;
    }
  }
  if (i < values_.size()) {
    beginRemoveRows(QModelIndex(), i, static_cast<int>(values_.size()) - 1);
    values_.erase(values_.begin() + i, values_.end());
    endRemoveRows();
  }
  emit valuesChanged();
}

}  // namespace runtime
}  // namespace panel
