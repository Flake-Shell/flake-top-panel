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

#ifndef SRC_RUNTIME_SCREEN_CAPTURE_H_
#define SRC_RUNTIME_SCREEN_CAPTURE_H_

#include <memory>

#include <QHash>
#include <QImage>
#include <QObject>
#include <QQuickImageProvider>
#include <QReadWriteLock>
#include <QString>
#include <QtWaylandClient/QWaylandClientExtension>

#include "qwayland-wlr-screencopy-unstable-v1.h"

struct wl_buffer;
struct wl_event_queue;
struct wl_shm;

namespace panel {
namespace runtime {

class ScreencopyManager
    : public QWaylandClientExtensionTemplate<ScreencopyManager>,
      public QtWayland::zwlr_screencopy_manager_v1 {
  Q_OBJECT

 public:
  ScreencopyManager();
  ~ScreencopyManager() override;
};


/**
 * @brief One zwlr_screencopy_frame_v1: copies an output into shared memory.
 */
class ScreencopyFrame : public QObject,
    public QtWayland::zwlr_screencopy_frame_v1 {
  Q_OBJECT

 public:
  ScreencopyFrame(struct ::zwlr_screencopy_frame_v1* frame, wl_shm* shm,
    QObject* parent = nullptr);
  ~ScreencopyFrame() override;

 signals:
  void finished(const QImage& image);
  void failed();

 protected:
  void zwlr_screencopy_frame_v1_buffer(uint32_t format, uint32_t width,
    uint32_t height, uint32_t stride) override;
  void zwlr_screencopy_frame_v1_buffer_done() override;
  void zwlr_screencopy_frame_v1_flags(uint32_t flags) override;
  void zwlr_screencopy_frame_v1_ready(uint32_t tv_sec_hi, uint32_t tv_sec_lo,
    uint32_t tv_nsec) override;
  void zwlr_screencopy_frame_v1_failed() override;

 private:
  void Copy();

  wl_shm* shm_;
  bool have_format_ = false;
  bool copying_ = false;
  uint32_t format_ = 0;
  uint32_t width_ = 0;
  uint32_t height_ = 0;
  uint32_t stride_ = 0;
  bool y_invert_ = false;
  wl_buffer* buffer_ = nullptr;
  void* data_ = nullptr;
  size_t size_ = 0;
};


/**
 * @brief Serves the captured screens to QML as image://screencapture/<name>.
 */
class ScreenCaptureImageProvider : public QQuickImageProvider {
 public:
  ScreenCaptureImageProvider();
  static ScreenCaptureImageProvider* Instance();

  void Store(const QString& screen, const QImage& image);
  QImage Image(const QString& screen) const;
  void Clear();
  QImage requestImage(const QString& id, QSize* size,
    const QSize& requested) override;

 private:
  mutable QReadWriteLock lock_;
  QHash<QString, QImage> images_;
};


/**
 * @brief Still pictures of the screens, for the @c ScreenCapture QML
 *        singleton (the region selector).
 *
 * @details Captures outputs with wlr-screencopy, which wlroots compositors
 *          such as FlakeWM offer, keeps the pictures for QML to show, and
 *          crops regions of them to the clipboard and to files.
 */
class ScreenCapture : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool available READ Available NOTIFY availableChanged)

 public:
  explicit ScreenCapture(QObject* parent = nullptr);
  ~ScreenCapture() override;

  bool Available() const;

  /**
   * Captures the screen named @p screen; emits @c captured with an image URL
   * or @c failed.
   */
  Q_INVOKABLE void capture(const QString& screen);
  /**
   * Crops a region, in the screen's logical coordinates, of the last capture
   * of @p screen, copies it to the clipboard and, when @p directory is not
   * empty, saves it there. Returns the saved file, or an empty string.
   */
  Q_INVOKABLE QString save(const QString& screen, qreal x, qreal y,
    qreal width, qreal height, const QString& directory);
  /** Forgets every capture. */
  Q_INVOKABLE void clear();

 signals:
  void availableChanged();
  void captured(const QString& screen, const QString& url);
  void failed(const QString& screen);

 private:
  wl_shm* Shm();

  std::unique_ptr<ScreencopyManager> manager_;
  wl_event_queue* queue_ = nullptr;
  wl_shm* shm_ = nullptr;
  int revision_ = 0;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_SCREEN_CAPTURE_H_
