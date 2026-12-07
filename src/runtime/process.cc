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

#include "src/runtime/process.h"

#include <signal.h>

#include <QUrl>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

namespace panel {
namespace runtime {

/* ---------- StdioCollector ---------- */

StdioCollector::StdioCollector(QObject* parent) : DataStreamParser(parent) {}

void StdioCollector::SetWaitForEnd(bool value) {
  if (wait_for_end_ == value) return;
  wait_for_end_ = value;
  emit waitForEndChanged();
}

void StdioCollector::Feed(const QByteArray& data) {
  if (data.isEmpty()) return;
  if (wait_for_end_) {
    pending_.append(data);
    return;
  }
  buffer_.append(data);
  emit dataChanged();
  emit textChanged();
}

void StdioCollector::Finish() {
  if (wait_for_end_) {
    buffer_ = pending_;
    pending_.clear();
    emit dataChanged();
    emit textChanged();
  }
  emit streamFinished();
}

void StdioCollector::Reset() {
  pending_.clear();
  if (!buffer_.isEmpty()) {
    buffer_.clear();
    // Listeners only care about the final value of a run.
  }
}


/* ---------- SplitParser ---------- */

SplitParser::SplitParser(QObject* parent) : DataStreamParser(parent) {}

void SplitParser::SetSplitMarker(const QString& marker) {
  if (marker_ == marker) return;
  marker_ = marker;
  emit splitMarkerChanged();
}

void SplitParser::Feed(const QByteArray& data) {
  buffer_.append(data);
  const QByteArray marker = marker_.toUtf8();
  if (marker.isEmpty()) {
    emit read(QString::fromUtf8(buffer_));
    buffer_.clear();
    return;
  }
  qsizetype index;
  while ((index = buffer_.indexOf(marker)) != -1) {
    const QByteArray chunk = buffer_.left(index);
    buffer_.remove(0, index + marker.size());
    emit read(QString::fromUtf8(chunk));
  }
}

void SplitParser::Finish() {
  if (!buffer_.isEmpty()) {
    const QByteArray rest = buffer_;
    buffer_.clear();
    emit read(QString::fromUtf8(rest));
  }
}

void SplitParser::Reset() {
  buffer_.clear();
}


/* ---------- Process ---------- */

Process::Process(QObject* parent) : QObject(parent) {}

Process::~Process() {
  if (process_ != nullptr) {
    process_->disconnect(this);
    if (process_->state() != QProcess::NotRunning) {
      process_->kill();
      process_->waitForFinished(200);
    }
  }
}

void Process::componentComplete() {
  completed_ = true;
  if (running_ && process_ == nullptr) Start();
}

void Process::SetCommand(const QStringList& command) {
  if (command_ == command) return;
  command_ = command;
  emit commandChanged();
}

void Process::SetRunning(bool running) {
  if (running) {
    if (process_ != nullptr) return;
    if (!running_) {
      running_ = true;
      emit runningChanged();
    }
    if (completed_) Start();
  } else {
    Stop();
    if (running_) {
      running_ = false;
      emit runningChanged();
    }
  }
}

void Process::SetWorkingDirectory(const QString& dir) {
  if (working_directory_ == dir) return;
  working_directory_ = dir;
  emit workingDirectoryChanged();
}

void Process::SetEnvironment(const QVariantMap& env) {
  if (environment_ == env) return;
  environment_ = env;
  emit environmentChanged();
}

void Process::SetClearEnvironment(bool value) {
  if (clear_environment_ == value) return;
  clear_environment_ = value;
  emit clearEnvironmentChanged();
}

void Process::SetStdinEnabled(bool value) {
  if (stdin_enabled_ == value) return;
  stdin_enabled_ = value;
  emit stdinEnabledChanged();
}

void Process::SetStdout(DataStreamParser* parser) {
  if (stdout_ == parser) return;
  stdout_ = parser;
  emit stdoutChanged();
}

void Process::SetStderr(DataStreamParser* parser) {
  if (stderr_ == parser) return;
  stderr_ = parser;
  emit stderrChanged();
}

QVariant Process::ProcessId() const {
  if (process_ == nullptr || process_->processId() == 0) return QVariant();
  return QVariant::fromValue(process_->processId());
}

void Process::exec(const QJSValue& command) {
  QStringList argv;
  QJSValue cmd = command;
  if (command.isObject() && !command.isArray() &&
      command.hasProperty(QStringLiteral("command"))) {
    cmd = command.property(QStringLiteral("command"));
    if (command.hasProperty(QStringLiteral("workingDirectory"))) {
      SetWorkingDirectory(command.property(
        QStringLiteral("workingDirectory")).toString());
    }
    if (command.hasProperty(QStringLiteral("environment"))) {
      SetEnvironment(command.property(QStringLiteral("environment"))
        .toVariant().toMap());
    }
  }
  for (const QVariant& v : cmd.toVariant().toList()) argv.append(v.toString());

  SetRunning(false);
  SetCommand(argv);
  SetRunning(true);
}

void Process::write(const QString& data) {
  if (process_ != nullptr) process_->write(data.toUtf8());
}

void Process::signal(int sig) {
  if (process_ != nullptr && process_->processId() > 0) {
    ::kill(static_cast<pid_t>(process_->processId()), sig);
  }
}

void Process::startDetached() {
  if (command_.isEmpty()) return;
  QProcess detached;
  detached.setProgram(command_.first());
  detached.setArguments(command_.mid(1));
  detached.setProcessEnvironment(BuildEnvironment());
  if (!working_directory_.isEmpty()) {
    detached.setWorkingDirectory(working_directory_);
  }
  detached.startDetached();
}

QProcessEnvironment Process::BuildEnvironment() const {
  QProcessEnvironment env = clear_environment_
    ? QProcessEnvironment() : QProcessEnvironment::systemEnvironment();
  for (auto it = environment_.begin(); it != environment_.end(); ++it) {
    if (it.value().isNull() || !it.value().isValid()) {
      env.remove(it.key());
    } else {
      env.insert(it.key(), it.value().toString());
    }
  }
  return env;
}

void Process::Start() {
  if (command_.isEmpty()) {
    LOG(WARNING) << absl::StrCat("Process started with an empty command.");
    running_ = false;
    emit runningChanged();
    return;
  }

  if (stdout_) stdout_->Reset();
  if (stderr_) stderr_->Reset();

  process_ = new QProcess(this);
  process_->setProgram(command_.first());
  process_->setArguments(command_.mid(1));
  process_->setProcessEnvironment(BuildEnvironment());
  if (!working_directory_.isEmpty()) {
    const QUrl url(working_directory_);
    process_->setWorkingDirectory(url.isLocalFile() ? url.toLocalFile()
      : working_directory_);
  }
  if (!stdin_enabled_) {
    process_->setStandardInputFile(QProcess::nullDevice());
  }

  QProcess* proc = process_;
  connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc]() {
    const QByteArray data = proc->readAllStandardOutput();
    if (stdout_) stdout_->Feed(data);
  });
  connect(proc, &QProcess::readyReadStandardError, this, [this, proc]() {
    const QByteArray data = proc->readAllStandardError();
    if (stderr_) stderr_->Feed(data);
  });
  connect(proc, &QProcess::started, this, [this]() {
    emit processIdChanged();
    emit started();
  });
  connect(proc, &QProcess::finished, this,
    [this, proc](int code, QProcess::ExitStatus status) {
      if (proc != process_) return;
      OnFinished(code, status);
    });
  connect(proc, &QProcess::errorOccurred, this,
    [this, proc](QProcess::ProcessError error) {
      if (error != QProcess::FailedToStart || proc != process_) return;
      LOG(WARNING) << absl::StrCat("Failed to start process: ",
        command_.join(' ').toStdString());
      OnFinished(-1, QProcess::CrashExit);
    });

  proc->start();
}

void Process::Stop() {
  if (process_ == nullptr) return;
  QProcess* proc = process_;
  process_ = nullptr;
  proc->disconnect(this);
  if (proc->state() != QProcess::NotRunning) {
    proc->terminate();
    QObject::connect(proc, &QProcess::finished, proc, &QObject::deleteLater);
    if (!proc->waitForFinished(100)) proc->kill();
  } else {
    proc->deleteLater();
  }
  emit processIdChanged();
}

void Process::OnFinished(int exit_code, QProcess::ExitStatus status) {
  QProcess* proc = process_;
  if (proc != nullptr) {
    if (stdout_) stdout_->Feed(proc->readAllStandardOutput());
    if (stderr_) stderr_->Feed(proc->readAllStandardError());
    process_ = nullptr;
    proc->disconnect(this);
    proc->deleteLater();
  }
  if (stdout_) stdout_->Finish();
  if (stderr_) stderr_->Finish();

  running_ = false;
  emit processIdChanged();
  emit runningChanged();
  emit exited(exit_code, static_cast<int>(status));
}

}  // namespace runtime
}  // namespace panel
