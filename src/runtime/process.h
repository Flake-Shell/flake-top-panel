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

#ifndef SRC_RUNTIME_PROCESS_H_
#define SRC_RUNTIME_PROCESS_H_

#include <QByteArray>
#include <QJSValue>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QQmlParserStatus>
#include <QStringList>
#include <QVariantMap>

namespace panel {
namespace runtime {

/**
 * @brief Base class of objects that consume a process output stream.
 */
class DataStreamParser : public QObject {
  Q_OBJECT

 public:
  explicit DataStreamParser(QObject* parent = nullptr) : QObject(parent) {}

  // Feeds a chunk of the stream.
  virtual void Feed(const QByteArray& data) = 0;
  // Signals the end of the stream.
  virtual void Finish() = 0;
  // Drops buffered data before a new run.
  virtual void Reset() = 0;
};


/**
 * @brief Collects a whole stream, then emits @c streamFinished.
 */
class StdioCollector : public DataStreamParser {
  Q_OBJECT
  Q_PROPERTY(QString text READ Text NOTIFY textChanged)
  Q_PROPERTY(QByteArray data READ Data NOTIFY dataChanged)
  Q_PROPERTY(bool waitForEnd READ WaitForEnd WRITE SetWaitForEnd
    NOTIFY waitForEndChanged)

 public:
  explicit StdioCollector(QObject* parent = nullptr);

  QString Text() const { return QString::fromUtf8(buffer_); }
  QByteArray Data() const { return buffer_; }
  bool WaitForEnd() const { return wait_for_end_; }
  void SetWaitForEnd(bool value);

  void Feed(const QByteArray& data) override;
  void Finish() override;
  void Reset() override;

 signals:
  void textChanged();
  void dataChanged();
  void waitForEndChanged();
  void streamFinished();

 private:
  QByteArray buffer_;
  QByteArray pending_;
  bool wait_for_end_ = true;
};


/**
 * @brief Splits a stream by a marker and emits @c read for each chunk.
 */
class SplitParser : public DataStreamParser {
  Q_OBJECT
  Q_PROPERTY(QString splitMarker READ SplitMarker WRITE SetSplitMarker
    NOTIFY splitMarkerChanged)

 public:
  explicit SplitParser(QObject* parent = nullptr);

  QString SplitMarker() const { return marker_; }
  void SetSplitMarker(const QString& marker);

  void Feed(const QByteArray& data) override;
  void Finish() override;
  void Reset() override;

 signals:
  void splitMarkerChanged();
  void read(const QString& data);

 private:
  QString marker_ = QStringLiteral("\n");
  QByteArray buffer_;
};


/**
 * @brief A child process controlled from QML.
 *
 * @details Setting @c running to true starts @c command; the property falls
 *          back to false when the process exits. Output is routed to the
 *          optional @c stdout / @c stderr parsers.
 */
class Process : public QObject, public QQmlParserStatus {
  Q_OBJECT
  Q_INTERFACES(QQmlParserStatus)
  Q_PROPERTY(QStringList command READ Command WRITE SetCommand
    NOTIFY commandChanged)
  Q_PROPERTY(bool running READ Running WRITE SetRunning NOTIFY runningChanged)
  Q_PROPERTY(QString workingDirectory READ WorkingDirectory
    WRITE SetWorkingDirectory NOTIFY workingDirectoryChanged)
  Q_PROPERTY(QVariantMap environment READ Environment WRITE SetEnvironment
    NOTIFY environmentChanged)
  Q_PROPERTY(bool clearEnvironment READ ClearEnvironment
    WRITE SetClearEnvironment NOTIFY clearEnvironmentChanged)
  Q_PROPERTY(bool stdinEnabled READ StdinEnabled WRITE SetStdinEnabled
    NOTIFY stdinEnabledChanged)
  Q_PROPERTY(panel::runtime::DataStreamParser* stdout READ Stdout
    WRITE SetStdout NOTIFY stdoutChanged)
  Q_PROPERTY(panel::runtime::DataStreamParser* stderr READ Stderr
    WRITE SetStderr NOTIFY stderrChanged)
  Q_PROPERTY(QVariant processId READ ProcessId NOTIFY processIdChanged)

 public:
  explicit Process(QObject* parent = nullptr);
  ~Process() override;

  void classBegin() override {}
  void componentComplete() override;

  QStringList Command() const { return command_; }
  void SetCommand(const QStringList& command);
  bool Running() const { return running_; }
  void SetRunning(bool running);
  QString WorkingDirectory() const { return working_directory_; }
  void SetWorkingDirectory(const QString& dir);
  QVariantMap Environment() const { return environment_; }
  void SetEnvironment(const QVariantMap& env);
  bool ClearEnvironment() const { return clear_environment_; }
  void SetClearEnvironment(bool value);
  bool StdinEnabled() const { return stdin_enabled_; }
  void SetStdinEnabled(bool value);
  DataStreamParser* Stdout() const { return stdout_; }
  void SetStdout(DataStreamParser* parser);
  DataStreamParser* Stderr() const { return stderr_; }
  void SetStderr(DataStreamParser* parser);
  QVariant ProcessId() const;

  // Sets @c command and (re)starts the process.
  Q_INVOKABLE void exec(const QJSValue& command);
  Q_INVOKABLE void write(const QString& data);
  Q_INVOKABLE void signal(int sig);
  Q_INVOKABLE void startDetached();

 signals:
  void commandChanged();
  void runningChanged();
  void workingDirectoryChanged();
  void environmentChanged();
  void clearEnvironmentChanged();
  void stdinEnabledChanged();
  void stdoutChanged();
  void stderrChanged();
  void processIdChanged();
  void started();
  void exited(int exitCode, int exitStatus);

 private:
  void Start();
  void Stop();
  void OnFinished(int exit_code, QProcess::ExitStatus status);
  QProcessEnvironment BuildEnvironment() const;

  QStringList command_;
  bool running_ = false;
  bool completed_ = false;
  QString working_directory_;
  QVariantMap environment_;
  bool clear_environment_ = false;
  bool stdin_enabled_ = false;
  QPointer<DataStreamParser> stdout_;
  QPointer<DataStreamParser> stderr_;
  QProcess* process_ = nullptr;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_PROCESS_H_
