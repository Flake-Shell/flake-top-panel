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

#ifndef SRC_RUNTIME_MATERIAL_SCHEME_H_
#define SRC_RUNTIME_MATERIAL_SCHEME_H_

#include <QColor>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace panel {
namespace runtime {

/**
 * @brief A full Material 3 color scheme generated from a seed color.
 *
 * @details By default the seed is the system highlight color and the
 *          light/dark choice follows the system color scheme. Keys of
 *          @c colors use the @c m3<role> naming of the shell's Appearance
 *          singleton (e.g. @c m3primary, @c m3surfaceContainerLow).
 */
class MaterialScheme : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap colors READ Colors NOTIFY changed)
  Q_PROPERTY(bool darkmode READ Darkmode NOTIFY changed)
  Q_PROPERTY(QColor seed READ Seed NOTIFY changed)
  Q_PROPERTY(bool systemDark READ SystemDark NOTIFY changed)

 public:
  explicit MaterialScheme(QObject* parent = nullptr);

  QVariantMap Colors() const { return colors_; }
  bool Darkmode() const { return dark_; }
  QColor Seed() const { return seed_; }
  bool SystemDark() const;
  /** The seed asked for; invalid when following the system highlight. */
  QColor RequestedSeed() const { return requested_seed_; }
  /** "dark", "light" or "auto", as asked for. */
  QString Mode() const { return mode_; }
  /** The scheme type in use, as one of SchemeTypes(). */
  QString SchemeType() const;

  /**
   * The scheme types generate() takes, in their canonical spelling:
   * tonal-spot, content, vibrant, expressive, fidelity, fruit-salad,
   * monochrome, neutral, rainbow. Case, '-' and '_' do not matter, a
   * "scheme-" prefix is ignored, and anything else means tonal-spot.
   */
  static QStringList SchemeTypes();
  /** @p type in its canonical spelling, or an empty string if unknown. */
  static QString CanonicalSchemeType(const QString& type);

  /**
   * @brief Regenerates the scheme.
   * @param seed Seed color; invalid means the system highlight color.
   * @param mode "dark", "light" or "auto" (follow the system).
   * @param type One of SchemeTypes().
   */
  Q_INVOKABLE void generate(const QColor& seed = QColor(),
    const QString& mode = QStringLiteral("dark"),
    const QString& type = QStringLiteral("tonalspot"));

 signals:
  void changed();

 protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

 private:
  QVariantMap colors_;
  bool dark_ = true;
  QColor seed_;
  QColor requested_seed_;
  QString mode_ = QStringLiteral("dark");
  QString type_ = QStringLiteral("tonalspot");
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_MATERIAL_SCHEME_H_
