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

#ifndef SRC_RUNTIME_FILE_VIEW_H_
#define SRC_RUNTIME_FILE_VIEW_H_

#include <QByteArray>
#include <QFileSystemWatcher>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QString>

namespace panel {
namespace runtime {

/**
 * @brief Error codes reported by @c FileView::loadFailed.
 */
class FileViewError : public QObject {
  Q_OBJECT

 public:
  enum Enum {
    Success = 0,
    Unknown = 1,
    FileNotFound = 2,
    PermissionDenied = 3,
    NotAFile = 4,
  };
  Q_ENUM(Enum)
};


/**
 * @brief An object whose QML-declared properties map to a JSON object.
 *
 * @details Properties whose value is another @c JsonObject become nested
 *          JSON objects. Any property change emits @c changed, which the
 *          owning @c JsonAdapter forwards.
 */
class JsonObject : public QObject, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)

 public:
  explicit JsonObject(QObject* parent = nullptr);

  void classBegin() override {}
  void componentComplete() override;

  // Serializes all declared properties.
  QJsonObject Serialize() const;
  // Writes values found in @p json; missing keys keep their value.
  void Deserialize(const QJsonObject& json);

 signals:
  void changed();

 private slots:
  void OnPropertyChanged();

 private:
  void Watch();
  bool watching_ = false;
};


/**
 * @brief Root @c JsonObject used as the adapter of a @c FileView.
 */
class JsonAdapter : public JsonObject {
  Q_OBJECT

 public:
  explicit JsonAdapter(QObject* parent = nullptr) : JsonObject(parent) {}
};


/**
 * @brief Reads, watches and writes a text file.
 *
 * @details With an @c adapter, the file is parsed as JSON into it when
 *          loaded, and @c writeAdapter() serializes the adapter back.
 */
class FileView : public QObject, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)
  Q_PROPERTY(QString path READ Path WRITE SetPath NOTIFY pathChanged)
  Q_PROPERTY(bool watchChanges READ WatchChanges WRITE SetWatchChanges
    NOTIFY watchChangesChanged)
  Q_PROPERTY(bool blockWrites READ BlockWrites WRITE SetBlockWrites
    NOTIFY blockWritesChanged)
  Q_PROPERTY(bool blockLoading MEMBER block_loading_ NOTIFY blockLoadingChanged)
  Q_PROPERTY(bool preload MEMBER preload_ NOTIFY preloadChanged)
  Q_PROPERTY(bool printErrors MEMBER print_errors_ NOTIFY printErrorsChanged)
  Q_PROPERTY(bool atomicWrites MEMBER atomic_writes_
    NOTIFY atomicWritesChanged)
  Q_PROPERTY(panel::runtime::JsonObject* adapter READ Adapter WRITE SetAdapter
    NOTIFY adapterChanged)
  Q_CLASSINFO("DefaultProperty", "adapter")

 public:
  explicit FileView(QObject* parent = nullptr);

  void classBegin() override {}
  void componentComplete() override;

  QString Path() const { return path_; }
  void SetPath(const QString& path);
  bool WatchChanges() const { return watch_changes_; }
  void SetWatchChanges(bool watch);
  bool BlockWrites() const { return block_writes_; }
  void SetBlockWrites(bool block);
  bool Loaded() const { return loaded_; }
  JsonObject* Adapter() const { return adapter_; }
  void SetAdapter(JsonObject* adapter);

  Q_INVOKABLE QString text();
  Q_INVOKABLE QByteArray data();
  Q_INVOKABLE void setText(const QString& text);
  Q_INVOKABLE void setData(const QByteArray& data);
  Q_INVOKABLE void reload();
  Q_INVOKABLE void writeAdapter();
  Q_INVOKABLE bool waitForJob() { return true; }

 signals:
  void pathChanged();
  void watchChangesChanged();
  void blockWritesChanged();
  void blockLoadingChanged();
  void preloadChanged();
  void printErrorsChanged();
  void atomicWritesChanged();
  void adapterChanged();
  void loaded();
  void loadFailed(int error);
  void fileChanged();
  void saved();
  void saveFailed(int error);
  void adapterUpdated();

 private:
  QString LocalPath() const;
  void Load();
  void Write(const QByteArray& data);
  void UpdateWatch();
  void OnWatchedPathChanged();

  QString path_;
  bool watch_changes_ = false;
  bool block_writes_ = false;
  bool block_loading_ = false;
  bool preload_ = true;
  bool print_errors_ = true;
  bool atomic_writes_ = true;
  bool completed_ = false;
  bool loaded_ = false;
  bool deserializing_ = false;
  QByteArray content_;
  QByteArray last_written_;
  QPointer<JsonObject> adapter_;
  QFileSystemWatcher* watcher_ = nullptr;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_FILE_VIEW_H_
