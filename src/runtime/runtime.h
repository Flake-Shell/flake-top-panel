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

#ifndef SRC_RUNTIME_RUNTIME_H_
#define SRC_RUNTIME_RUNTIME_H_

#include <QObject>
#include <QQmlEngine>

namespace panel {
namespace runtime {

/**
 * @brief Registers the @c Flake.Runtime and @c Flake.Backend QML modules
 *        and the image providers the shell uses.
 *
 * @details @c Flake.Runtime holds the shell runtime (windows, processes,
 *          files, IPC, notifications, media players, compositor state...).
 *          @c Flake.Backend exposes the system information handlers
 *          (audio, Bluetooth, network, battery, tray, session).
 * @param owner Parent of the long-lived objects. It must be destroyed after
 *        the engine and before the application: Qt Widgets (tray menus)
 *        are gone once the application is.
 * @param engine The engine to register image providers into.
 * @param shell_root Directory holding the shell's QML documents.
 */
void RegisterRuntime(QObject* owner, QQmlEngine& engine,
  const QString& shell_root);

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_RUNTIME_H_
