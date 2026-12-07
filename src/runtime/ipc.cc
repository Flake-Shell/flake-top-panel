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

#include "src/runtime/ipc.h"

#include "src/runtime/global_accel.h"

#include <cstdio>

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QJSEngine>
#include <QJSValue>
#include <QMetaMethod>
#include <QQmlEngine>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"

namespace panel {
namespace runtime {

namespace {

// Names of the methods a QML document declared on @p object.
QStringList DeclaredFunctions(QObject* object) {
  QStringList names;
  const QMetaObject* meta = object->metaObject();
  for (int i = IpcHandler::staticMetaObject.methodCount();
      i < meta->methodCount(); ++i) {
    const QMetaMethod method = meta->method(i);
    if (method.methodType() != QMetaMethod::Method &&
        method.methodType() != QMetaMethod::Slot) {
      continue;
    }
    QStringList params;
    for (const QByteArray& p : method.parameterNames()) {
      params.append(QString::fromLatin1(p));
    }
    names.append(QStringLiteral("%1(%2)").arg(
      QString::fromLatin1(method.name()), params.join(QStringLiteral(", "))));
  }
  return names;
}

}  // namespace


/* ---------- IpcServer ---------- */

IpcServer* IpcServer::Instance() {
  static IpcServer* instance = new IpcServer(qApp);
  return instance;
}

IpcServer::IpcServer(QObject* parent) : QObject(parent) {}

void IpcServer::EnsureExported() {
  if (exported_) return;
  exported_ = true;
  QDBusConnection bus = QDBusConnection::sessionBus();
  if (!bus.isConnected()) {
    LOG(WARNING) << absl::StrCat("IPC: no session bus, IPC is disabled.");
    return;
  }
  bus.registerObject(QString::fromLatin1(kIpcPath), this,
    QDBusConnection::ExportAllSlots);
  if (!bus.registerService(QString::fromLatin1(kIpcService))) {
    LOG(WARNING) << absl::StrCat("IPC: could not own ", kIpcService,
      ", is another instance running?");
  }
}

void IpcServer::Register(IpcHandler* handler) {
  EnsureExported();
  if (!handlers_.contains(handler)) handlers_.append(handler);
}

void IpcServer::Unregister(IpcHandler* handler) {
  handlers_.removeAll(handler);
}

void IpcServer::Register(GlobalShortcut* shortcut) {
  EnsureExported();
  if (!shortcuts_.contains(shortcut)) shortcuts_.append(shortcut);
}

void IpcServer::Unregister(GlobalShortcut* shortcut) {
  shortcuts_.removeAll(shortcut);
}

QString IpcServer::Call(const QString& target, const QString& function,
    const QStringList& args) {
  for (const QPointer<IpcHandler>& handler : handlers_) {
    if (!handler || !handler->Enabled() || handler->Target() != target) {
      continue;
    }
    QJSEngine* engine = qjsEngine(handler);
    if (engine == nullptr) continue;

    QJSValue self = engine->toScriptValue(static_cast<QObject*>(handler));
    QJSValue fn = self.property(function);
    if (!fn.isCallable()) continue;

    QJSValueList js_args;
    for (const QString& arg : args) js_args.append(QJSValue(arg));
    const QJSValue result = fn.callWithInstance(self, js_args);
    if (result.isError()) {
      return QStringLiteral("error: ") + result.toString();
    }
    return result.isUndefined() ? QString() : result.toString();
  }
  return QStringLiteral("error: no function '%1' on target '%2'")
    .arg(function, target);
}

bool IpcServer::Shortcut(const QString& name, const QString& action) {
  bool found = false;
  for (const QPointer<GlobalShortcut>& shortcut : shortcuts_) {
    if (!shortcut || shortcut->Name() != name) continue;
    found = true;
    if (action != QLatin1String("release")) emit shortcut->pressed();
    if (action != QLatin1String("press")) emit shortcut->released();
  }
  return found;
}

QStringList IpcServer::List() {
  QStringList lines;
  for (const QPointer<IpcHandler>& handler : handlers_) {
    if (!handler) continue;
    for (const QString& fn : DeclaredFunctions(handler)) {
      lines.append(QStringLiteral("call %1 %2").arg(handler->Target(), fn));
    }
  }
  for (const QPointer<GlobalShortcut>& shortcut : shortcuts_) {
    if (!shortcut) continue;
    lines.append(QStringLiteral("shortcut %1  # %2").arg(shortcut->Name(),
      shortcut->Description()));
  }
  lines.removeDuplicates();
  return lines;
}


/* ---------- IpcHandler ---------- */

IpcHandler::~IpcHandler() {
  IpcServer::Instance()->Unregister(this);
}

void IpcHandler::componentComplete() {
  IpcServer::Instance()->Register(this);
}

void IpcHandler::SetTarget(const QString& target) {
  if (target_ == target) return;
  target_ = target;
  emit targetChanged();
}

void IpcHandler::SetEnabled(bool enabled) {
  if (enabled_ == enabled) return;
  enabled_ = enabled;
  emit enabledChanged();
}


/* ---------- GlobalShortcut ---------- */

GlobalShortcut::~GlobalShortcut() {
  IpcServer::Instance()->Unregister(this);
  if (!key_.isEmpty()) GlobalAccel::Instance()->Unregister(this);
}

void GlobalShortcut::componentComplete() {
  IpcServer::Instance()->Register(this);
  if (!key_.isEmpty()) GlobalAccel::Instance()->Register(this);
}

void GlobalShortcut::SetName(const QString& name) {
  if (name_ == name) return;
  name_ = name;
  emit nameChanged();
}


/* ---------- Client ---------- */

int RunIpcClient(const QStringList& args) {
  auto usage = []() {
    std::fprintf(stderr,
      "Usage:\n"
      "  flake-top-panel ipc call <target> <function> [args...]\n"
      "  flake-top-panel ipc shortcut <name> [press|release]\n"
      "  flake-top-panel ipc list\n");
    return 2;
  };
  if (args.isEmpty()) return usage();

  QDBusInterface iface(QString::fromLatin1(kIpcService),
    QString::fromLatin1(kIpcPath), QString::fromLatin1(kIpcInterface),
    QDBusConnection::sessionBus());
  if (!iface.isValid()) {
    std::fprintf(stderr, "The shell is not running.\n");
    return 1;
  }

  const QString command = args.first();
  if (command == QLatin1String("call") && args.size() >= 3) {
    QDBusReply<QString> reply = iface.call(QStringLiteral("Call"), args.at(1),
      args.at(2), QStringList(args.mid(3)));
    if (!reply.isValid()) {
      std::fprintf(stderr, "%s\n", qPrintable(reply.error().message()));
      return 1;
    }
    if (!reply.value().isEmpty()) {
      std::printf("%s\n", qPrintable(reply.value()));
    }
    return reply.value().startsWith(QLatin1String("error:")) ? 1 : 0;
  }
  if (command == QLatin1String("shortcut") && args.size() >= 2) {
    QDBusReply<bool> reply = iface.call(QStringLiteral("Shortcut"),
      args.at(1), args.value(2, QStringLiteral("trigger")));
    if (!reply.isValid() || !reply.value()) {
      std::fprintf(stderr, "No shortcut named '%s'.\n", qPrintable(args.at(1)));
      return 1;
    }
    return 0;
  }
  if (command == QLatin1String("list")) {
    QDBusReply<QStringList> reply = iface.call(QStringLiteral("List"));
    for (const QString& line : reply.value()) {
      std::printf("%s\n", qPrintable(line));
    }
    return reply.isValid() ? 0 : 1;
  }
  return usage();
}

}  // namespace runtime
}  // namespace panel
