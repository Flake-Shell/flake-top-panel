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

#ifndef SRC_RUNTIME_PANEL_WINDOW_H_
#define SRC_RUNTIME_PANEL_WINDOW_H_

#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegion>

namespace LayerShellQt {
class Window;
}

namespace panel {
namespace runtime {

/**
 * @brief Enumerations shared by the window types.
 */
class Edges : public QObject {
  Q_OBJECT

 public:
  enum Enum {
    None = 0,
    Top = 1,
    Left = 2,
    Right = 4,
    Bottom = 8,
  };
  Q_ENUM(Enum)
};

class ExclusionMode : public QObject {
  Q_OBJECT

 public:
  enum Enum {
    Normal = 0,
    Ignore = 1,
    Auto = 2,
  };
  Q_ENUM(Enum)
};

class WlrLayer : public QObject {
  Q_OBJECT

 public:
  enum Enum {
    Background = 0,
    Bottom = 1,
    Top = 2,
    Overlay = 3,
  };
  Q_ENUM(Enum)
};

class WlrKeyboardFocus : public QObject {
  Q_OBJECT

 public:
  enum Enum {
    None = 0,
    Exclusive = 1,
    OnDemand = 2,
  };
  Q_ENUM(Enum)
};


/**
 * @brief Input region of a window, following the geometry of an item.
 *
 * @details A region without an item accepts no input at all.
 */
class Region : public QObject {
  Q_OBJECT
  Q_PROPERTY(QQuickItem* item READ Item WRITE SetItem NOTIFY changed)

 public:
  explicit Region(QObject* parent = nullptr) : QObject(parent) {}

  QQuickItem* Item() const { return item_; }
  void SetItem(QQuickItem* item);
  // The region in coordinates of the item's window.
  QRegion Compute() const;

 signals:
  void changed();

 private:
  QPointer<QQuickItem> item_;
};


/**
 * @brief Grouped edge flags (@c anchors / @c margins of @c PanelWindow).
 */
class PanelEdges : public QObject {
  Q_OBJECT
  Q_PROPERTY(qreal top READ Top WRITE SetTop NOTIFY changed)
  Q_PROPERTY(qreal bottom READ Bottom WRITE SetBottom NOTIFY changed)
  Q_PROPERTY(qreal left READ Left WRITE SetLeft NOTIFY changed)
  Q_PROPERTY(qreal right READ Right WRITE SetRight NOTIFY changed)

 public:
  explicit PanelEdges(QObject* parent = nullptr) : QObject(parent) {}

  qreal Top() const { return top_; }
  qreal Bottom() const { return bottom_; }
  qreal Left() const { return left_; }
  qreal Right() const { return right_; }
  void SetTop(qreal v) { Set(&top_, v); }
  void SetBottom(qreal v) { Set(&bottom_, v); }
  void SetLeft(qreal v) { Set(&left_, v); }
  void SetRight(qreal v) { Set(&right_, v); }

 signals:
  void changed();

 private:
  void Set(qreal* field, qreal value) {
    if (*field == value) return;
    *field = value;
    emit changed();
  }

  qreal top_ = 0;
  qreal bottom_ = 0;
  qreal left_ = 0;
  qreal right_ = 0;
};


/**
 * @brief Boolean variant of @c PanelEdges, used for anchors.
 */
class PanelAnchors : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool top READ Top WRITE SetTop NOTIFY changed)
  Q_PROPERTY(bool bottom READ Bottom WRITE SetBottom NOTIFY changed)
  Q_PROPERTY(bool left READ Left WRITE SetLeft NOTIFY changed)
  Q_PROPERTY(bool right READ Right WRITE SetRight NOTIFY changed)

 public:
  explicit PanelAnchors(QObject* parent = nullptr) : QObject(parent) {}

  bool Top() const { return top_; }
  bool Bottom() const { return bottom_; }
  bool Left() const { return left_; }
  bool Right() const { return right_; }
  void SetTop(bool v) { Set(&top_, v); }
  void SetBottom(bool v) { Set(&bottom_, v); }
  void SetLeft(bool v) { Set(&left_, v); }
  void SetRight(bool v) { Set(&right_, v); }

 signals:
  void changed();

 private:
  void Set(bool* field, bool value) {
    if (*field == value) return;
    *field = value;
    emit changed();
  }

  bool top_ = false;
  bool bottom_ = false;
  bool left_ = false;
  bool right_ = false;
};


/**
 * @brief Base of the shell's QML windows.
 *
 * @details Shadows @c visible so that the native surface is only created
 *          after every property of the QML declaration has been applied,
 *          and adds implicit sizes, a @c screen that accepts @c ShellScreen
 *          wrappers and an input @c mask.
 */
class ShellWindow : public QQuickWindow, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)
#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)  // moc knows OVERRIDE since 6.11
  Q_PROPERTY(bool visible READ WantVisible WRITE SetWantVisible
    NOTIFY visibleChanged OVERRIDE)
#else
  Q_PROPERTY(bool visible READ WantVisible WRITE SetWantVisible
    NOTIFY visibleChanged)
#endif
  Q_PROPERTY(qreal implicitWidth READ ImplicitWidth WRITE SetImplicitWidth
    NOTIFY implicitWidthChanged)
  Q_PROPERTY(qreal implicitHeight READ ImplicitHeight WRITE SetImplicitHeight
    NOTIFY implicitHeightChanged)
  Q_PROPERTY(QObject* screen READ ScreenObject WRITE SetScreenObject
    NOTIFY screenObjectChanged)
  Q_PROPERTY(panel::runtime::Region* mask READ Mask WRITE SetMask
    NOTIFY maskChanged)
  Q_PROPERTY(bool focusable READ Focusable WRITE SetFocusable
    NOTIFY focusableChanged)
  Q_PROPERTY(QQuickWindow* window READ Self CONSTANT)

 public:
  explicit ShellWindow(QWindow* parent = nullptr);

  void classBegin() override;
  void componentComplete() override;

  bool WantVisible() const { return want_visible_; }
  void SetWantVisible(bool visible);
  qreal ImplicitWidth() const { return implicit_width_; }
  void SetImplicitWidth(qreal width);
  qreal ImplicitHeight() const { return implicit_height_; }
  void SetImplicitHeight(qreal height);
  QObject* ScreenObject() const;
  void SetScreenObject(QObject* screen);
  Region* Mask() const { return mask_; }
  void SetMask(Region* mask);
  bool Focusable() const { return focusable_; }
  void SetFocusable(bool focusable);
  QQuickWindow* Self() { return this; }

  // Maps a point of @p item to window coordinates.
  Q_INVOKABLE QPointF mapFromItem(QQuickItem* item, qreal x, qreal y) const;

 signals:
  void visibleChanged();
  void implicitWidthChanged();
  void implicitHeightChanged();
  void screenObjectChanged();
  void maskChanged();
  void focusableChanged();
  /**
   * @brief A frame of this window was handed to the compositor.
   * @details Unlike QQuickWindow::frameSwapped, which the threaded render
   *          loop emits on the render thread, this one is delivered on the
   *          GUI thread, so QML can react to it. Opening animations wait for
   *          it, so that they do not start before anything is on screen.
   */
  void framePresented();

 protected:
  bool IsCompleted() const { return completed_; }
  // Sets whether the window shows by default, before any `visible` binding.
  void SetDefaultVisible(bool visible) { want_visible_ = visible; }
  // Called once, right before the native surface is first shown.
  virtual void PrepareSurface() {}
  // Called when the implicit size changes.
  virtual void ApplySize();
  // Called when `screen` is set or cleared, with the window hidden.
  virtual void ApplyScreenChoice() {}
  // Whether QML chose the screen; otherwise the compositor places the
  // window, on the output the user is on.
  bool HasExplicitScreen() const { return explicit_screen_; }
  void UpdateMask();

 private:
  bool explicit_screen_ = false;
  bool want_visible_ = false;
  bool completed_ = false;
  bool prepared_ = false;
  qreal implicit_width_ = 0;
  qreal implicit_height_ = 0;
  QPointer<Region> mask_;
  QRegion applied_mask_;
  bool mask_applied_ = false;
  bool focusable_ = false;
};


/**
 * @brief A wlr-layer-shell surface (or an X11 dock/overlay window).
 */
class PanelWindow : public ShellWindow {
  Q_OBJECT
  Q_PROPERTY(panel::runtime::PanelAnchors* anchors READ Anchors CONSTANT)
  Q_PROPERTY(panel::runtime::PanelEdges* margins READ Margins CONSTANT)
  Q_PROPERTY(int exclusiveZone READ ExclusiveZone WRITE SetExclusiveZone
    NOTIFY exclusiveZoneChanged)
  Q_PROPERTY(int exclusionMode READ GetExclusionMode WRITE SetExclusionMode
    NOTIFY exclusionModeChanged)
  Q_PROPERTY(int layer READ Layer WRITE SetLayer NOTIFY layerChanged)
  Q_PROPERTY(int keyboardFocus READ KeyboardFocus WRITE SetKeyboardFocus
    NOTIFY keyboardFocusChanged)
  Q_PROPERTY(QString layerNamespace READ LayerNamespace
    WRITE SetLayerNamespace NOTIFY layerNamespaceChanged)

 public:
  explicit PanelWindow(QWindow* parent = nullptr);

  PanelAnchors* Anchors() const { return anchors_; }
  PanelEdges* Margins() const { return margins_; }
  int ExclusiveZone() const { return exclusive_zone_; }
  void SetExclusiveZone(int zone);
  int GetExclusionMode() const { return exclusion_mode_; }
  void SetExclusionMode(int mode);
  int Layer() const { return layer_; }
  void SetLayer(int layer);
  int KeyboardFocus() const { return keyboard_focus_; }
  void SetKeyboardFocus(int focus);
  QString LayerNamespace() const { return namespace_; }
  void SetLayerNamespace(const QString& name);

 signals:
  void exclusiveZoneChanged();
  void exclusionModeChanged();
  void layerChanged();
  void keyboardFocusChanged();
  void layerNamespaceChanged();

 protected:
  void PrepareSurface() override;
  void ApplyScreenChoice() override;
  void ApplySize() override;

 private:
  void ApplyLayerState();
  void ApplyX11Geometry();
  bool IsX11() const;

  PanelAnchors* anchors_;
  PanelEdges* margins_;
  int exclusive_zone_ = 0;
  bool exclusive_zone_set_ = false;
  int exclusion_mode_ = ExclusionMode::Normal;
  int layer_ = WlrLayer::Top;
  int keyboard_focus_ = WlrKeyboardFocus::None;
  QString namespace_ = QStringLiteral("flakeshell");
  LayerShellQt::Window* layer_surface_ = nullptr;
};


/**
 * @brief Anchor description of a @c PopupWindow.
 */
class PopupAnchor : public QObject {
  Q_OBJECT
  Q_PROPERTY(QQuickWindow* window READ Window WRITE SetWindow NOTIFY changed)
  Q_PROPERTY(QQuickItem* item READ Item WRITE SetItem NOTIFY changed)
  Q_PROPERTY(int edges READ GetEdges WRITE SetEdges NOTIFY changed)
  Q_PROPERTY(int gravity READ Gravity WRITE SetGravity NOTIFY changed)
  Q_PROPERTY(QRectF rect READ Rect WRITE SetRect NOTIFY changed)

 public:
  explicit PopupAnchor(QObject* parent = nullptr) : QObject(parent) {}

  QQuickWindow* Window() const { return window_; }
  void SetWindow(QQuickWindow* window);
  QQuickItem* Item() const { return item_; }
  void SetItem(QQuickItem* item);
  int GetEdges() const { return edges_; }
  void SetEdges(int edges);
  int Gravity() const { return gravity_; }
  void SetGravity(int gravity);
  QRectF Rect() const { return rect_; }
  void SetRect(const QRectF& rect);
  bool GravitySet() const { return gravity_set_; }

  Q_INVOKABLE void updateAnchor() { emit changed(); }

 signals:
  void changed();

 private:
  QPointer<QQuickWindow> window_;
  QPointer<QQuickItem> item_;
  int edges_ = Edges::Top | Edges::Left;
  int gravity_ = Edges::Bottom | Edges::Right;
  bool gravity_set_ = false;
  QRectF rect_;
};


/**
 * @brief A popup surface positioned relative to an item of another window.
 */
class PopupWindow : public ShellWindow {
  Q_OBJECT
  Q_PROPERTY(panel::runtime::PopupAnchor* anchor READ Anchor CONSTANT)
  Q_PROPERTY(bool grabFocus READ GrabFocus WRITE SetGrabFocus
    NOTIFY grabFocusChanged)

 public:
  explicit PopupWindow(QWindow* parent = nullptr);

  PopupAnchor* Anchor() const { return anchor_; }
  bool GrabFocus() const { return grab_focus_; }
  void SetGrabFocus(bool grab);

 signals:
  void grabFocusChanged();

 protected:
  void PrepareSurface() override;
  void ApplySize() override;

 private:
  void Reposition();

  PopupAnchor* anchor_;
  bool grab_focus_ = false;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_PANEL_WINDOW_H_
