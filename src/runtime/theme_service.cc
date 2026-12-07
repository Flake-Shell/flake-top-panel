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

#include "src/runtime/theme_service.h"

#include <QColor>
#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusMetaType>

#include "absl/log/log.h"
#include "src/runtime/material_scheme.h"
#include "src/utils/dbus_def.h"

namespace panel {
namespace runtime {

namespace {

constexpr char kPropertiesInterface[] = "org.freedesktop.DBus.Properties";
const QString kDefaultMode = QStringLiteral("dark");
const QString kDefaultType = QStringLiteral("tonal-spot");

}  // namespace


ThemeService::ThemeService(MaterialScheme* scheme, QObject* parent)
    : QObject(parent), scheme_(scheme) {
  qDBusRegisterMetaType<QMap<QString, QString>>();
  announced_ = Properties();
  connect(scheme_, &MaterialScheme::changed, this,
    &ThemeService::OnSchemeChanged);

  QDBusConnection bus = QDBusConnection::sessionBus();
  if (!bus.isConnected()) return;
  if (!bus.registerObject(QStringLiteral(DBUS_PANEL_THEME_PATH), this,
      QDBusConnection::ExportScriptableSlots |
      QDBusConnection::ExportScriptableSignals |
      QDBusConnection::ExportAllProperties)) {
    LOG(WARNING) << "Theme: could not export " DBUS_PANEL_THEME_PATH ".";
    return;
  }
  exported_ = true;
  if (!bus.registerService(QStringLiteral(DBUS_PANEL_SERVICE))) {
    LOG(WARNING) << "Theme: could not own " DBUS_PANEL_SERVICE
      ", is another panel running?";
  }
}


ThemeService::~ThemeService() {
  if (!exported_) return;
  QDBusConnection bus = QDBusConnection::sessionBus();
  bus.unregisterObject(QStringLiteral(DBUS_PANEL_THEME_PATH));
  bus.unregisterService(QStringLiteral(DBUS_PANEL_SERVICE));
}


QString ThemeService::AccentColor() const {
  const QColor seed = scheme_->RequestedSeed();
  return seed.isValid() ? seed.name() : QString();
}


QString ThemeService::Mode() const {
  const QString mode = scheme_->Mode();
  return (mode == QLatin1String("light") || mode == QLatin1String("auto"))
    ? mode : kDefaultMode;
}


QString ThemeService::SchemeType() const { return scheme_->SchemeType(); }


QString ThemeService::Seed() const { return scheme_->Seed().name(); }


bool ThemeService::Dark() const { return scheme_->Darkmode(); }


void ThemeService::SetAccentColor(const QString& color) {
  QString normalized;
  if (!CheckColor(color, &normalized)) return;
  emit applyRequested(normalized, Mode(), SchemeType());
}


void ThemeService::SetMode(const QString& mode) {
  if (!CheckMode(mode)) return;
  emit applyRequested(AccentColor(), mode, SchemeType());
}


void ThemeService::SetSchemeType(const QString& type) {
  QString canonical;
  if (!CheckType(type, &canonical)) return;
  emit applyRequested(AccentColor(), Mode(), canonical);
}


void ThemeService::SetTheme(const QString& color, const QString& mode,
    const QString& type) {
  QString normalized, canonical;
  if (!CheckColor(color, &normalized) || !CheckMode(mode) ||
      !CheckType(type, &canonical)) {
    return;
  }
  emit applyRequested(normalized, mode, canonical);
}


void ThemeService::Reset() {
  emit applyRequested(QString(), kDefaultMode, kDefaultType);
}


QMap<QString, QString> ThemeService::GetColors() const {
  QMap<QString, QString> colors;
  const QVariantMap scheme = scheme_->Colors();
  for (auto it = scheme.cbegin(); it != scheme.cend(); ++it) {
    colors.insert(it.key(), it.value().value<QColor>().name());
  }
  return colors;
}


QStringList ThemeService::ListSchemeTypes() const {
  return MaterialScheme::SchemeTypes();
}


bool ThemeService::CheckColor(const QString& color, QString* normalized) {
  const QString trimmed = color.trimmed();
  if (trimmed.isEmpty()) {
    normalized->clear();
    return true;
  }
  if (!QColor::isValidColorName(trimmed)) {
    Fail(QStringLiteral("\"%1\" is not a color; give #rrggbb, a color "
      "name, or \"\" for the system accent.").arg(color));
    return false;
  }
  *normalized = QColor::fromString(trimmed).name();
  return true;
}


bool ThemeService::CheckMode(const QString& mode) {
  if (mode == QLatin1String("dark") || mode == QLatin1String("light") ||
      mode == QLatin1String("auto")) {
    return true;
  }
  Fail(QStringLiteral("\"%1\" is not a mode; give dark, light or auto.")
    .arg(mode));
  return false;
}


bool ThemeService::CheckType(const QString& type, QString* canonical) {
  *canonical = MaterialScheme::CanonicalSchemeType(type);
  if (!canonical->isEmpty()) return true;
  Fail(QStringLiteral("\"%1\" is not a scheme type; give one of: %2.")
    .arg(type, MaterialScheme::SchemeTypes().join(QStringLiteral(", "))));
  return false;
}


void ThemeService::Fail(const QString& message) {
  if (calledFromDBus()) {
    sendErrorReply(QDBusError::InvalidArgs, message);
  } else {
    LOG(WARNING) << "Theme: " << message.toStdString();
  }
}


QVariantMap ThemeService::Properties() const {
  return {
    {QStringLiteral("AccentColor"), AccentColor()},
    {QStringLiteral("Mode"), Mode()},
    {QStringLiteral("SchemeType"), SchemeType()},
    {QStringLiteral("Seed"), Seed()},
    {QStringLiteral("Dark"), Dark()},
  };
}


/**
 * @brief Announces the properties that changed with the scheme.
 */

void ThemeService::OnSchemeChanged() {
  const QVariantMap now = Properties();
  QVariantMap changed;
  for (auto it = now.cbegin(); it != now.cend(); ++it) {
    if (announced_.value(it.key()) != it.value()) {
      changed.insert(it.key(), it.value());
    }
  }
  announced_ = now;
  if (!exported_) return;

  if (!changed.isEmpty()) {
    QDBusMessage signal = QDBusMessage::createSignal(
      QStringLiteral(DBUS_PANEL_THEME_PATH),
      QString::fromLatin1(kPropertiesInterface),
      QStringLiteral("PropertiesChanged"));
    signal << QStringLiteral(DBUS_PANEL_THEME_INTERFACE) << changed
      << QStringList();
    QDBusConnection::sessionBus().send(signal);
  }
  emit Changed();
}

}  // namespace runtime
}  // namespace panel
