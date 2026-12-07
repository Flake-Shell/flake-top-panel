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

#ifndef SRC_RUNTIME_SCOPE_H_
#define SRC_RUNTIME_SCOPE_H_

#include <QList>
#include <QObject>
#include <QQmlListProperty>
#include <QtQml/qqmlregistration.h>

namespace panel {
namespace runtime {

/**
 * @brief A non-visual container object for QML.
 *
 * @details Holds arbitrary child objects through its default @c data
 *          property, so QML documents can nest timers, processes, windows
 *          and connections without needing an @c Item. Registered to QML as
 *          both @c Scope and @c Singleton (the base type of every singleton
 *          service of the shell).
 */
class Scope : public QObject {
  Q_OBJECT
  Q_PROPERTY(QQmlListProperty<QObject> data READ Data)
  Q_CLASSINFO("DefaultProperty", "data")

 public:
  explicit Scope(QObject* parent = nullptr) : QObject(parent) {}

  QQmlListProperty<QObject> Data() {
    return QQmlListProperty<QObject>(this, &children_, &Append, &Count, &At,
      &Clear);
  }

 private:
  static void Append(QQmlListProperty<QObject>* list, QObject* object) {
    if (object == nullptr) return;
    auto* self = static_cast<Scope*>(list->object);
    // Give plain QObjects an owner so they live as long as the scope.
    if (object->parent() == nullptr) object->setParent(self);
    static_cast<QList<QObject*>*>(list->data)->append(object);
  }
  static qsizetype Count(QQmlListProperty<QObject>* list) {
    return static_cast<QList<QObject*>*>(list->data)->size();
  }
  static QObject* At(QQmlListProperty<QObject>* list, qsizetype index) {
    return static_cast<QList<QObject*>*>(list->data)->at(index);
  }
  static void Clear(QQmlListProperty<QObject>* list) {
    static_cast<QList<QObject*>*>(list->data)->clear();
  }

  QList<QObject*> children_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_SCOPE_H_
