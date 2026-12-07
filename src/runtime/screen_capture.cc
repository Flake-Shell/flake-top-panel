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

#include "src/runtime/screen_capture.h"

#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client.h>

#include <QBuffer>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QMimeData>
#include <QScreen>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

namespace panel {
namespace runtime {

namespace {

constexpr int kManagerVersion = 3;

// wl_shm formats (wayland.xml), and how QImage reads them.
QImage::Format ImageFormat(uint32_t format) {
  switch (format) {
    case 0:            // argb8888
    case 1:            // xrgb8888
      return QImage::Format_RGB32;
    case 0x34324241:   // abgr8888
    case 0x34324258:   // xbgr8888
      return QImage::Format_RGBX8888;
    case 0x30335258:   // xrgb2101010
    case 0x30335241:   // argb2101010
      return QImage::Format_RGB30;
    case 0x30334258:   // xbgr2101010
    case 0x30334241:   // abgr2101010
      return QImage::Format_BGR30;
    default:
      return QImage::Format_Invalid;
  }
}

void HandleGlobal(void* data, wl_registry* registry, uint32_t name,
    const char* interface, uint32_t /*version*/) {
  auto** shm = static_cast<wl_shm**>(data);
  if (*shm == nullptr && qstrcmp(interface, wl_shm_interface.name) == 0) {
    *shm = static_cast<wl_shm*>(
      wl_registry_bind(registry, name, &wl_shm_interface, 1));
  }
}

void HandleGlobalRemove(void*, wl_registry*, uint32_t) {}

const wl_registry_listener kRegistryListener = {
  HandleGlobal,
  HandleGlobalRemove,
};

}  // namespace


/* ---------- ScreencopyManager ---------- */

ScreencopyManager::ScreencopyManager()
    : QWaylandClientExtensionTemplate<ScreencopyManager>(kManagerVersion) {
  initialize();
}


ScreencopyManager::~ScreencopyManager() {
  if (isActive()) zwlr_screencopy_manager_v1::destroy();
}


/* ---------- ScreencopyFrame ---------- */

ScreencopyFrame::ScreencopyFrame(struct ::zwlr_screencopy_frame_v1* frame,
    wl_shm* shm, QObject* parent)
    : QObject(parent), QtWayland::zwlr_screencopy_frame_v1(frame),
      shm_(shm) {}


ScreencopyFrame::~ScreencopyFrame() {
  if (buffer_ != nullptr) wl_buffer_destroy(buffer_);
  if (data_ != nullptr) munmap(data_, size_);
  destroy();
}


void ScreencopyFrame::zwlr_screencopy_frame_v1_buffer(uint32_t format,
    uint32_t width, uint32_t height, uint32_t stride) {
  // The first shared-memory format we can read.
  if (!have_format_ && ImageFormat(format) != QImage::Format_Invalid) {
    have_format_ = true;
    format_ = format;
    width_ = width;
    height_ = height;
    stride_ = stride;
  }
  // Before version 3 no buffer_done follows.
  if (zwlr_screencopy_frame_v1::version() < 3) Copy();
}


void ScreencopyFrame::zwlr_screencopy_frame_v1_buffer_done() { Copy(); }


void ScreencopyFrame::Copy() {
  if (copying_) return;
  copying_ = true;
  if (!have_format_ || width_ == 0 || height_ == 0) {
    LOG(WARNING) << "Screen capture: no shared-memory format we can read.";
    emit failed();
    return;
  }
  size_ = static_cast<size_t>(stride_) * height_;
  const int fd = memfd_create("flake-top-panel-screencopy", MFD_CLOEXEC);
  if (fd < 0 || ftruncate(fd, static_cast<off_t>(size_)) < 0) {
    if (fd >= 0) close(fd);
    emit failed();
    return;
  }
  data_ = mmap(nullptr, size_, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (data_ == MAP_FAILED) {
    data_ = nullptr;
    close(fd);
    emit failed();
    return;
  }
  wl_shm_pool* pool = wl_shm_create_pool(shm_, fd, static_cast<int32_t>(size_));
  buffer_ = wl_shm_pool_create_buffer(pool, 0, static_cast<int32_t>(width_),
    static_cast<int32_t>(height_), static_cast<int32_t>(stride_), format_);
  wl_shm_pool_destroy(pool);
  close(fd);
  copy(buffer_);
}


void ScreencopyFrame::zwlr_screencopy_frame_v1_flags(uint32_t flags) {
  y_invert_ = (flags & flags_y_invert) != 0;
}


void ScreencopyFrame::zwlr_screencopy_frame_v1_ready(uint32_t, uint32_t,
    uint32_t) {
  QImage image(static_cast<const uchar*>(data_), static_cast<int>(width_),
    static_cast<int>(height_), static_cast<qsizetype>(stride_),
    ImageFormat(format_));
  // Own the pixels before the buffer goes.
  if (y_invert_) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    image = image.flipped(Qt::Vertical);
#else
    image = image.mirrored(false, true);
#endif
  } else {
    image = image.copy();
  }
  emit finished(image.convertToFormat(QImage::Format_RGB32));
}


void ScreencopyFrame::zwlr_screencopy_frame_v1_failed() { emit failed(); }


/* ---------- ScreenCaptureImageProvider ---------- */

ScreenCaptureImageProvider::ScreenCaptureImageProvider()
    : QQuickImageProvider(QQuickImageProvider::Image) {}


ScreenCaptureImageProvider* ScreenCaptureImageProvider::Instance() {
  // Owned by the QML engine once added; created once.
  static auto* instance = new ScreenCaptureImageProvider();
  return instance;
}


void ScreenCaptureImageProvider::Store(const QString& screen,
    const QImage& image) {
  QWriteLocker locker(&lock_);
  images_.insert(screen, image);
}


QImage ScreenCaptureImageProvider::Image(const QString& screen) const {
  QReadLocker locker(&lock_);
  return images_.value(screen);
}


void ScreenCaptureImageProvider::Clear() {
  QWriteLocker locker(&lock_);
  images_.clear();
}


QImage ScreenCaptureImageProvider::requestImage(const QString& id,
    QSize* size, const QSize& requested) {
  // <screen>/<revision>
  QImage image = Image(id.section('/', 0, 0));
  if (size != nullptr) *size = image.size();
  if (!image.isNull() && requested.isValid() && requested.width() > 0 &&
      requested.height() > 0) {
    image = image.scaled(requested, Qt::IgnoreAspectRatio,
      Qt::SmoothTransformation);
  }
  return image;
}


/* ---------- ScreenCapture ---------- */

ScreenCapture::ScreenCapture(QObject* parent)
    : QObject(parent), manager_(std::make_unique<ScreencopyManager>()) {
  connect(manager_.get(), &QWaylandClientExtension::activeChanged, this,
    &ScreenCapture::availableChanged);
}


ScreenCapture::~ScreenCapture() {
  if (shm_ != nullptr) wl_shm_destroy(shm_);
  if (queue_ != nullptr) wl_event_queue_destroy(queue_);
}


bool ScreenCapture::Available() const { return manager_->isActive(); }


/**
 * @brief Binds wl_shm, on a queue of our own so that Qt's is left alone.
 */

wl_shm* ScreenCapture::Shm() {
  if (shm_ != nullptr) return shm_;
  auto* app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
  wl_display* display = app != nullptr ? app->display() : nullptr;
  if (display == nullptr) return nullptr;

  queue_ = wl_display_create_queue(display);
  auto* wrapper = static_cast<wl_display*>(wl_proxy_create_wrapper(display));
  wl_proxy_set_queue(reinterpret_cast<wl_proxy*>(wrapper), queue_);
  wl_registry* registry = wl_display_get_registry(wrapper);
  wl_proxy_wrapper_destroy(wrapper);
  wl_registry_add_listener(registry, &kRegistryListener, &shm_);
  wl_display_roundtrip_queue(display, queue_);
  wl_registry_destroy(registry);
  return shm_;
}


void ScreenCapture::capture(const QString& screen_name) {
  QScreen* screen = nullptr;
  for (QScreen* candidate : QGuiApplication::screens()) {
    if (candidate->name() == screen_name) screen = candidate;
  }
  auto* native = screen != nullptr
    ? screen->nativeInterface<QNativeInterface::QWaylandScreen>() : nullptr;
  wl_output* output = native != nullptr ? native->output() : nullptr;
  wl_shm* shm = Shm();
  if (!manager_->isActive() || output == nullptr || shm == nullptr) {
    LOG(WARNING) << absl::StrCat("Cannot capture screen ",
      screen_name.toStdString(), manager_->isActive() ? ""
        : ": the compositor offers no zwlr_screencopy_manager_v1");
    emit failed(screen_name);
    return;
  }

  auto* frame = new ScreencopyFrame(
    manager_->capture_output(/*overlay_cursor=*/0, output), shm, this);
  connect(frame, &ScreencopyFrame::finished, this,
    [this, frame, screen_name](const QImage& image) {
      frame->deleteLater();
      ScreenCaptureImageProvider::Instance()->Store(screen_name, image);
      emit captured(screen_name, QStringLiteral("image://screencapture/%1/%2")
        .arg(screen_name).arg(++revision_));
    });
  connect(frame, &ScreencopyFrame::failed, this, [this, frame, screen_name]() {
    frame->deleteLater();
    emit failed(screen_name);
  });
}


QString ScreenCapture::save(const QString& screen_name, qreal x, qreal y,
    qreal width, qreal height, const QString& directory) {
  const QImage image = ScreenCaptureImageProvider::Instance()->Image(
    screen_name);
  QScreen* screen = nullptr;
  for (QScreen* candidate : QGuiApplication::screens()) {
    if (candidate->name() == screen_name) screen = candidate;
  }
  if (image.isNull() || screen == nullptr || width <= 0 || height <= 0) {
    return QString();
  }

  // Logical to captured pixels (fractional scales included).
  const qreal scale_x = image.width() /
    static_cast<qreal>(screen->geometry().width());
  const qreal scale_y = image.height() /
    static_cast<qreal>(screen->geometry().height());
  const QRect region = QRectF(x * scale_x, y * scale_y, width * scale_x,
    height * scale_y).toAlignedRect().intersected(image.rect());
  if (region.isEmpty()) return QString();
  const QImage cropped = image.copy(region);

  QByteArray png;
  QBuffer png_buffer(&png);
  png_buffer.open(QIODevice::WriteOnly);
  cropped.save(&png_buffer, "PNG");
  auto* mime = new QMimeData();
  mime->setData(QStringLiteral("image/png"), png);
  QGuiApplication::clipboard()->setMimeData(mime);

  if (directory.isEmpty()) return QString();
  QString dir = directory;
  if (dir.startsWith(QLatin1String("~/"))) dir.replace(0, 1, QDir::homePath());
  if (!QDir().mkpath(dir)) {
    LOG(WARNING) << absl::StrCat("Cannot create ", dir.toStdString());
    return QString();
  }
  const QString path = QDir(dir).filePath(QStringLiteral("Screenshot_%1.png")
    .arg(QDateTime::currentDateTime().toString(
      QStringLiteral("yyyy-MM-dd_HH-mm-ss"))));
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly) || file.write(png) != png.size()) {
    LOG(WARNING) << absl::StrCat("Cannot write ", path.toStdString());
    return QString();
  }
  return path;
}


void ScreenCapture::clear() { ScreenCaptureImageProvider::Instance()->Clear(); }

}  // namespace runtime
}  // namespace panel
