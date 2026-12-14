// SPDX-License-Identifier: MIT
// Tests the real executable and QML without OS input, clipboard reads or a tray.
#include "qt_smoke.hpp"
#include "app/AppController.hpp"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontMetrics>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <memory>

namespace st::smoke {
void setPalette(bool dark)
{
    QPalette palette;
    palette.setColor(QPalette::Window, dark ? QColor("#202020") : QColor("#eeeeee"));
    QApplication::setPalette(palette);
}

void schedule(AppController& controller, QQmlApplicationEngine& engine, const QString& output)
{
    struct Run {
        int checks = 0;
        int failures = 0;
        int frame = 0;
        bool ready = false;
    };
    const auto run = std::make_shared<Run>();
    auto* timer = new QTimer(&controller);
    timer->setInterval(150);
    QObject::connect(timer, &QTimer::timeout, &controller, [&, run, timer, output] {
        const auto check = [&](const char* name, bool ok) {
            ++run->checks;
            if (!ok) {
                ++run->failures;
                qCritical("UI smoke FAIL: %s", name);
            }
        };
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0));
        if (!run->ready) {
            run->ready = true;
            check("window loaded", window != nullptr);
            check("capture stopped", controller.hookState() == QStringLiteral("stopped"));
            controller.requestPermissions();
            check("retry cannot start capture in no-hook run", controller.hookState() == QStringLiteral("stopped"));
            check("default appearance is system", controller.appearance() == QStringLiteral("system"));
            const bool dark = QApplication::palette().color(QPalette::Window).lightnessF() < 0.48;
            const QColor lightCanvas(QStringLiteral("#E5DECA"));
            const QColor darkCanvas(QStringLiteral("#242923"));
            check("system starts with the application palette", window && window->color() == (dark ? darkCanvas : lightCanvas));
            setPalette(!dark);
            check("system follows live application palette change", window && window->color() == (dark ? lightCanvas : darkCanvas));
            controller.setAppearance(QStringLiteral("retro-dark"));
            check("dark palette is selected", controller.presentationPalette().value(QStringLiteral("canvas")).toString() == QStringLiteral("#242923"));
            check("QML palette follows a live preference change", window && window->color() == darkCanvas);
            setPalette(dark);
            check("explicit theme keeps its palette", window && window->color() == darkCanvas);
            Settings appearanceSaved;
            check("appearance persisted independently", appearanceSaved.appearance() == QStringLiteral("retro-dark"));
            controller.setAppearance(QStringLiteral("not-a-theme"));
            check("invalid appearance ignored", controller.appearance() == QStringLiteral("retro-dark"));
            controller.setAppearance(QStringLiteral("retro-light"));
            check("explicit light palette", window && window->color() == lightCanvas);
            check("private appearance profile roundtrip", appearanceSaved.appearance() == controller.appearance());
            controller.setAppearance(QStringLiteral("system"));
            QStringList stableIds;
            for (const auto& row : controller.languages()) {
                const auto id = row.toMap().value(QStringLiteral("id")).toString();
                if (!id.startsWith(QStringLiteral("custom:")))
                    stableIds.append(id);
            }
            stableIds.sort();
            check("exact stable IDs; experiment stays hidden", stableIds == QStringList({
                QStringLiteral("auto"), QStringLiteral("auto-de-en"), QStringLiteral("auto-es-en"),
                QStringLiteral("auto-european"), QStringLiteral("auto-fr-en"), QStringLiteral("auto-vi-en"),
                QStringLiteral("de"), QStringLiteral("es"), QStringLiteral("fr"), QStringLiteral("vi")}));
            const QFontMetrics glyphs(QApplication::font());
            for (const QChar c : QStringLiteral("Tiếng Việt œ ñ ¿ ¡ ä ß"))
                check("installed font covers preview glyph", glyphs.inFont(c));
            Settings saved;
            for (const auto& row : controller.languages()) {
                const auto id = row.toMap().value(QStringLiteral("id")).toString();
                controller.setLanguageId(id);
                check("mode persistence", saved.languageId() == id);
            }
            const struct { const char* mode; const char* raw; const char* expected; } fixtures[] = {
                {"auto", "heens Strasse ", "hến Straße "},
                {"auto-vi-en", "heens Strasse ", "hến Strasse "},
                {"vi", "tooi ", "tôi "}, {"de", "fuer ", "für "},
                {"fr", "Je suis etudiant ", "Je suis étudiant "},
                {"es", "Buenos dias ", "Buenos días "},
                {"auto-de-en", "Ich moechte coffee ", "Ich möchte coffee "},
                {"auto-fr-en", "Bonjour, comment ca va? ", "Bonjour, comment ça va? "},
                {"auto-es-en", "manana coffee ", "mañana coffee "},
                {"auto-european", "Ich moechte coffee ", "Ich möchte coffee "}
            };
            for (const auto& f : fixtures) {
                controller.setLanguageId(QString::fromUtf8(f.mode));
                check(f.mode, controller.previewTyping(QString::fromUtf8(f.raw)) == QString::fromUtf8(f.expected));
            }
            controller.setLanguageId(QStringLiteral("fr"));
            controller.setRestoreAccents(false);
            check("restore option affects real preview", controller.previewTyping(QStringLiteral("etudiant ")) == QStringLiteral("etudiant "));
            controller.setRestoreAccents(true);
            controller.setAccentComposePrefix(QStringLiteral("~"));
            check("compose option affects real preview", controller.previewTyping(QStringLiteral("~'e ")) == QStringLiteral("é "));
            controller.setLanguageId(QStringLiteral("auto"));
            check("QML preview binding", window && window->property("previewOutput").toString() == QStringLiteral("hôm nay tôi đến New York"));
            const auto* footer = window ? window->findChild<QObject*>(QStringLiteral("statusFooter")) : nullptr;
            check("no-tray footer reports stopped capture", footer && footer->property("text").toString().contains(
                QStringLiteral("Close quits · Capture stopped")));
            check("screenshot directory", QDir().mkpath(output));
        }
        if (!window) {
            QCoreApplication::exit(1);
            return;
        }
        const QStringList pages = {QStringLiteral("typing"), QStringLiteral("preferences"), QStringLiteral("setup")};
        // Let actual bindings/layout/render settle between changing and grabbing.
        if (run->frame % 2 == 0 && run->frame < 12) {
            const int shot = run->frame / 2;
            window->resize(shot < 3 ? QSize(820, 740) : QSize(640, 560));
            window->setProperty("page", pages[shot % 3]);
            window->show();
        } else if (run->frame < 12) {
            const int shot = run->frame / 2;
            const auto image = window->grabWindow();
            check("window-only runtime screenshot", !image.isNull() && image.save(
                QDir(output).filePath(QStringLiteral("%1-%2.png").arg(pages[shot % 3]).arg(shot < 3 ? "normal" : "minimum"))));
        } else {
            check("capture remains stopped", !controller.hookRunning());
            const QJsonObject report{{QStringLiteral("checks"), run->checks},
                                     {QStringLiteral("failures"), run->failures},
                                     {QStringLiteral("version"), QCoreApplication::applicationVersion()},
                                     {QStringLiteral("capture"), controller.hookState()}};
            QFile file(QDir(output).filePath(QStringLiteral("result.json")));
            if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(report).toJson()) < 0)
                ++run->failures;
            qInfo("UI smoke: %d checks, %d failures", run->checks, run->failures);
            timer->stop();
            QCoreApplication::exit(run->failures ? 1 : 0);
        }
        ++run->frame;
    });
    timer->start();
    QTimer::singleShot(15000, &controller, [] { QCoreApplication::exit(3); });
}
} // namespace st::smoke
