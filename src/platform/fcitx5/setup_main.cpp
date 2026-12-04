// SPDX-License-Identifier: MIT
#include "SetupChecks.hpp"
#include "SetupWindow.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QJsonDocument>
#include <QSaveFile>
#include <QTabWidget>
#include <QTimer>
#include <cstdio>
#include <memory>

namespace {
bool saveReport(const QString& path, const st::fcitx5::SetupReport& report)
{
    QSaveFile file(path);
    const auto bytes = QJsonDocument(report.toJson()).toJson(QJsonDocument::Indented);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}
}

int main(int argc, char** argv)
{
    bool console = false;
    for (int i = 1; i < argc; ++i)
        console |= QString::fromLocal8Bit(argv[i]) == QStringLiteral("--json")
                || QString::fromLocal8Bit(argv[i]) == QStringLiteral("--export");
    std::unique_ptr<QCoreApplication> app;
    if (console) {
        app = std::make_unique<QCoreApplication>(argc, argv);
    } else {
        app = std::make_unique<QApplication>(argc, argv);
        QApplication::setDesktopFileName(QStringLiteral("schnellertype-setup"));
    }
    app->setApplicationName(QStringLiteral("schnellertype-setup"));
    app->setApplicationVersion(QStringLiteral(SCHNELLERTYPE_VERSION));
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("schnellerTyp-e settings and privacy-preserving diagnostics"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({QStringLiteral("json"), QStringLiteral("Print a diagnostic report; includes no typing or personal words.")});
    parser.addOption({QStringLiteral("export"), QStringLiteral("Save a diagnostic report."), QStringLiteral("file")});
    parser.addOption({QStringLiteral("snapshot"), QStringLiteral("Save a settings window preview and exit."), QStringLiteral("file")});
    parser.addOption({QStringLiteral("compact"), QStringLiteral("Use the minimum window size for preview.")});
    parser.addOption({QStringLiteral("page"), QStringLiteral("Open Typing, Preferences, Applications or Setup (1–4)."), QStringLiteral("number")});
    parser.process(*app);
    if (console) {
        const auto report = st::fcitx5::collectSetupReport();
        if (parser.isSet(QStringLiteral("export")) && !saveReport(parser.value(QStringLiteral("export")), report)) {
            std::fputs("Could not save diagnostic report.\n", stderr);
            return 1;
        }
        if (parser.isSet(QStringLiteral("json")))
            std::fputs(QJsonDocument(report.toJson()).toJson(QJsonDocument::Indented).constData(), stdout);
        return 0;
    }

    auto window = st::fcitx5::makeSettingsWindow();
    if (parser.isSet(QStringLiteral("compact")))
        window->resize(window->minimumSize());
    if (parser.isSet(QStringLiteral("page"))) {
        auto* tabs = window->findChild<QTabWidget*>(QStringLiteral("settingsTabs"));
        const int index = parser.value(QStringLiteral("page")).toInt() - 1;
        if (!tabs || index < 0 || index >= tabs->count()) {
            std::fputs("Choose a settings page from 1 to 4.\n", stderr);
            return 2;
        }
        tabs->setCurrentIndex(index);
    }
    window->show();
    if (parser.isSet(QStringLiteral("snapshot"))) {
        QTimer::singleShot(100, [&] {
            app->exit(window->grab().save(parser.value(QStringLiteral("snapshot"))) ? 0 : 1);
        });
    }
    return app->exec();
}
