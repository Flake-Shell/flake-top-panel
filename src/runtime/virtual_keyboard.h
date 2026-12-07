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

#ifndef SRC_RUNTIME_VIRTUAL_KEYBOARD_H_
#define SRC_RUNTIME_VIRTUAL_KEYBOARD_H_

#include <memory>

#include <QElapsedTimer>
#include <QObject>
#include <QSet>
#include <QtWaylandClient/QWaylandClientExtension>

#include "qwayland-virtual-keyboard-unstable-v1.h"

namespace panel {
namespace runtime {

class VirtualKeyboardManager
    : public QWaylandClientExtensionTemplate<VirtualKeyboardManager>,
      public QtWayland::zwp_virtual_keyboard_manager_v1 {
  Q_OBJECT

 public:
  VirtualKeyboardManager();
  ~VirtualKeyboardManager() override;
};


/**
 * @brief Types keys as a keyboard of its own, for the @c VirtualKeyboard QML
 *        singleton (the on-screen keyboard).
 *
 * @details Uses zwp_virtual_keyboard_v1, which wlroots compositors such as
 *          FlakeWM offer. Keys are Linux evdev key codes
 *          (linux/input-event-codes.h) and are read with a US layout; the
 *          compositor turns Shift, Ctrl and Alt presses into modifiers.
 */
class VirtualKeyboard : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool available READ Available NOTIFY availableChanged)

 public:
  explicit VirtualKeyboard(QObject* parent = nullptr);
  ~VirtualKeyboard() override;

  bool Available() const;

  Q_INVOKABLE void press(int keycode);
  Q_INVOKABLE void release(int keycode);
  /** Releases every key this keyboard holds down. */
  Q_INVOKABLE void releaseAll();

 signals:
  void availableChanged();

 private:
  bool EnsureKeyboard();
  void SendKey(int keycode, bool pressed);

  std::unique_ptr<VirtualKeyboardManager> manager_;
  std::unique_ptr<QtWayland::zwp_virtual_keyboard_v1> keyboard_;
  QSet<int> held_;
  QElapsedTimer clock_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_VIRTUAL_KEYBOARD_H_
