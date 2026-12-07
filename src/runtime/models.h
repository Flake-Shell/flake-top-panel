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

#ifndef SRC_RUNTIME_MODELS_H_
#define SRC_RUNTIME_MODELS_H_

#include <QAbstractListModel>
#include <QList>
#include <QObject>
#include <QVariant>

namespace panel {
namespace runtime {

/**
 * @brief A list model of QObjects that also exposes them as @c values.
 *
 * @details Used for every live collection (players, notifications, menu
 *          entries...). Delegates see each object as @c modelData.
 */
class ObjectListModel : public QAbstractListModel {
  Q_OBJECT
  Q_PROPERTY(QList<QObject*> values READ Values NOTIFY valuesChanged)
  Q_PROPERTY(int count READ Count NOTIFY valuesChanged)

 public:
  explicit ObjectListModel(QObject* parent = nullptr)
    : QAbstractListModel(parent) {}

  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  QList<QObject*> Values() const { return objects_; }
  int Count() const { return static_cast<int>(objects_.size()); }

  void Append(QObject* object);
  void Insert(int index, QObject* object);
  void Remove(QObject* object);
  // Replaces the content, keeping rows of objects present in both lists.
  void Set(const QList<QObject*>& objects);

  Q_INVOKABLE int indexOf(QObject* object) const {
    return static_cast<int>(objects_.indexOf(object));
  }

 signals:
  void valuesChanged();
  void objectInsertedPost(QObject* object, int index);
  void objectRemovedPost(QObject* object, int index);

 private:
  QList<QObject*> objects_;
};


/**
 * @brief A list model fed from a JS array, updated by diffing so that
 *        delegates of unchanged entries are kept alive.
 */
class ScriptModel : public QAbstractListModel {
  Q_OBJECT
  Q_PROPERTY(QVariant values READ Values WRITE SetValues
    NOTIFY valuesChanged)
  Q_PROPERTY(QString objectProp READ ObjectProp WRITE SetObjectProp
    NOTIFY objectPropChanged)

 public:
  explicit ScriptModel(QObject* parent = nullptr)
    : QAbstractListModel(parent) {}

  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  QVariant Values() const { return QVariant::fromValue(values_); }
  void SetValues(const QVariant& values);
  QString ObjectProp() const { return object_prop_; }
  void SetObjectProp(const QString& prop);

 signals:
  void valuesChanged();
  void objectPropChanged();

 private:
  bool Same(const QVariant& a, const QVariant& b) const;

  QVariantList values_;
  QString object_prop_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_MODELS_H_
