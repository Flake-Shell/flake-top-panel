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

#include "src/runtime/desktop_entries.h"

#include <QProcess>
#include <QRegularExpression>

#include <KSycoca>

namespace panel {
namespace runtime {

namespace {

QString StripDesktop(QString id) {
  if (id.endsWith(QLatin1String(".desktop"))) id.chop(8);
  return id;
}

// Drops field codes (%f, %U, ...) that only make sense with arguments.
QStringList SplitExec(QString exec) {
  exec.remove(QRegularExpression(QStringLiteral("%[fFuUdDnNickvm]")));
  return QProcess::splitCommand(exec.trimmed());
}

void Launch(QStringList argv, bool terminal, const QString& directory) {
  if (argv.isEmpty()) return;
  if (terminal) {
    argv.prepend(QStringLiteral("-e"));
    argv.prepend(qEnvironmentVariable("TERMINAL", QStringLiteral("xterm")));
  }
  const QString program = argv.takeFirst();
  QProcess::startDetached(program, argv, directory);
}

}  // namespace


/* ---------- DesktopAction ---------- */

DesktopAction::DesktopAction(const KServiceAction& action, bool terminal,
    const QString& working_directory, QObject* parent)
    : QObject(parent), action_(action), terminal_(terminal),
      working_directory_(working_directory) {}

QStringList DesktopAction::Command() const {
  return SplitExec(action_.exec());
}

void DesktopAction::execute() {
  Launch(Command(), terminal_, working_directory_);
}


/* ---------- DesktopEntry ---------- */

DesktopEntry::DesktopEntry(const KService::Ptr& service, QObject* parent)
    : QObject(parent), service_(service),
      id_(StripDesktop(service->storageId())) {
  for (const KServiceAction& action : service->actions()) {
    if (action.noDisplay() || action.isSeparator()) continue;
    actions_.append(new DesktopAction(action, service->terminal(),
      service->workingDirectory(), this));
  }
}

QStringList DesktopEntry::Command() const {
  return SplitExec(service_->exec());
}

void DesktopEntry::execute() {
  Launch(Command(), service_->terminal(), service_->workingDirectory());
}


/* ---------- DesktopEntries ---------- */

DesktopEntries::DesktopEntries(QObject* parent)
    : QObject(parent), applications_(new ObjectListModel(this)) {
  Rebuild();
  connect(KSycoca::self(), &KSycoca::databaseChanged, this,
    &DesktopEntries::Rebuild);
}

void DesktopEntries::Rebuild() {
  const QList<DesktopEntry*> old = entries_;
  entries_.clear();
  QList<QObject*> objects;
  for (const KService::Ptr& service : KService::allServices()) {
    if (!service->isApplication()) continue;
    auto* entry = new DesktopEntry(service, this);
    entries_.append(entry);
    objects.append(entry);
  }
  applications_->Set(objects);
  for (DesktopEntry* entry : old) entry->deleteLater();
}

DesktopEntry* DesktopEntries::byId(const QString& raw_id) const {
  if (raw_id.isEmpty()) return nullptr;
  const QString id = StripDesktop(raw_id);
  for (DesktopEntry* entry : entries_) {
    if (entry->Id() == id) return entry;
  }
  for (DesktopEntry* entry : entries_) {
    if (entry->Id().compare(id, Qt::CaseInsensitive) == 0) return entry;
  }
  return nullptr;
}

DesktopEntry* DesktopEntries::heuristicLookup(const QString& name) const {
  if (name.isEmpty()) return nullptr;
  if (DesktopEntry* exact = byId(name)) return exact;
  for (DesktopEntry* entry : entries_) {
    if (entry->StartupClass().compare(name, Qt::CaseInsensitive) == 0) {
      return entry;
    }
  }
  for (DesktopEntry* entry : entries_) {
    if (entry->Id().section('.', -1).compare(name, Qt::CaseInsensitive) == 0 ||
        entry->Name().compare(name, Qt::CaseInsensitive) == 0) {
      return entry;
    }
  }
  return nullptr;
}

}  // namespace runtime
}  // namespace panel
