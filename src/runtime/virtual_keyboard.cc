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

#include "src/runtime/virtual_keyboard.h"

#include <sys/mman.h>
#include <unistd.h>

#include <QGuiApplication>
#include <QList>

#include "absl/log/log.h"

namespace panel {
namespace runtime {

namespace {

constexpr int kManagerVersion = 1;
constexpr uint32_t kKeymapFormatXkbV1 = 1;
constexpr uint32_t kKeyReleased = 0;
constexpr uint32_t kKeyPressed = 1;

// The compositor compiles it, resolving the includes from its own XKB data.
constexpr char kKeymap[] =
  "xkb_keymap {\n"
  "  xkb_keycodes { include \"evdev+aliases(qwerty)\" };\n"
  "  xkb_types { include \"complete\" };\n"
  "  xkb_compatibility { include \"complete\" };\n"
  "  xkb_symbols { include \"pc+us+inet(evdev)\" };\n"
  "};\n";

// KEY_MAX in linux/input-event-codes.h.
constexpr int kMaxKeycode = 0x2ff;

// A file holding the keymap, as the keymap request wants it.
int KeymapFd() {
  const int fd = memfd_create("flake-top-panel-keymap", MFD_CLOEXEC);
  if (fd < 0) return -1;
  // The size sent includes the terminating NUL.
  const ssize_t size = sizeof(kKeymap);
  if (write(fd, kKeymap, size) != size) {
    close(fd);
    return -1;
  }
  return fd;
}

}  // namespace


VirtualKeyboardManager::VirtualKeyboardManager()
    : QWaylandClientExtensionTemplate<VirtualKeyboardManager>(
        kManagerVersion) {
  initialize();
}


// The protocol has no request to destroy the manager.
VirtualKeyboardManager::~VirtualKeyboardManager() = default;


/* ---------- VirtualKeyboard ---------- */


VirtualKeyboard::VirtualKeyboard(QObject* parent)
    : QObject(parent), manager_(std::make_unique<VirtualKeyboardManager>()) {
  connect(manager_.get(), &QWaylandClientExtension::activeChanged, this,
    [this]() {
      if (!manager_->isActive()) {
        // Its keyboard went with it.
        keyboard_.reset();
        held_.clear();
      }
      emit availableChanged();
    });
  clock_.start();
}


VirtualKeyboard::~VirtualKeyboard() {
  releaseAll();
  if (keyboard_) keyboard_->destroy();
}


bool VirtualKeyboard::Available() const { return manager_->isActive(); }


/**
 * @brief Creates the virtual keyboard on the first key.
 *
 * @return (bool) Whether there is a keyboard to type with.
 */

bool VirtualKeyboard::EnsureKeyboard() {
  if (keyboard_) return true;
  if (!manager_->isActive()) {
    LOG(WARNING) << "The compositor offers no zwp_virtual_keyboard_manager_v1;"
      " the on-screen keyboard cannot type.";
    return false;
  }
  auto* app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
  wl_seat* seat = app != nullptr ? app->seat() : nullptr;
  if (seat == nullptr) return false;

  const int fd = KeymapFd();
  if (fd < 0) {
    LOG(ERROR) << "Could not write the on-screen keyboard's keymap.";
    return false;
  }
  keyboard_ = std::make_unique<QtWayland::zwp_virtual_keyboard_v1>(
    manager_->create_virtual_keyboard(seat));
  keyboard_->keymap(kKeymapFormatXkbV1, fd, sizeof(kKeymap));
  close(fd);
  return true;
}


void VirtualKeyboard::SendKey(int keycode, bool pressed) {
  if (keycode <= 0 || keycode > kMaxKeycode || !EnsureKeyboard()) return;
  keyboard_->key(static_cast<uint32_t>(clock_.elapsed()),
    static_cast<uint32_t>(keycode), pressed ? kKeyPressed : kKeyReleased);
}


void VirtualKeyboard::press(int keycode) {
  SendKey(keycode, true);
  if (keyboard_) held_.insert(keycode);
}


void VirtualKeyboard::release(int keycode) {
  SendKey(keycode, false);
  held_.remove(keycode);
}


void VirtualKeyboard::releaseAll() {
  if (!keyboard_) return;
  const QList<int> held = held_.values();
  for (int keycode : held) release(keycode);
}

}  // namespace runtime
}  // namespace panel
