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

#include "src/runtime/global_accel.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusObjectPath>
#include <QKeySequence>
#include <QList>
#include <QStringList>

#include "absl/log/log.h"
#include "src/runtime/ipc.h"

namespace {

// One key sequence as KGlobalAccel sends it: (ai) of four Qt key
// combinations, unused ones 0.
struct KeySequenceArg {
  int keys[4] = {0, 0, 0, 0};
};

QDBusArgument& operator<<(QDBusArgument& arg, const KeySequenceArg& seq) {
  arg.beginStructure();
  arg << QList<int>{seq.keys[0], seq.keys[1], seq.keys[2], seq.keys[3]};
  arg.endStructure();
  return arg;
}

const QDBusArgument& operator>>(const QDBusArgument& arg,
    KeySequenceArg& seq) {
  QList<int> keys;
  arg.beginStructure();
  arg >> keys;
  arg.endStructure();
  for (int i = 0; i < 4 && i < keys.size(); ++i) seq.keys[i] = keys[i];
  return arg;
}

}  // namespace

Q_DECLARE_METATYPE(KeySequenceArg)

namespace panel {
namespace runtime {

namespace {

constexpr char kService[] = "org.kde.kglobalaccel";
constexpr char kPath[] = "/kglobalaccel";
constexpr char kInterface[] = "org.kde.KGlobalAccel";
constexpr char kComponentInterface[] = "org.kde.kglobalaccel.Component";
constexpr char kComponent[] = "flake-top-panel";
constexpr char kComponentFriendly[] = "Flake Top Panel";

// KGlobalAccel's setShortcutKeys flags.
constexpr uint kSetPresent = 2;
constexpr uint kIsDefault = 8;

QDBusMessage Call(const char* method) {
  return QDBusMessage::createMethodCall(QString::fromLatin1(kService),
    QString::fromLatin1(kPath), QString::fromLatin1(kInterface),
    QString::fromLatin1(method));
}

QStringList ActionId(const GlobalShortcut* shortcut) {
  const QString friendly = shortcut->Description().isEmpty()
    ? shortcut->Name() : shortcut->Description();
  return {QString::fromLatin1(kComponent), shortcut->Name(),
          QString::fromLatin1(kComponentFriendly), friendly};
}

}  // namespace


GlobalAccel* GlobalAccel::Instance() {
  static GlobalAccel* instance = new GlobalAccel(qApp);
  return instance;
}


GlobalAccel::GlobalAccel(QObject* parent) : QObject(parent) {
  qDBusRegisterMetaType<KeySequenceArg>();
  qDBusRegisterMetaType<QList<KeySequenceArg>>();
}


GlobalAccel::~GlobalAccel() {
  // Give the keys back, so that a bare Super does not stay taken by a
  // panel that is gone.
  for (auto it = shortcuts_.cbegin(); it != shortcuts_.cend(); ++it) {
    if (!it.value()) continue;
    QDBusMessage message = Call("setInactive");
    message << ActionId(it.value());
    QDBusConnection::sessionBus().call(message, QDBus::Block, 500);
  }
}


bool GlobalAccel::Available() {
  if (!checked_) {
    checked_ = true;
    QDBusConnectionInterface* bus =
      QDBusConnection::sessionBus().interface();
    available_ = bus != nullptr &&
      bus->isServiceRegistered(QString::fromLatin1(kService));
    if (!available_) {
      LOG(WARNING) << "Global shortcuts: no " << kService
        << " on the session bus; shortcuts only work over IPC.";
    }
  }
  return available_;
}


int GlobalAccel::ParseKey(const QString& key) {
  const QStringList parts = key.split(QLatin1Char('+'), Qt::SkipEmptyParts);
  if (parts.isEmpty()) return 0;

  int modifiers = 0;
  QStringList rest;
  for (const QString& raw : parts) {
    const QString part = raw.trimmed().toLower();
    if (part == QLatin1String("meta") || part == QLatin1String("super") ||
        part == QLatin1String("win")) {
      modifiers |= Qt::MetaModifier;
    } else if (part == QLatin1String("ctrl") ||
        part == QLatin1String("control")) {
      modifiers |= Qt::ControlModifier;
    } else if (part == QLatin1String("alt")) {
      modifiers |= Qt::AltModifier;
    } else if (part == QLatin1String("shift")) {
      modifiers |= Qt::ShiftModifier;
    } else {
      rest << raw.trimmed();
    }
  }
  // Modifiers alone, such as a bare Super.
  if (rest.isEmpty()) return modifiers;
  if (rest.size() != 1) return 0;

  const QKeySequence sequence =
    QKeySequence::fromString(rest.first(), QKeySequence::PortableText);
  if (sequence.count() != 1) return 0;
  return modifiers | sequence[0].toCombined();
}


void GlobalAccel::Register(GlobalShortcut* shortcut) {
  if (shortcut->Key().isEmpty() || shortcut->Name().isEmpty()) return;
  const int key = ParseKey(shortcut->Key());
  if (key == 0) {
    LOG(WARNING) << "Global shortcuts: cannot read the key \""
      << shortcut->Key().toStdString() << "\" of "
      << shortcut->Name().toStdString() << ".";
    return;
  }
  if (!Available()) return;

  shortcuts_.insert(shortcut->Name(), shortcut);
  ConnectComponent();

  QDBusConnection bus = QDBusConnection::sessionBus();
  const QStringList id = ActionId(shortcut);
  KeySequenceArg sequence;
  sequence.keys[0] = key;
  const QList<KeySequenceArg> keys{sequence};

  // In order on one connection: create the action, set its default, then
  // make it present, which takes the default unless the compositor already
  // has a key for it.
  QDBusMessage do_register = Call("doRegister");
  do_register << id;
  bus.asyncCall(do_register);

  QDBusMessage set_default = Call("setShortcutKeys");
  set_default << id << QVariant::fromValue(keys) << kIsDefault;
  bus.asyncCall(set_default);

  QDBusMessage set_present = Call("setShortcutKeys");
  set_present << id << QVariant::fromValue(keys) << kSetPresent;
  auto* watcher = new QDBusPendingCallWatcher(bus.asyncCall(set_present),
    this);
  const QString name = shortcut->Name();
  const QString wanted = shortcut->Key();
  connect(watcher, &QDBusPendingCallWatcher::finished, this,
    [name, wanted](QDBusPendingCallWatcher* call) {
      call->deleteLater();
      QDBusPendingReply<QList<KeySequenceArg>> reply = *call;
      if (reply.isError()) {
        LOG(WARNING) << "Global shortcuts: could not register "
          << name.toStdString() << ": "
          << reply.error().message().toStdString();
        return;
      }
      const QList<KeySequenceArg> active = reply.value();
      const int got = active.isEmpty() ? 0 : active.first().keys[0];
      LOG(INFO) << "Global shortcuts: asked for " << wanted.toStdString()
        << " for " << name.toStdString() << "; the compositor has "
        << QKeySequence(got).toString().toStdString()
        << " (0x" << std::hex << got << std::dec << ").";
    });
}


void GlobalAccel::Unregister(GlobalShortcut* shortcut) {
  auto it = shortcuts_.find(shortcut->Name());
  if (it == shortcuts_.end() || it.value() != shortcut) return;
  shortcuts_.erase(it);
  QDBusMessage message = Call("setInactive");
  message << ActionId(shortcut);
  // Blocking: this also runs as the panel quits, when an asynchronous call
  // might never leave.
  QDBusConnection::sessionBus().call(message, QDBus::Block, 500);
}


/**
 * @brief Listens to the component's globalShortcutPressed, once.
 */

void GlobalAccel::ConnectComponent() {
  if (component_connected_) return;
  component_connected_ = true;

  QDBusMessage message = Call("getComponent");
  message << QString::fromLatin1(kComponent);
  // The component exists once an action of it is registered; ask after.
  QMetaObject::invokeMethod(this, [this, message]() {
    auto* watcher = new QDBusPendingCallWatcher(
      QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
      [this](QDBusPendingCallWatcher* call) {
        call->deleteLater();
        QDBusPendingReply<QDBusObjectPath> reply = *call;
        if (reply.isError()) {
          LOG(WARNING) << "Global shortcuts: no component path: "
            << reply.error().message().toStdString();
          component_connected_ = false;
          return;
        }
        QDBusConnection::sessionBus().connect(QString::fromLatin1(kService),
          reply.value().path(), QString::fromLatin1(kComponentInterface),
          QStringLiteral("globalShortcutPressed"), this,
          SLOT(OnPressed(QString, QString, qlonglong)));
      });
  }, Qt::QueuedConnection);
}


void GlobalAccel::OnPressed(const QString& component, const QString& action,
    qlonglong) {
  if (component != QLatin1String(kComponent)) return;
  const QPointer<GlobalShortcut> shortcut = shortcuts_.value(action);
  if (!shortcut) return;
  emit shortcut->pressed();
  // KGlobalAccel only tells of presses.
  emit shortcut->released();
}

}  // namespace runtime
}  // namespace panel
