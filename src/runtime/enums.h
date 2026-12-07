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

#ifndef SRC_RUNTIME_ENUMS_H_
#define SRC_RUNTIME_ENUMS_H_

#include <QObject>

namespace panel {
namespace runtime {

// Power profiles of power-profiles-daemon.
class PowerProfile : public QObject {
  Q_OBJECT

 public:
  enum Enum { PowerSaver = 0, Balanced = 1, Performance = 2 };
  Q_ENUM(Enum)
};

// org.freedesktop.UPower.Device "State" values.
class UPowerDeviceState : public QObject {
  Q_OBJECT

 public:
  enum Enum {
    Unknown = 0,
    Charging = 1,
    Discharging = 2,
    Empty = 3,
    FullyCharged = 4,
    PendingCharge = 5,
    PendingDischarge = 6,
  };
  Q_ENUM(Enum)
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_ENUMS_H_
