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

#ifndef SRC_RUNTIME_DESKTOP_ENTRIES_H_
#define SRC_RUNTIME_DESKTOP_ENTRIES_H_

#include <QObject>
#include <QStringList>

#include <KService>
#include <KServiceAction>

#include "src/runtime/models.h"

namespace panel {
namespace runtime {

/**
 * @brief One action of a desktop entry ([Desktop Action ...]), such as
 *        "New Window".
 */
class DesktopAction : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString id READ Id CONSTANT)
  Q_PROPERTY(QString name READ Name CONSTANT)
  Q_PROPERTY(QString icon READ Icon CONSTANT)
  Q_PROPERTY(QString execString READ ExecString CONSTANT)
  /** The Exec line split into arguments, field codes removed. */
  Q_PROPERTY(QStringList command READ Command CONSTANT)
  Q_PROPERTY(bool runInTerminal READ RunInTerminal CONSTANT)

 public:
  DesktopAction(const KServiceAction& action, bool terminal,
    const QString& working_directory, QObject* parent);

  QString Id() const { return action_.name(); }
  QString Name() const { return action_.text(); }
  QString Icon() const { return action_.icon(); }
  QString ExecString() const { return action_.exec(); }
  QStringList Command() const;
  bool RunInTerminal() const { return terminal_; }

  Q_INVOKABLE void execute();

 private:
  KServiceAction action_;
  bool terminal_;
  QString working_directory_;
};


/**
 * @brief One application desktop entry.
 */
class DesktopEntry : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString id READ Id CONSTANT)
  Q_PROPERTY(QString name READ Name CONSTANT)
  Q_PROPERTY(QString genericName READ GenericName CONSTANT)
  Q_PROPERTY(QString comment READ Comment CONSTANT)
  Q_PROPERTY(QString icon READ Icon CONSTANT)
  Q_PROPERTY(QString execString READ ExecString CONSTANT)
  Q_PROPERTY(QString startupClass READ StartupClass CONSTANT)
  Q_PROPERTY(bool noDisplay READ NoDisplay CONSTANT)
  Q_PROPERTY(bool runInTerminal READ RunInTerminal CONSTANT)
  Q_PROPERTY(QStringList keywords READ Keywords CONSTANT)
  Q_PROPERTY(QStringList categories READ Categories CONSTANT)
  /** The Exec line split into arguments, field codes removed. */
  Q_PROPERTY(QStringList command READ Command CONSTANT)
  /** The entry's actions (DesktopAction), hidden ones left out. */
  Q_PROPERTY(QList<QObject*> actions READ Actions CONSTANT)

 public:
  /** @p id is the desktop file ID; empty takes the service's own. */
  DesktopEntry(const KService::Ptr& service, QObject* parent,
    const QString& id = QString());

  QString Id() const { return id_; }
  QString Name() const { return service_->name(); }
  QString GenericName() const { return service_->genericName(); }
  QString Comment() const { return service_->comment(); }
  QString Icon() const { return service_->icon(); }
  QString ExecString() const { return service_->exec(); }
  QString StartupClass() const {
    return service_->property<QString>(QStringLiteral("StartupWMClass"));
  }
  bool NoDisplay() const { return service_->noDisplay(); }
  bool RunInTerminal() const { return service_->terminal(); }
  QStringList Keywords() const { return service_->keywords(); }
  QStringList Categories() const { return service_->categories(); }
  QStringList Command() const;
  QList<QObject*> Actions() const { return actions_; }

  Q_INVOKABLE void execute();

 private:
  KService::Ptr service_;
  QString id_;
  QList<QObject*> actions_;
};


/**
 * @brief All installed applications.
 */
class DesktopEntries : public QObject {
  Q_OBJECT
  Q_PROPERTY(panel::runtime::ObjectListModel* applications
    READ Applications CONSTANT)

 public:
  explicit DesktopEntries(QObject* parent = nullptr);

  ObjectListModel* Applications() const { return applications_; }

  Q_INVOKABLE panel::runtime::DesktopEntry* byId(const QString& id) const;
  Q_INVOKABLE panel::runtime::DesktopEntry* heuristicLookup(
    const QString& name) const;

 private:
  void Rebuild();

  ObjectListModel* applications_;
  QList<DesktopEntry*> entries_;
};

}  // namespace runtime
}  // namespace panel

#endif  // SRC_RUNTIME_DESKTOP_ENTRIES_H_
