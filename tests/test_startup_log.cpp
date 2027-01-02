// SPDX-License-Identifier: MIT
#include "app/Diagnostics.hpp"
#include "app/Settings.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <cstdio>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() == 2) {
        if (!st::Settings::useIsolatedDirectory(args.at(1)))
            return 2;
        st::diagnostics::install();
        st::diagnostics::milestone(QStringLiteral("startup probe"));
        qWarning("synthetic-CANARY-message");
        qInfo("synthetic-CANARY-profile");
        return st::diagnostics::logFilePath().isEmpty() ? 3 : 0;
    }

    // The child holds the crash log open until exit. Only inspect our own
    // file after the handle has closed, so the profile can be removed.
    QTemporaryDir profile(QDir::tempPath() + QStringLiteral("/synthetic-CANARY-ñ-XXXXXX"));
    if (!profile.isValid())
        return 4;
    QProcess child;
    child.start(app.applicationFilePath(), {profile.path()});
    if (!child.waitForFinished(10000) || child.exitStatus() != QProcess::NormalExit || child.exitCode())
        return 5;
    QFile file(profile.filePath(QStringLiteral("schnellerTyp-e.log")));
    if (!file.open(QIODevice::ReadOnly))
        return 6;
    const auto log = file.readAll();
    if (log.contains("CANARY") || child.readAllStandardError().contains("CANARY")) {
        std::fputs("Private path or Qt message reached startup diagnostics.\n", stderr);
        return 7;
    }
    return log.contains("startup probe") && log.contains("warn") && log.contains("exiting cleanly") ? 0 : 8;
}
