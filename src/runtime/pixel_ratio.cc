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

#include "src/runtime/pixel_ratio.h"

#include <cmath>

#include <QEvent>
#include <QGuiApplication>
#include <QQuickItem>

namespace panel {
namespace runtime {

PixelRatioAttached::PixelRatioAttached(QObject* parent) : QObject(parent) {
  if (auto* item = qobject_cast<QQuickItem*>(parent)) {
    connect(item, &QQuickItem::windowChanged, this,
      &PixelRatioAttached::SetWindow);
    SetWindow(item->window());
  } else {
    SetWindow(qobject_cast<QQuickWindow*>(parent));
  }
}


void PixelRatioAttached::SetWindow(QQuickWindow* window) {
  if (window_ == window) {
    Update();
    return;
  }
  if (window_) {
    window_->removeEventFilter(this);
    disconnect(window_, nullptr, this, nullptr);
  }
  window_ = window;
  if (window_) {
    // DevicePixelRatioChange comes with a new fractional scale too.
    window_->installEventFilter(this);
    connect(window_, &QWindow::screenChanged, this,
      &PixelRatioAttached::Update);
  }
  Update();
}


bool PixelRatioAttached::eventFilter(QObject* watched, QEvent* event) {
  if (event->type() == QEvent::DevicePixelRatioChange) Update();
  return QObject::eventFilter(watched, event);
}


void PixelRatioAttached::Update() {
  const qreal value = window_ ? window_->devicePixelRatio()
                              : qApp->devicePixelRatio();
  if (value <= 0 || qFuzzyCompare(value, value_)) return;
  value_ = value;
  emit valueChanged();
}


qreal PixelRatioAttached::snap(qreal length) const {
  return std::round(length * value_) / value_;
}

}  // namespace runtime
}  // namespace panel
