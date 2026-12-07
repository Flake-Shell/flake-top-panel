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

#ifndef SRC_RUNTIME_GLOBAL_ACCEL_H_
#define SRC_RUNTIME_GLOBAL_ACCEL_H_

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>

namespace panel {
namespace runtime {

class GlobalShortcut;

/**
 * @brief Asks the compositor for the keys of GlobalShortcuts, through
 *        org.kde.kglobalaccel (KGlobalAccel).
 *
 * @details FlakeWM and KWin serve it. Each shortcut is an action of the
 *          "flake-top-panel" component; its key is the default, and the
 *          compositor's own setting for the action wins once it has one.
 *          Registering is a request: a key already taken is refused by the
 *          compositor, and the shortcut then only works over IPC.
 *
 *          A bare modifier ("Meta") is a valid key: FlakeWM triggers it
 *          when the modifier is pressed and released on its own.
 */
class GlobalAccel : public QObject {
  Q_OBJECT

 public:
  static GlobalAccel* Instance();

  /** Registers @p shortcut with its key; does nothing when it has none. */
  void Register(GlobalShortcut* shortcut);
  /** Gives the shortcut's key back to the compositor. */
  void Unregister(GlobalShortcut* shortcut);

  /**
   * @brief Reads a key such as "Meta+Shift+S", "Ctrl+Alt+T" or a bare
   *        "Meta" into a Qt key combination; 0 when it cannot be read.
   */
  static int ParseKey(const QString& key);

 private slots:
  void OnPressed(const QString& component, const QString& action,
    qlonglong timestamp);

 private:
  explicit GlobalAccel(QObject* parent = nullptr);
  ~GlobalAccel() override;

  bool Available();
  void ConnectComponent();

  bool checked_ = false;
  bool available_ = false;
  bool component_connected_ = false;
  QHash<QString, QPointer<GlobalShortcut>> shortcuts_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_GLOBAL_ACCEL_H_
