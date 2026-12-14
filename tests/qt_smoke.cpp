// SPDX-License-Identifier: MIT
// Tests the real executable and QML without OS input, clipboard reads or a tray.
#include "qt_smoke.hpp"
#include "app/AppController.hpp"
#include "app/TrayController.hpp"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontMetrics>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QPainter>
#include <QPalette>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <memory>

namespace st::smoke {
namespace {
double luminance(const QColor& color)
{
    const auto linear = [](double value) {
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF())
        + 0.0722 * linear(color.blueF());
}

double contrast(const QVariantMap& palette, const char* foreground, const char* background)
{
    const double a = luminance(QColor(palette.value(QString::fromLatin1(foreground)).toString()));
    const double b = luminance(QColor(palette.value(QString::fromLatin1(background)).toString()));
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

void press(QQuickWindow& window, Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    QKeyEvent down(QEvent::KeyPress, key, modifiers);
    QKeyEvent up(QEvent::KeyRelease, key, modifiers);
    QCoreApplication::sendEvent(&window, &down);
    QCoreApplication::sendEvent(&window, &up);
}
} // namespace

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
        QJsonArray failedChecks;
        int frame = 0;
        int revealRequests = 0;
        int revealsBeforeSecondLaunch = 0;
        bool ready = false;
    };
    const auto run = std::make_shared<Run>();
    auto* timer = new QTimer(&controller);
    timer->setInterval(150);
    QObject::connect(&controller, &AppController::settingsWindowRequested, timer,
                     [run] { ++run->revealRequests; });
    QObject::connect(timer, &QTimer::timeout, &controller, [&, run, timer, output] {
        const auto check = [&](const char* name, bool ok) {
            ++run->checks;
            if (!ok) {
                ++run->failures;
                run->failedChecks.append(QString::fromLatin1(name));
                qCritical("UI smoke FAIL: %s", name);
            }
        };
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0));
        if (!run->ready) {
            run->ready = true;
            check("window loaded", window != nullptr);
            const Settings startupSettings;
            check("invalid saved profile recovers to the stable default",
                  controller.languageId() == QStringLiteral("auto")
                  && startupSettings.languageId() == controller.languageId());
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
            for (const auto& theme : {QStringLiteral("retro-light"), QStringLiteral("retro-dark")}) {
                controller.setAppearance(theme);
                const auto palette = controller.presentationPalette();
                for (const auto surface : {"canvas", "panel", "field", "output", "raised"}) {
                    check("palette primary and metadata contrast",
                          contrast(palette, "ink", surface) >= 4.5 && contrast(palette, "muted", surface) >= 4.5);
                    check("palette control and focus contrast",
                          contrast(palette, "border", surface) >= 3 && contrast(palette, "focus", surface) >= 3);
                }
                check("palette selected text contrast", contrast(palette, "onSelect", "select") >= 4.5);
            }
            controller.setAppearance(QStringLiteral("system-colors"));
            check("system colors use the actual application palette",
                  window && window->color() == QApplication::palette().color(QPalette::Window));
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
            controller.setEnabled(false);
            check("paused footer follows assistance state", footer && footer->property("text").toString().contains(
                QStringLiteral("Close quits · Paused")));
            controller.setEnabled(true);
            check("resuming assistance preserves the no-hook state", !controller.hookRunning()
                  && controller.captureStatus() == QStringLiteral("Capture stopped"));
            if (window) {
                auto* nav = window->findChild<QQuickItem*>(QStringLiteral("preferencesNavigation"));
                check("preferences navigation is focusable", nav && nav->property("activeFocusOnTab").toBool());
                if (nav) {
                    nav->forceActiveFocus(Qt::TabFocusReason);
                    check("keyboard focus reaches navigation", nav->hasActiveFocus());
                    press(*window, Qt::Key_Space);
                    check("Space opens Preferences", window->property("page") == QStringLiteral("preferences"));
                    press(*window, Qt::Key_Space);
                    check("selected page stays checked when activated again", nav->property("checked").toBool());
                }
                window->setProperty("page", QStringLiteral("typing"));
                auto* input = window->findChild<QQuickItem*>(QStringLiteral("practiceInput"));
                auto* result = window->findChild<QQuickItem*>(QStringLiteral("practiceResult"));
                check("practice input exists", input != nullptr);
                check("practice result is read-only", result && result->property("readOnly").toBool());
                if (input) {
                    input->forceActiveFocus(Qt::TabFocusReason);
                    check("practice input receives keyboard focus", input->hasActiveFocus());
                    press(*window, Qt::Key_Tab);
                    check("Tab leaves the editor without entering text", !input->hasActiveFocus()
                          && input->property("text") == window->property("defaultPracticeExample"));
                }
            }
            check("screenshot directory", QDir().mkpath(output));
            QImage badges(112, 80, QImage::Format_ARGB32_Premultiplied);
            badges.fill(Qt::transparent);
            {
                QPainter painter(&badges);
                int x = 0;
                for (const int size : {16, 20, 24, 32}) {
                    for (int row = 0; row < 2; ++row) {
                        const auto badge = TrayController::renderBadge(
                            row == 0 ? QStringLiteral("VI+EN") : QStringLiteral("OFF"), row == 0, size).pixmap(size);
                        check("tray badge rendered at requested size", badge.size() == QSize(size, size));
                        painter.drawPixmap(x, row * 40, badge);
                    }
                    x += size + 5;
                }
            }
            check("tray badge preview sheet", badges.save(QDir(output).filePath(QStringLiteral("tray-badges.png"))));
            run->revealsBeforeSecondLaunch = run->revealRequests;
            QProcess duplicate;
            duplicate.start(QCoreApplication::applicationFilePath(),
                            {QStringLiteral("--no-hook"), QStringLiteral("--no-tray"),
                             QStringLiteral("--smoke-test"), output});
            check("second isolated launch hands off and exits",
                  duplicate.waitForFinished(2500) && duplicate.exitStatus() == QProcess::NormalExit
                  && duplicate.exitCode() == 0);
            if (duplicate.state() != QProcess::NotRunning) {
                duplicate.kill();
                duplicate.waitForFinished(1000);
            }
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
            check("navigation adapts to window width", window->property("wideNavigation").toBool() == (shot < 3));
            const auto image = window->grabWindow();
            const auto scale = window->devicePixelRatio();
            check("window snapshot follows effective display scaling",
                  std::abs(image.width() - qRound(window->width() * scale)) <= 1
                  && std::abs(image.height() - qRound(window->height() * scale)) <= 1);
            check("window-only runtime screenshot", !image.isNull() && image.save(
                QDir(output).filePath(QStringLiteral("%1-%2.png").arg(pages[shot % 3]).arg(shot < 3 ? "normal" : "minimum"))));
        } else {
            check("second isolated launch revealed the primary window",
                  run->revealRequests == run->revealsBeforeSecondLaunch + 1);
            check("capture remains stopped", !controller.hookRunning());
            const QJsonObject report{{QStringLiteral("checks"), run->checks},
                                     {QStringLiteral("failures"), run->failures},
                                     {QStringLiteral("failedChecks"), run->failedChecks},
                                     {QStringLiteral("version"), QCoreApplication::applicationVersion()},
                                     {QStringLiteral("capture"), controller.hookState()}};
            QFile file(QDir(output).filePath(QStringLiteral("result.json")));
            if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(report).toJson()) < 0)
                ++run->failures;
            qInfo("UI smoke: %d checks, %d failures", run->checks, run->failures);
            timer->stop();
            if (run->failures)
                QCoreApplication::exit(1);
            else
                window->close();  // A no-tray close must exit before the watchdog.
        }
        ++run->frame;
    });
    timer->start();
    QTimer::singleShot(15000, &controller, [] { QCoreApplication::exit(3); });
}
} // namespace st::smoke
