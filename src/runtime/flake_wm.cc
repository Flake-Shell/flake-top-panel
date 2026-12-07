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

#include "src/runtime/flake_wm.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <utility>

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QJsonDocument>
#include <QJsonObject>

#include "absl/log/log.h"
#include "src/utils/dbus_def.h"

namespace panel {
namespace runtime {

namespace {

constexpr int kMinTemperature = 1000;
constexpr int kMaxTemperature = 6500;

QDBusMessage NightModeCall(const QString& method) {
  return QDBusMessage::createMethodCall(
    QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_SERVICE),
    QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_PATH),
    QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_INTERFACE), method);
}

bool IsError(const QDBusMessage& reply) {
  return reply.type() == QDBusMessage::ErrorMessage;
}

void Call(const QDBusConnection& bus, const QDBusMessage& message,
    QObject* context, std::function<void(const QDBusMessage&)> done) {
  auto* watcher = new QDBusPendingCallWatcher(bus.asyncCall(message),
    context);
  QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context,
    [watcher, method = message.member(), done = std::move(done)]() {
      watcher->deleteLater();
      const QDBusMessage reply = watcher->reply();
      if (IsError(reply)) {
        LOG(WARNING) << "FlakeWM " << method.toStdString() << " failed: "
          << reply.errorMessage().toStdString();
      }
      done(reply);
    });
}

}  // namespace


/**
 * @brief Watches for FlakeWM on the session bus.
 *
 * @param parent (QObject*) The parent QObject.
 */

FlakeWm::FlakeWm(QObject* parent)
    : QObject(parent), bus_(QDBusConnection::sessionBus()) {
  bus_.connect(QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_SERVICE),
    QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_PATH),
    QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_INTERFACE),
    QStringLiteral("Changed"), this, SLOT(OnNightModeChanged(bool, uint)));

  auto* watcher = new QDBusServiceWatcher(this);
  watcher->setConnection(bus_);
  watcher->setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
  watcher->addWatchedService(QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_SERVICE));
  watcher->addWatchedService(QStringLiteral(DBUS_FLAKEWM_SCREEN_SERVICE));
  connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
    [this](const QString& service, const QString&, const QString& owner) {
      if (service == QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_SERVICE)) {
        if (owner.isEmpty()) {
          SetNightModeAvailable(false);
        } else {
          RefreshNightMode();
        }
      } else {
        RefreshOutputs();
      }
    });

  const QDBusConnectionInterface* daemon = bus_.interface();
  night_mode_available_ = daemon != nullptr && daemon->isServiceRegistered(
    QStringLiteral(DBUS_FLAKEWM_NIGHT_MODE_SERVICE)).value();
  refresh();
}


int FlakeWm::MinTemperature() {
  return kMinTemperature;
}


int FlakeWm::MaxTemperature() {
  return kMaxTemperature;
}


void FlakeWm::refresh() {
  RefreshNightMode();
  RefreshOutputs();
}

/* ---------- Night mode ---------- */

void FlakeWm::RefreshNightMode() {
  Call(bus_, NightModeCall(QStringLiteral("GetEnabled")), this,
    [this](const QDBusMessage& reply) {
      if (IsError(reply) || reply.arguments().isEmpty()) {
        SetNightModeAvailable(false);
        return;
      }

      if (!enabled_outbox_.in_flight && !enabled_outbox_.pending) {
        night_mode_enabled_ = reply.arguments().first().toBool();
      }

      SetNightModeAvailable(true);
      emit nightModeChanged();
    });
  Call(bus_, NightModeCall(QStringLiteral("GetTemperature")), this,
    [this](const QDBusMessage& reply) {
      if (IsError(reply) || reply.arguments().isEmpty() ||
          temperature_outbox_.in_flight || temperature_outbox_.pending) {
        return;
      }

      night_mode_temperature_ = reply.arguments().first().toInt();
      emit nightModeChanged();
    });
}


void FlakeWm::SetNightModeAvailable(bool available) {
  if (night_mode_available_ == available) {
    return;
  }

  night_mode_available_ = available;
  emit nightModeChanged();
}


void FlakeWm::OnNightModeChanged(bool enabled, uint temperature) {
  if (!enabled_outbox_.in_flight && !enabled_outbox_.pending) {
    night_mode_enabled_ = enabled;
  }

  if (!temperature_outbox_.in_flight && !temperature_outbox_.pending) {
    night_mode_temperature_ = static_cast<int>(temperature);
  }

  SetNightModeAvailable(true);
  emit nightModeChanged();
}


void FlakeWm::setNightModeEnabled(bool enabled) {
  if (!night_mode_available_) {
    return;
  }
  night_mode_enabled_ = enabled;
  enabled_outbox_.pending = enabled;
  emit nightModeChanged();
  FlushEnabled();
}


void FlakeWm::FlushEnabled() {
  if (enabled_outbox_.in_flight || !enabled_outbox_.pending) {
    return;
  }

  QDBusMessage message = NightModeCall(QStringLiteral("SetEnabled"));
  message << *enabled_outbox_.pending;
  enabled_outbox_.pending.reset();
  enabled_outbox_.in_flight = true;
  Call(bus_, message, this, [this](const QDBusMessage& reply) {
    enabled_outbox_.in_flight = false;
    if (enabled_outbox_.pending) {
      FlushEnabled();
    } else if (IsError(reply)) {
      RefreshNightMode();
    }
  });
}


void FlakeWm::setNightModeTemperature(int kelvin) {
  if (!night_mode_available_) {
    return;
  }

  kelvin = std::clamp(kelvin, kMinTemperature, kMaxTemperature);
  if (kelvin == night_mode_temperature_ && !temperature_outbox_.in_flight) {
    return;
  }

  night_mode_temperature_ = kelvin;
  temperature_outbox_.pending = kelvin;
  emit nightModeChanged();
  FlushTemperature();
}


void FlakeWm::FlushTemperature() {
  if (temperature_outbox_.in_flight || !temperature_outbox_.pending) {
    return;
  }

  QDBusMessage message = NightModeCall(QStringLiteral("SetTemperature"));
  message << static_cast<uint>(*temperature_outbox_.pending);
  temperature_outbox_.pending.reset();
  temperature_outbox_.in_flight = true;
  Call(bus_, message, this, [this](const QDBusMessage& reply) {
    temperature_outbox_.in_flight = false;
    if (temperature_outbox_.pending) {
      FlushTemperature();
    } else if (IsError(reply)) {
      RefreshNightMode();
    }
  });
}


/* ---------- Screen brightness ---------- */


/**
 * @brief Lists the screens and reads the first one's software brightness.
 *
 * @details FlakeWM sends no signal when the brightness changes, so the value
 *          is read when FlakeWM appears and kept in step by our own calls.
 */

void FlakeWm::RefreshOutputs() {
  const QDBusMessage message = QDBusMessage::createMethodCall(
    QStringLiteral(DBUS_FLAKEWM_OUTPUT_SERVICE),
    QStringLiteral(DBUS_FLAKEWM_OUTPUT_PATH),
    QStringLiteral(DBUS_FLAKEWM_OUTPUT_INTERFACE),
    QStringLiteral("ListAllOutputs"));
  Call(bus_, message, this, [this](const QDBusMessage& reply) {
    QStringList outputs;
    int brightness = brightness_;
    bool first = true;
    if (!IsError(reply) && !reply.arguments().isEmpty()) {
      // a(ss): the screen's name and its configuration as JSON.
      const auto list = reply.arguments().first().value<QDBusArgument>();
      list.beginArray();
      while (!list.atEnd()) {
        QString name;
        QString config;
        list.beginStructure();
        list >> name >> config;
        list.endStructure();
        const QJsonObject json =
          QJsonDocument::fromJson(config.toUtf8()).object();
        if (!json.value(QStringLiteral("enabled")).toBool(true)) {
          continue;
        }
        outputs.append(name);
        if (first && json.contains(QStringLiteral("brightness"))) {
          brightness = json.value(QStringLiteral("brightness")).toInt();
          first = false;
        }
      }
      list.endArray();
    }
    outputs_ = outputs;
    if (!brightness_outbox_.in_flight && !brightness_outbox_.pending) {
      brightness_ = brightness;
    }
    emit brightnessChanged();
  });
}


void FlakeWm::setBrightness(int percent) {
  if (outputs_.isEmpty()) {
    return;
  }
  percent = std::clamp(percent, 0, 100);
  brightness_ = percent;
  brightness_outbox_.pending = percent;
  emit brightnessChanged();
  FlushBrightness();
}


void FlakeWm::FlushBrightness() {
  if (brightness_outbox_.in_flight || !brightness_outbox_.pending) {
    return;
  }
  const int percent = *brightness_outbox_.pending;
  brightness_outbox_.pending.reset();
  brightness_outbox_.in_flight = true;

  // Done once every screen has answered.
  auto remaining = std::make_shared<int>(outputs_.size());
  auto failed = std::make_shared<bool>(false);
  for (const QString& output : outputs_) {
    QDBusMessage message = QDBusMessage::createMethodCall(
      QStringLiteral(DBUS_FLAKEWM_SCREEN_SERVICE),
      QStringLiteral(DBUS_FLAKEWM_SCREEN_PATH),
      QStringLiteral(DBUS_FLAKEWM_SCREEN_INTERFACE),
      QStringLiteral("SetScreenBrightness"));
    message << output << percent;
    Call(bus_, message, this,
      [this, remaining, failed](const QDBusMessage& reply) {
        *failed = *failed || IsError(reply);
        if (--*remaining > 0) {
          return;
        }
        brightness_outbox_.in_flight = false;
        if (brightness_outbox_.pending) {
          FlushBrightness();
        } else if (*failed) {
          // A screen went away or the list is stale.
          RefreshOutputs();
        }
      });
  }
}

}  // namespace runtime
}  // namespace panel
