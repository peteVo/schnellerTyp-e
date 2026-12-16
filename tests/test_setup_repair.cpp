// SPDX-License-Identifier: MIT
// Exercise the file transaction on any Qt build without a service or user profile.
#include "platform/fcitx5/SetupRepair.hpp"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <cstdio>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {
bool write(const QString& path, const QByteArray& data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

QByteArray read(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
}

int main()
{
    QTemporaryDir sandbox;
    if (!sandbox.isValid())
        return 2;
    int checks = 0, failures = 0;
    const auto check = [&](const char* name, bool pass) {
        ++checks;
        if (!pass) {
            ++failures;
            std::printf("FAIL %s\n", name);
        }
    };
    QString message;
    st::fcitx5::SetupRepair repair;
    const auto root = sandbox.filePath(QStringLiteral("test config ü"));
    const auto env = QDir(root).filePath(QStringLiteral("environment.d/20-schnellertype.conf"));
    const auto flags = QDir(root).filePath(QStringLiteral("chromium-flags.conf"));
    check("no implicit config root", !repair.apply({}, message) && !repair.canUndo());
    check("create and read back both files", repair.apply(root, message) && repair.canUndo()
          && read(env) == "GTK_IM_MODULE=fcitx\nQT_IM_MODULE=fcitx\n"
          && read(flags) == "--ozone-platform=x11\n--gtk-version=4\n");
    check("undo removes only the newly created files", repair.undo(message) && !QFile::exists(env)
          && !QFile::exists(flags) && !repair.canUndo() && !repair.undo(message));
    const QByteArray userLines = "# user comment\r\n\r\nOTHER=\xff\n";
    const QByteArray oldEnv = userLines + "QT_IM_MODULE=other\n";
    const QByteArray oldFlags = "--ozone-platform-hint=auto\n--keep\n";
    check("seed existing files", write(env, oldEnv) && write(flags, oldFlags));
    check("unrelated bytes and blank lines survive", repair.apply(root, message)
          && read(env) == userLines + "GTK_IM_MODULE=fcitx\nQT_IM_MODULE=fcitx\n"
          && read(flags) == "--keep\n--ozone-platform=x11\n--gtk-version=4\n");
    const auto repairedEnv = read(env);
    const auto repairedFlags = read(flags);
    const auto backups = [&] { return QDir(root).entryList({QStringLiteral("*.bak.*")}, QDir::Files); };
    check("repeat preserves one backup and Undo", repair.apply(root, message) && backups().size() == 1
          && repair.canUndo());
    check("newer edits block undo before either write", write(env, "OTHER=newer\n") && !repair.undo(message)
          && read(env) == "OTHER=newer\n" && read(flags) == repairedFlags && repair.canUndo());
    if (backups().size() != 1)
        return 1;
    const auto backup = QDir(root).filePath(backups().first());
    check("changed backup blocks undo", write(env, repairedEnv) && write(backup, "changed")
          && !repair.undo(message) && read(env) == repairedEnv && read(flags) == repairedFlags);
    check("verified backups restore original bytes", write(backup, oldFlags) && repair.undo(message)
          && read(env) == oldEnv && read(flags) == oldFlags && !repair.canUndo());
#ifdef Q_OS_WIN
    // Allow backup reads but deny replacement of the second scratch file.
    const auto lock = CreateFileW(reinterpret_cast<LPCWSTR>(flags.utf16()), GENERIC_READ, FILE_SHARE_READ,
                                  nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    check("scratch file locked", lock != INVALID_HANDLE_VALUE);
    if (lock != INVALID_HANDLE_VALUE) {
        const bool saved = repair.apply(root, message);
        CloseHandle(lock);
        check("second write failure rolls back the first", !saved && message.contains("rolled back and verified")
              && read(env) == oldEnv && read(flags) == oldFlags && !repair.canUndo());
    }
#endif
    const auto backupCount = backups().size();
    check("reject oversize output before writing", write(flags, QByteArray(1024 * 1024, 'x'))
          && !repair.apply(root, message) && read(env) == oldEnv && backups().size() == backupCount);
    std::printf("%d setup repair checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
