// SPDX-License-Identifier: MIT
#include "SetupRepair.hpp"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QUuid>
#include <utility>

namespace st::fcitx5 {
namespace {
constexpr int limit = 1024 * 1024;

QByteArray digest(const QByteArray& data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256);
}

bool readFile(const QString& path, QByteArray& data)
{
    const QFileInfo info(path);
    if (info.isSymLink() || QFileInfo(info.absolutePath()).isSymLink() || !info.isFile() || info.size() > limit)
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    data = file.read(limit + 1);
    return file.error() == QFileDevice::NoError && data.size() == info.size() && file.atEnd();
}

bool writeFile(const QString& path, const QByteArray& data)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

QByteArray updated(const QByteArray& original, bool environment)
{
    // Preserve comments, blank lines and unrelated bytes without decoding.
    auto lines = original.split('\n');
    if (lines.last().isEmpty())
        lines.removeLast();
    lines.removeIf([environment](const QByteArray& line) {
        const auto flag = line.trimmed();
        if (environment)
            return flag.startsWith("GTK_IM_MODULE=") || flag.startsWith("QT_IM_MODULE=");
        return flag.startsWith("--ozone-platform=") || flag.startsWith("--ozone-platform-hint=")
            || flag.startsWith("--gtk-version=") || flag.startsWith("--wayland-text-input-version=")
            || flag == "--enable-wayland-ime";
    });
    lines.append(environment ? "GTK_IM_MODULE=fcitx" : "--ozone-platform=x11");
    lines.append(environment ? "QT_IM_MODULE=fcitx" : "--gtk-version=4");
    return lines.join('\n') + '\n';
}
} // namespace

bool SetupRepair::apply(const QString& configDirectory, QString& message)
{
    const QDir root(configDirectory);
    const auto directory = root.filePath(QStringLiteral("environment.d"));
    if (!QDir::isAbsolutePath(configDirectory) || QFileInfo(configDirectory).isSymLink()
        || QFileInfo(directory).isSymLink()) {
        message = QStringLiteral("Check the configuration directory and managed links. No files were changed.");
        return false;
    }
    const auto environment = root.filePath(QStringLiteral("environment.d/20-schnellertype.conf"));
    const auto chromium = root.filePath(QStringLiteral("chromium-flags.conf"));
    const auto suffix = QStringLiteral(".bak.") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    struct Edit { Change change; QByteArray data; };
    QList<Edit> edits;
    for (const auto& path : {environment, chromium}) {
        const QFileInfo info(path);
        QByteArray original;
        if (info.isSymLink() || (info.exists() && !readFile(path, original))) {
            message = QStringLiteral("Check for managed links, unreadable files or files over 1 MiB. No files were changed.");
            return false;
        }
        const auto data = updated(original, path == environment);
        if (data == original)
            continue;
        if (data.size() > limit) {
            message = QStringLiteral("Repair would exceed the 1 MiB size limit. No files were changed.");
            return false;
        }
        const auto backup = info.exists() ? path + suffix : QString();
        edits.append(Edit{{path, backup, digest(original), digest(data)}, data});
    }
    if (edits.empty()) {
        message = QStringLiteral("Both setup files already have the requested settings.");
        return true;
    }
    if (!root.mkpath(QStringLiteral("environment.d"))) {
        message = QStringLiteral("Could not create the user environment directory.");
        return false;
    }
    QByteArray bytes;
    for (const auto& edit : std::as_const(edits)) {
        const auto& change = edit.change;
        if (!change.backup.isEmpty() && (!QFile::copy(change.path, change.backup)
            || !readFile(change.backup, bytes) || digest(bytes) != change.originalHash)) {
            message = QStringLiteral("Could not verify a backup. No setup files were changed.");
            return false;
        }
    }
    SetupRepair pending;
    for (const auto& edit : std::as_const(edits)) {
        const auto& change = edit.change;
        const QFileInfo target(change.path);
        const bool unchanged = change.backup.isEmpty()
            ? !target.exists() && !target.isSymLink() && !QFileInfo(target.absolutePath()).isSymLink()
            : readFile(change.path, bytes) && digest(bytes) == change.originalHash;
        if (unchanged && writeFile(change.path, edit.data)) {
            pending.changes_.append(change);
            if (readFile(change.path, bytes) && bytes == edit.data)
                continue;
        }
        if (!pending.canUndo())
            message = QStringLiteral("A setup file changed or could not be saved. No repair was applied.");
        else if (pending.undo(message))
            message = QStringLiteral("Could not finish the repair. The first change was rolled back and verified.");
        else
            message = QStringLiteral("Repair failed and rollback was incomplete. Inspect the files and their .bak copies.");
        return false;
    }
    changes_.swap(pending.changes_);
    message = QStringLiteral("Setup files saved and verified. Log in again and reopen applications to use the changes.");
    return true;
}

bool SetupRepair::undo(QString& message)
{
    if (!canUndo()) {
        message = QStringLiteral("There is no repair to undo.");
        return false;
    }
    QList<QByteArray> originals;
    for (const auto& change : std::as_const(changes_)) {
        QByteArray current, backup;
        if (!readFile(change.path, current) || digest(current) != change.repairedHash
            || (!change.backup.isEmpty() && (!readFile(change.backup, backup) || digest(backup) != change.originalHash))) {
            message = QStringLiteral("A setup file or backup changed. Undo stopped without overwriting it.");
            return false;
        }
        originals.append(backup);
    }
    while (canUndo()) {
        const auto& change = changes_.last();
        QByteArray current;
        const auto original = originals.takeLast();
        if (!readFile(change.path, current) || digest(current) != change.repairedHash
            || (change.backup.isEmpty()
                ? !QFile::remove(change.path) || QFileInfo::exists(change.path)
                : !writeFile(change.path, original) || !readFile(change.path, current) || current != original)) {
            message = QStringLiteral("Undo is incomplete. Check permissions and the .bak copies before retrying.");
            return false;
        }
        changes_.removeLast();
    }
    message = QStringLiteral("Previous setup files restored and verified. Reopen affected applications after signing in again.");
    return true;
}

} // namespace st::fcitx5
