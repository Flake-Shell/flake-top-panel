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

#include "src/runtime/panel_window.h"

#include <QGuiApplication>
#include <QScreen>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

#include "src/runtime/shell.h"
#include "src/utils/layer_shell_helper/xorg_panel_helper.h"

// The system's LayerShellQt, or lib/3rdparty/layer-shell-qt with
// --//:vendored_layershellqt.
#include <LayerShellQt/window.h>

#include <type_traits>
#include <utility>

namespace panel {
namespace runtime {

namespace {

// LayerShellQt 6.6 replaced screenConfiguration with screen and
// wantsToBeOnActiveScreen; older ones (Debian trixie) only have the former.
template <typename W, typename = void>
struct HasActiveScreenApi : std::false_type {};

template <typename W>
struct HasActiveScreenApi<W, std::void_t<decltype(
    std::declval<W&>().setWantsToBeOnActiveScreen(true))>>
    : std::true_type {};

// Puts the layer surface on @p screen, or lets the compositor choose the
// output when it is null.
template <typename W>
void ChooseLayerScreen(W* surface, QScreen* screen) {
  if constexpr (HasActiveScreenApi<W>::value) {
    surface->setWantsToBeOnActiveScreen(screen == nullptr);
    surface->setScreen(screen);
  } else {
    surface->setScreenConfiguration(screen != nullptr
      ? W::ScreenFromQWindow : W::ScreenFromCompositor);
  }
}

}  // namespace

/* ---------- Region ---------- */

void Region::SetItem(QQuickItem* item) {
  if (item_ == item) return;
  item_ = item;
  emit changed();
}

QRegion Region::Compute() const {
  if (!item_ || !item_->isVisible()) return QRegion();
  const QRectF rect = item_->mapRectToScene(
    QRectF(0, 0, item_->width(), item_->height()));
  return QRegion(rect.toAlignedRect());
}


/* ---------- ShellWindow ---------- */

ShellWindow::ShellWindow(QWindow* parent) : QQuickWindow(parent) {
  setColor(Qt::transparent);
  setFlag(Qt::FramelessWindowHint);
  connect(this, &QQuickWindow::frameSwapped, this,
    &ShellWindow::framePresented, Qt::QueuedConnection);
}

void ShellWindow::classBegin() {}

void ShellWindow::componentComplete() {
  completed_ = true;
  connect(this, &QQuickWindow::afterAnimating, this, &ShellWindow::UpdateMask);
  ApplySize();
  if (want_visible_) {
    want_visible_ = false;
    SetWantVisible(true);
  }
}

void ShellWindow::SetWantVisible(bool visible) {
  if (want_visible_ == visible) return;
  want_visible_ = visible;
  emit visibleChanged();
  if (!completed_) return;

  if (visible) {
    if (!prepared_) {
      prepared_ = true;
      PrepareSurface();
    }
    ApplySize();
    QWindow::setVisible(true);
    UpdateMask();
  } else {
    QWindow::setVisible(false);
  }
}

void ShellWindow::SetImplicitWidth(qreal width) {
  if (qFuzzyCompare(implicit_width_ + 1, width + 1)) return;
  implicit_width_ = width;
  emit implicitWidthChanged();
  if (completed_) ApplySize();
}

void ShellWindow::SetImplicitHeight(qreal height) {
  if (qFuzzyCompare(implicit_height_ + 1, height + 1)) return;
  implicit_height_ = height;
  emit implicitHeightChanged();
  if (completed_) ApplySize();
}

QObject* ShellWindow::ScreenObject() const {
  Shell* shell = Shell::Instance();
  if (shell == nullptr) return QWindow::screen();
  return shell->WrapperFor(QWindow::screen());
}

void ShellWindow::SetScreenObject(QObject* object) {
  QScreen* target = nullptr;
  if (auto* wrapper = qobject_cast<ShellScreen*>(object)) {
    target = wrapper->GetScreen();
  } else if (auto* screen = qobject_cast<QScreen*>(object)) {
    target = screen;
  }
  // No screen (null or undefined) leaves the choice to the compositor.
  const bool explicit_screen = target != nullptr;
  if (explicit_screen == explicit_screen_ &&
      (target == nullptr || target == QWindow::screen())) {
    return;
  }
  explicit_screen_ = explicit_screen;
  auto apply = [this, target]() {
    if (target != nullptr) setScreen(target);
    ApplyScreenChoice();
  };
  if (prepared_ && isVisible()) {
    // A layer surface is bound to its output: recreate it on the new one.
    QWindow::setVisible(false);
    apply();
    QWindow::setVisible(true);
  } else {
    apply();
  }
  emit screenObjectChanged();
  if (completed_) ApplySize();
}

void ShellWindow::SetMask(Region* mask) {
  if (mask_ == mask) return;
  if (mask_) mask_->disconnect(this);
  mask_ = mask;
  if (mask_) {
    connect(mask_, &Region::changed, this, &ShellWindow::UpdateMask);
  }
  emit maskChanged();
  UpdateMask();
}

void ShellWindow::SetFocusable(bool focusable) {
  if (focusable_ == focusable) return;
  focusable_ = focusable;
  emit focusableChanged();
}

QPointF ShellWindow::mapFromItem(QQuickItem* item, qreal x, qreal y) const {
  if (item == nullptr) return QPointF(x, y);
  return item->mapToScene(QPointF(x, y));
}

void ShellWindow::ApplySize() {
  const int w = implicit_width_ > 0 ? qCeil(implicit_width_) : width();
  const int h = implicit_height_ > 0 ? qCeil(implicit_height_) : height();
  if (w > 0 && h > 0 && (w != width() || h != height())) resize(w, h);
}

void ShellWindow::UpdateMask() {
  if (!completed_) return;
  if (!mask_) {
    if (mask_applied_) {
      mask_applied_ = false;
      applied_mask_ = QRegion();
      QWindow::setMask(QRegion());
    }
    return;
  }
  QRegion region = mask_->Compute();
  // An empty mask means "everything" to the platform, so use a single
  // pixel to express "nothing".
  if (region.isEmpty()) region = QRegion(0, 0, 1, 1);
  if (mask_applied_ && region == applied_mask_) return;
  mask_applied_ = true;
  applied_mask_ = region;
  QWindow::setMask(region);
}


/* ---------- PanelWindow ---------- */

PanelWindow::PanelWindow(QWindow* parent)
    : ShellWindow(parent),
      anchors_(new PanelAnchors(this)),
      margins_(new PanelEdges(this)) {
  // Panels show unless told otherwise; popups start hidden.
  SetDefaultVisible(true);
  connect(anchors_, &PanelAnchors::changed, this, [this]() {
    if (IsCompleted()) ApplySize();
    ApplyLayerState();
  });
  connect(margins_, &PanelEdges::changed, this, [this]() {
    ApplyLayerState();
  });
}

bool PanelWindow::IsX11() const {
  return QGuiApplication::platformName() == QLatin1String("xcb");
}

void PanelWindow::SetExclusiveZone(int zone) {
  exclusive_zone_set_ = true;
  if (exclusive_zone_ == zone) return;
  exclusive_zone_ = zone;
  emit exclusiveZoneChanged();
  ApplyLayerState();
}

void PanelWindow::SetExclusionMode(int mode) {
  if (exclusion_mode_ == mode) return;
  exclusion_mode_ = mode;
  emit exclusionModeChanged();
  ApplyLayerState();
}

void PanelWindow::SetLayer(int layer) {
  if (layer_ == layer) return;
  layer_ = layer;
  emit layerChanged();
  ApplyLayerState();
}

void PanelWindow::SetKeyboardFocus(int focus) {
  if (keyboard_focus_ == focus) return;
  keyboard_focus_ = focus;
  emit keyboardFocusChanged();
  ApplyLayerState();
}

void PanelWindow::SetLayerNamespace(const QString& name) {
  if (namespace_ == name) return;
  namespace_ = name;
  emit layerNamespaceChanged();
}

void PanelWindow::PrepareSurface() {
  if (IsX11()) {
    Qt::WindowFlags flags = Qt::FramelessWindowHint |
      Qt::WindowStaysOnTopHint | Qt::BypassWindowManagerHint;
    if (keyboard_focus_ == WlrKeyboardFocus::None) {
      flags |= Qt::WindowDoesNotAcceptFocus;
    }
    setFlags(flags);
    ApplyX11Geometry();
    return;
  }

  layer_surface_ = LayerShellQt::Window::get(this);
  if (layer_surface_ == nullptr) {
    LOG(ERROR) << absl::StrCat("Could not get a layer surface for '",
      namespace_.toStdString(), "'.");
    return;
  }
  layer_surface_->setScope(namespace_);
  ApplyScreenChoice();
  layer_surface_->setCloseOnDismissed(false);
  ApplyLayerState();
}

void PanelWindow::ApplyScreenChoice() {
  if (layer_surface_ == nullptr) return;
  // Without a screen the surface is created without an output and the
  // compositor picks one (FlakeWM: the output under the pointer), each time
  // the window is shown again.
  ChooseLayerScreen(layer_surface_,
    HasExplicitScreen() ? QWindow::screen() : nullptr);
}

void PanelWindow::ApplyLayerState() {
  if (IsX11()) {
    if (IsCompleted()) ApplyX11Geometry();
    return;
  }
  if (layer_surface_ == nullptr) return;

  LayerShellQt::Window::Anchors anchors;
  if (anchors_->Top()) anchors |= LayerShellQt::Window::AnchorTop;
  if (anchors_->Bottom()) anchors |= LayerShellQt::Window::AnchorBottom;
  if (anchors_->Left()) anchors |= LayerShellQt::Window::AnchorLeft;
  if (anchors_->Right()) anchors |= LayerShellQt::Window::AnchorRight;
  layer_surface_->setAnchors(anchors);

  layer_surface_->setMargins(QMargins(qRound(margins_->Left()),
    qRound(margins_->Top()), qRound(margins_->Right()),
    qRound(margins_->Bottom())));

  int zone = exclusive_zone_;
  if (exclusion_mode_ == ExclusionMode::Ignore && zone <= 0) {
    zone = -1;
  } else if (exclusion_mode_ == ExclusionMode::Auto && !exclusive_zone_set_) {
    const bool horizontal_bar = anchors_->Left() && anchors_->Right();
    zone = horizontal_bar ? height() : width();
  }
  layer_surface_->setExclusiveZone(zone);

  switch (layer_) {
    case WlrLayer::Background:
      layer_surface_->setLayer(LayerShellQt::Window::LayerBackground);
      break;
    case WlrLayer::Bottom:
      layer_surface_->setLayer(LayerShellQt::Window::LayerBottom);
      break;
    case WlrLayer::Overlay:
      layer_surface_->setLayer(LayerShellQt::Window::LayerOverlay);
      break;
    default:
      layer_surface_->setLayer(LayerShellQt::Window::LayerTop);
      break;
  }

  switch (keyboard_focus_) {
    case WlrKeyboardFocus::Exclusive:
      layer_surface_->setKeyboardInteractivity(
        LayerShellQt::Window::KeyboardInteractivityExclusive);
      break;
    case WlrKeyboardFocus::OnDemand:
      layer_surface_->setKeyboardInteractivity(
        LayerShellQt::Window::KeyboardInteractivityOnDemand);
      break;
    default:
      layer_surface_->setKeyboardInteractivity(
        LayerShellQt::Window::KeyboardInteractivityNone);
      break;
  }
}

void PanelWindow::ApplySize() {
  QScreen* s = QWindow::screen();
  const QRect geometry = s ? s->geometry() : QRect(0, 0, 1920, 1080);

  int w = ImplicitWidth() > 0 ? qCeil(ImplicitWidth()) : width();
  int h = ImplicitHeight() > 0 ? qCeil(ImplicitHeight()) : height();
  // Dimensions stretched between two anchors are decided by the compositor;
  // keep a sensible initial guess until it configures the surface.
  if (anchors_->Left() && anchors_->Right()) {
    w = (isVisible() && width() > 1) ? width()
      : geometry.width() - qRound(margins_->Left() + margins_->Right());
  }
  if (anchors_->Top() && anchors_->Bottom()) {
    h = (isVisible() && height() > 1) ? height()
      : geometry.height() - qRound(margins_->Top() + margins_->Bottom());
  }
  w = qMax(1, w);
  h = qMax(1, h);
  if (w != width() || h != height()) resize(w, h);
  if (IsX11() && IsCompleted()) ApplyX11Geometry();
}

void PanelWindow::ApplyX11Geometry() {
  QScreen* s = QWindow::screen();
  if (s == nullptr) return;
  const QRect geometry = s->geometry();
  const int ml = qRound(margins_->Left());
  const int mr = qRound(margins_->Right());
  const int mt = qRound(margins_->Top());
  const int mb = qRound(margins_->Bottom());

  int w = width();
  int h = height();
  if (anchors_->Left() && anchors_->Right()) w = geometry.width() - ml - mr;
  if (anchors_->Top() && anchors_->Bottom()) h = geometry.height() - mt - mb;

  int x = geometry.x() + (geometry.width() - w) / 2;
  if (anchors_->Left()) {
    x = geometry.x() + ml;
  } else if (anchors_->Right()) {
    x = geometry.right() + 1 - w - mr;
  }
  int y = geometry.y() + (geometry.height() - h) / 2;
  if (anchors_->Top()) {
    y = geometry.y() + mt;
  } else if (anchors_->Bottom()) {
    y = geometry.bottom() + 1 - h - mb;
  }
  setGeometry(x, y, w, h);

  if (isVisible() && exclusive_zone_ > 0 && anchors_->Top() &&
      anchors_->Left() && anchors_->Right()) {
    utils::XOrgPanelHelper::SetupXorgPanelWindow(this, exclusive_zone_);
  }
}


/* ---------- PopupAnchor ---------- */

void PopupAnchor::SetWindow(QQuickWindow* window) {
  if (window_ == window) return;
  window_ = window;
  emit changed();
}

void PopupAnchor::SetItem(QQuickItem* item) {
  if (item_ == item) return;
  item_ = item;
  if (item_ != nullptr && window_ == nullptr) window_ = item_->window();
  emit changed();
}

void PopupAnchor::SetEdges(int edges) {
  if (edges_ == edges) return;
  edges_ = edges;
  emit changed();
}

void PopupAnchor::SetGravity(int gravity) {
  gravity_set_ = true;
  if (gravity_ == gravity) return;
  gravity_ = gravity;
  emit changed();
}

void PopupAnchor::SetRect(const QRectF& rect) {
  if (rect_ == rect) return;
  rect_ = rect;
  emit changed();
}


/* ---------- PopupWindow ---------- */

PopupWindow::PopupWindow(QWindow* parent)
    : ShellWindow(parent), anchor_(new PopupAnchor(this)) {
  setFlags(Qt::ToolTip | Qt::FramelessWindowHint);
  connect(anchor_, &PopupAnchor::changed, this, &PopupWindow::Reposition);
}

void PopupWindow::SetGrabFocus(bool grab) {
  if (grab_focus_ == grab) return;
  grab_focus_ = grab;
  setFlags((grab ? Qt::Popup : Qt::ToolTip) | Qt::FramelessWindowHint);
  emit grabFocusChanged();
}

void PopupWindow::PrepareSurface() {
  QQuickWindow* parent_window = anchor_->Window();
  if (parent_window == nullptr && anchor_->Item() != nullptr) {
    parent_window = anchor_->Item()->window();
  }
  if (parent_window != nullptr) {
    setTransientParent(parent_window);
    setScreen(parent_window->screen());
  }
  Reposition();
}

void PopupWindow::ApplySize() {
  ShellWindow::ApplySize();
  Reposition();
}

void PopupWindow::Reposition() {
  QQuickWindow* parent_window = anchor_->Window();
  QQuickItem* item = anchor_->Item();
  if (parent_window == nullptr && item != nullptr) {
    parent_window = item->window();
  }
  if (parent_window == nullptr) return;
  if (transientParent() != parent_window && !isVisible()) {
    setTransientParent(parent_window);
  }

  QRectF rect = anchor_->Rect();
  if (item != nullptr) {
    const QRectF item_rect = item->mapRectToScene(
      QRectF(0, 0, item->width(), item->height()));
    rect = rect.isNull() ? item_rect
      : QRectF(item_rect.topLeft() + rect.topLeft(), rect.size().isEmpty()
        ? item_rect.size() : rect.size());
  }

  const int edges = anchor_->GetEdges();
  const int gravity = anchor_->GravitySet() ? anchor_->Gravity() : edges;
  const qreal w = width();
  const qreal h = height();

  qreal x = rect.center().x();
  if (edges & Edges::Left) {
    x = rect.left();
  } else if (edges & Edges::Right) {
    x = rect.right();
  }
  if (gravity & Edges::Left) {
    x -= w;
  } else if (!(gravity & Edges::Right)) {
    x -= w / 2;
  }

  qreal y = rect.center().y();
  if (edges & Edges::Top) {
    y = rect.top();
  } else if (edges & Edges::Bottom) {
    y = rect.bottom();
  }
  if (gravity & Edges::Top) {
    y -= h;
  } else if (!(gravity & Edges::Bottom)) {
    y -= h / 2;
  }

  // Keep the popup on the parent's screen.
  if (QScreen* s = parent_window->screen()) {
    const QPoint origin = parent_window->position();
    const QRect bounds = s->geometry().translated(-origin);
    x = qBound<qreal>(bounds.left(), x, qMax<qreal>(bounds.left(),
      bounds.right() + 1 - w));
  }

  setPosition(parent_window->position() + QPointF(x, y).toPoint());
}

}  // namespace runtime
}  // namespace panel
