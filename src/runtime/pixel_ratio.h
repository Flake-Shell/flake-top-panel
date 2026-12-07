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

#ifndef SRC_RUNTIME_PIXEL_RATIO_H_
#define SRC_RUNTIME_PIXEL_RATIO_H_

#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QtQml/qqml.h>

namespace panel {
namespace runtime {

/**
 * @brief The device pixel ratio of the window an item is shown in.
 *
 * @details Screen.devicePixelRatio is the screen's whole scale: under
 *          fractional scaling (wp_fractional_scale_v1) it reads 2 where the
 *          window draws at 1.25. Aligning to device pixels needs the
 *          window's own ratio, which this gives.
 */
class PixelRatioAttached : public QObject {
  Q_OBJECT
  Q_PROPERTY(qreal value READ Value NOTIFY valueChanged)

 public:
  explicit PixelRatioAttached(QObject* parent);

  qreal Value() const { return value_; }

  /** Rounds a length or position to whole device pixels. */
  Q_INVOKABLE qreal snap(qreal length) const;

 signals:
  void valueChanged();

 protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

 private:
  void SetWindow(QQuickWindow* window);
  void Update();

  QPointer<QQuickWindow> window_;
  qreal value_ = 1.0;
};


/**
 * @brief Gives items the attached @c PixelRatio.value and
 *        @c PixelRatio.snap().
 */
class PixelRatio : public QObject {
  Q_OBJECT
  QML_ATTACHED(PixelRatioAttached)

 public:
  static PixelRatioAttached* qmlAttachedProperties(QObject* object) {
    return new PixelRatioAttached(object);
  }
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_PIXEL_RATIO_H_
