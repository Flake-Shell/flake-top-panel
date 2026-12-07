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

#ifndef SRC_RUNTIME_THEME_SERVICE_H_
#define SRC_RUNTIME_THEME_SERVICE_H_

#include <QDBusContext>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace panel {
namespace runtime {

class MaterialScheme;

/**
 * @brief The palette over D-Bus
 */
class ThemeService : public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "cc.charofstring.FlakeTopPanel.Theme")
  Q_PROPERTY(QString AccentColor READ AccentColor)
  Q_PROPERTY(QString Mode READ Mode)
  Q_PROPERTY(QString SchemeType READ SchemeType)
  Q_PROPERTY(QString Seed READ Seed)
  Q_PROPERTY(bool Dark READ Dark)

 public:
  ThemeService(MaterialScheme* scheme, QObject* parent = nullptr);
  ~ThemeService() override;

  QString AccentColor() const;
  QString Mode() const;
  QString SchemeType() const;
  QString Seed() const;
  bool Dark() const;

 public slots:
  /** Sets the seed color: any color Qt reads (#rrggbb, a name), or "". */
  Q_SCRIPTABLE void SetAccentColor(const QString& color);
  /** "dark", "light" or "auto". */
  Q_SCRIPTABLE void SetMode(const QString& mode);
  /** One of ListSchemeTypes(); a "scheme-" prefix is accepted. */
  Q_SCRIPTABLE void SetSchemeType(const QString& type);
  /** All three at once, regenerating the palette once. */
  Q_SCRIPTABLE void SetTheme(const QString& color, const QString& mode,
    const QString& type);
  /** Back to the defaults: system accent, dark, tonal-spot. */
  Q_SCRIPTABLE void Reset();
  /** Every color of the scheme in use, as m3<role> to #rrggbb. */
  Q_SCRIPTABLE QMap<QString, QString> GetColors() const;
  Q_SCRIPTABLE QStringList ListSchemeTypes() const;

 signals:
  /** The scheme in use changed. */
  Q_SCRIPTABLE void Changed();
  /**
   * For the shell: store these in appearance.palette. @p type is in its
   * canonical spelling, without "scheme-".
   */
  void applyRequested(const QString& accentColor, const QString& mode,
    const QString& type);

 private:
  // Normalized arguments, or an error reply when called over D-Bus.
  bool CheckColor(const QString& color, QString* normalized);
  bool CheckMode(const QString& mode);
  bool CheckType(const QString& type, QString* canonical);
  void Fail(const QString& message);
  void OnSchemeChanged();
  QVariantMap Properties() const;

  MaterialScheme* scheme_;
  QVariantMap announced_;
  bool exported_ = false;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_THEME_SERVICE_H_
