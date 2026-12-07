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

#ifndef SRC_RUNTIME_FLAKE_WM_H_
#define SRC_RUNTIME_FLAKE_WM_H_

#include <optional>

#include <QDBusConnection>
#include <QObject>
#include <QString>
#include <QStringList>

namespace panel {
namespace runtime {

/**
 * @brief The night mode and screen dimming of the FlakeWM compositor, for
 *        the @c FlakeWm QML singleton.
 *
 * @details Talks to FlakeWM over the session bus:
 *          @c top.gxde.Wlcom.NightMode for the night mode, and the
 *          per-screen software brightness (a multiplier on the gamma ramp,
 *          what hyprsunset calls gamma) through @c top.gxde.Wlcom.Screen.
 *          FlakeWM keeps both across restarts. Every call is asynchronous;
 *          while one is in flight, further requests only replace the value
 *          sent next, so dragging a slider does not queue calls.
 *          Outside FlakeWM the @c *Available properties stay @c false.
 */
class FlakeWm : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool nightModeAvailable READ NightModeAvailable
    NOTIFY nightModeChanged)
  Q_PROPERTY(bool nightModeEnabled READ NightModeEnabled
    NOTIFY nightModeChanged)
  Q_PROPERTY(int nightModeTemperature READ NightModeTemperature
    NOTIFY nightModeChanged)
  Q_PROPERTY(int minTemperature READ MinTemperature CONSTANT)
  Q_PROPERTY(int maxTemperature READ MaxTemperature CONSTANT)
  Q_PROPERTY(bool brightnessAvailable READ BrightnessAvailable
    NOTIFY brightnessChanged)
  Q_PROPERTY(int brightness READ Brightness NOTIFY brightnessChanged)

 public:
  explicit FlakeWm(QObject* parent = nullptr);

  bool NightModeAvailable() const { return night_mode_available_; }
  bool NightModeEnabled() const { return night_mode_enabled_; }
  int NightModeTemperature() const { return night_mode_temperature_; }
  static int MinTemperature();
  static int MaxTemperature();
  bool BrightnessAvailable() const { return !outputs_.isEmpty(); }
  int Brightness() const { return brightness_; }

  Q_INVOKABLE void setNightModeEnabled(bool enabled);
  /** Clamped to [minTemperature, maxTemperature] kelvin. */
  Q_INVOKABLE void setNightModeTemperature(int kelvin);
  /** Sets every screen's software brightness, clamped to [0, 100]. */
  Q_INVOKABLE void setBrightness(int percent);
  /** Reads the state again. */
  Q_INVOKABLE void refresh();

 signals:
  void nightModeChanged();
  void brightnessChanged();

 private slots:
  void OnNightModeChanged(bool enabled, uint temperature);

 private:
  // The value to send once the call in flight, if any, returns.
  template <typename T>
  struct Outbox {
    std::optional<T> pending;
    bool in_flight = false;
  };

  void RefreshNightMode();
  void RefreshOutputs();
  void SetNightModeAvailable(bool available);
  void FlushEnabled();
  void FlushTemperature();
  void FlushBrightness();

  QDBusConnection bus_;
  bool night_mode_available_ = false;
  bool night_mode_enabled_ = false;
  int night_mode_temperature_ = 4500;
  QStringList outputs_;
  int brightness_ = 100;
  Outbox<bool> enabled_outbox_;
  Outbox<int> temperature_outbox_;
  Outbox<int> brightness_outbox_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_FLAKE_WM_H_
