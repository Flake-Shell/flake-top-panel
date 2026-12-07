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

#include "src/runtime/material_scheme.h"

#include <memory>

#include <QEvent>
#include <QGuiApplication>
#include <QStyleHints>

#include "src/utils/color_palette_wrapper/color_palette_wrapper.h"

namespace panel {
namespace runtime {

namespace {

using Scheme = material_color_utilities::DynamicScheme;

QString TypeKey(QString type) {
  type = type.trimmed().toLower();
  if (type.startsWith(QLatin1String("scheme-"))) type.remove(0, 7);
  return type.remove('_').remove('-');
}

utils::ColorSchemeType ParseType(const QString& type) {
  const QString t = TypeKey(type);
  if (t == QLatin1String("content")) return utils::ColorSchemeType::kContent;
  if (t == QLatin1String("vibrant")) return utils::ColorSchemeType::kVibrant;
  if (t == QLatin1String("expressive")) {
    return utils::ColorSchemeType::kExpressive;
  }
  if (t == QLatin1String("fidelity")) return utils::ColorSchemeType::kFidelity;
  if (t == QLatin1String("fruitsalad")) {
    return utils::ColorSchemeType::kFruitSalad;
  }
  if (t == QLatin1String("monochrome")) {
    return utils::ColorSchemeType::kMonochrome;
  }
  if (t == QLatin1String("neutral")) return utils::ColorSchemeType::kNeutral;
  if (t == QLatin1String("rainbow")) return utils::ColorSchemeType::kRainbow;
  return utils::ColorSchemeType::kTonalSpot;
}

QColor ToColor(material_color_utilities::Argb argb) {
  return QColor(utils::ColorPaletteWrapper::Argb2Hex(argb));
}

}  // namespace


MaterialScheme::MaterialScheme(QObject* parent) : QObject(parent) {
  connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
    this, [this]() { generate(requested_seed_, mode_, type_); });
  qApp->installEventFilter(this);
  generate();
}


bool MaterialScheme::eventFilter(QObject* watched, QEvent* event) {
  if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange &&
      !requested_seed_.isValid() &&
      utils::ColorPaletteWrapper::GetSystemHighlightColor() != seed_) {
    generate(requested_seed_, mode_, type_);
  }
  return QObject::eventFilter(watched, event);
}


QStringList MaterialScheme::SchemeTypes() {
  return {
    QStringLiteral("tonal-spot"), QStringLiteral("content"),
    QStringLiteral("vibrant"), QStringLiteral("expressive"),
    QStringLiteral("fidelity"), QStringLiteral("fruit-salad"),
    QStringLiteral("monochrome"), QStringLiteral("neutral"),
    QStringLiteral("rainbow"),
  };
}


QString MaterialScheme::CanonicalSchemeType(const QString& type) {
  const QString key = TypeKey(type);
  for (const QString& name : SchemeTypes()) {
    if (TypeKey(name) == key) return name;
  }
  return QString();
}


QString MaterialScheme::SchemeType() const {
  const QString type = CanonicalSchemeType(type_);
  return type.isEmpty() ? QStringLiteral("tonal-spot") : type;
}

bool MaterialScheme::SystemDark() const {
  return utils::ColorPaletteWrapper::IsDark();
}

void MaterialScheme::generate(const QColor& seed, const QString& mode,
    const QString& type) {
  requested_seed_ = seed;
  mode_ = mode;
  type_ = type;

  seed_ = seed.isValid() ? seed
    : utils::ColorPaletteWrapper::GetSystemHighlightColor();
  if (mode == QLatin1String("dark")) {
    dark_ = true;
  } else if (mode == QLatin1String("light")) {
    dark_ = false;
  } else {
    dark_ = SystemDark();
  }

  std::unique_ptr<Scheme> scheme = utils::ColorPaletteWrapper::GenScheme(
    seed_.name(), ParseType(type), dark_);
  const Scheme& s = *scheme;

  QVariantMap c;
  c["m3background"] = ToColor(s.GetBackground());
  c["m3onBackground"] = ToColor(s.GetOnBackground());
  c["m3surface"] = ToColor(s.GetSurface());
  c["m3surfaceDim"] = ToColor(s.GetSurfaceDim());
  c["m3surfaceBright"] = ToColor(s.GetSurfaceBright());
  c["m3surfaceContainerLowest"] = ToColor(s.GetSurfaceContainerLowest());
  c["m3surfaceContainerLow"] = ToColor(s.GetSurfaceContainerLow());
  c["m3surfaceContainer"] = ToColor(s.GetSurfaceContainer());
  c["m3surfaceContainerHigh"] = ToColor(s.GetSurfaceContainerHigh());
  c["m3surfaceContainerHighest"] = ToColor(s.GetSurfaceContainerHighest());
  c["m3onSurface"] = ToColor(s.GetOnSurface());
  c["m3surfaceVariant"] = ToColor(s.GetSurfaceVariant());
  c["m3onSurfaceVariant"] = ToColor(s.GetOnSurfaceVariant());
  c["m3inverseSurface"] = ToColor(s.GetInverseSurface());
  c["m3inverseOnSurface"] = ToColor(s.GetInverseOnSurface());
  c["m3outline"] = ToColor(s.GetOutline());
  c["m3outlineVariant"] = ToColor(s.GetOutlineVariant());
  c["m3shadow"] = ToColor(s.GetShadow());
  c["m3scrim"] = ToColor(s.GetScrim());
  c["m3surfaceTint"] = ToColor(s.GetSurfaceTint());
  c["m3primary"] = ToColor(s.GetPrimary());
  c["m3onPrimary"] = ToColor(s.GetOnPrimary());
  c["m3primaryContainer"] = ToColor(s.GetPrimaryContainer());
  c["m3onPrimaryContainer"] = ToColor(s.GetOnPrimaryContainer());
  c["m3inversePrimary"] = ToColor(s.GetInversePrimary());
  c["m3secondary"] = ToColor(s.GetSecondary());
  c["m3onSecondary"] = ToColor(s.GetOnSecondary());
  c["m3secondaryContainer"] = ToColor(s.GetSecondaryContainer());
  c["m3onSecondaryContainer"] = ToColor(s.GetOnSecondaryContainer());
  c["m3tertiary"] = ToColor(s.GetTertiary());
  c["m3onTertiary"] = ToColor(s.GetOnTertiary());
  c["m3tertiaryContainer"] = ToColor(s.GetTertiaryContainer());
  c["m3onTertiaryContainer"] = ToColor(s.GetOnTertiaryContainer());
  c["m3error"] = ToColor(s.GetError());
  c["m3onError"] = ToColor(s.GetOnError());
  c["m3errorContainer"] = ToColor(s.GetErrorContainer());
  c["m3onErrorContainer"] = ToColor(s.GetOnErrorContainer());
  c["m3primaryFixed"] = ToColor(s.GetPrimaryFixed());
  c["m3primaryFixedDim"] = ToColor(s.GetPrimaryFixedDim());
  c["m3onPrimaryFixed"] = ToColor(s.GetOnPrimaryFixed());
  c["m3onPrimaryFixedVariant"] = ToColor(s.GetOnPrimaryFixedVariant());
  c["m3secondaryFixed"] = ToColor(s.GetSecondaryFixed());
  c["m3secondaryFixedDim"] = ToColor(s.GetSecondaryFixedDim());
  c["m3onSecondaryFixed"] = ToColor(s.GetOnSecondaryFixed());
  c["m3onSecondaryFixedVariant"] = ToColor(s.GetOnSecondaryFixedVariant());
  c["m3tertiaryFixed"] = ToColor(s.GetTertiaryFixed());
  c["m3tertiaryFixedDim"] = ToColor(s.GetTertiaryFixedDim());
  c["m3onTertiaryFixed"] = ToColor(s.GetOnTertiaryFixed());
  c["m3onTertiaryFixedVariant"] = ToColor(s.GetOnTertiaryFixedVariant());
  colors_ = c;
  emit changed();
}

}  // namespace runtime
}  // namespace panel
