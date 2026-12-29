// SPDX-License-Identifier: MIT
// Tests the real executable and QML without OS input, system clipboard or a tray.
#include "qt_smoke.hpp"
#include "app/AppController.hpp"
#include "app/RuleSetLoader.hpp"
#include "app/TrayController.hpp"
#include "app/WorkbenchIcon.hpp"

#include <QAccessible>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFontMetrics>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScopedValueRollback>
#include <QTemporaryDir>
#include <QTemporaryFile>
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

double contrast(const QColor& foreground, const QColor& background)
{
    const double a = luminance(foreground);
    const double b = luminance(background);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

double contrast(const QVariantMap& palette, const char* foreground, const char* background)
{
    return contrast(QColor(palette.value(QString::fromLatin1(foreground)).toString()),
                    QColor(palette.value(QString::fromLatin1(background)).toString()));
}

bool readableDisabledLabel(QQuickItem* control, const QColor& canvas)
{
    if (!control || control->isEnabled() || control->opacity() != 1)
        return false;
    const auto* label = control->property("contentItem").value<QQuickItem*>();
    const auto* frame = control->property("background").value<QQuickItem*>();
    if (!label || label->opacity() != 1)
        return false;
    const QColor text = label->property("color").value<QColor>();
    const QColor surface = frame ? frame->property("color").value<QColor>() : canvas;
    return text.isValid() && text.alpha() == 255 && surface.isValid() && surface.alpha() == 255
        && contrast(text, surface) >= 4.5;
}

void press(QQuickWindow& window, Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    QKeyEvent down(QEvent::KeyPress, key, modifiers);
    QKeyEvent up(QEvent::KeyRelease, key, modifiers);
    QCoreApplication::sendEvent(&window, &down);
    QCoreApplication::sendEvent(&window, &up);
}

// Route pointer events through this window's real hit testing, never the OS.
bool clickButton(QQuickWindow& window, QQuickItem* button)
{
    if (!button || !button->isVisible() || !button->isEnabled() || button->window() != &window)
        return false;
    const auto point = button->mapToScene(button->boundingRect().center());
    if (!window.contentItem()->contains(point))
        return false;
    const auto global = window.mapToGlobal(point.toPoint());
    QMouseEvent down(QEvent::MouseButtonPress, point, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &down);
    const bool pressed = button->property("down").toBool();
    // Qt 6.8 updates the device's shared point before detaching it. Constructing
    // the release any earlier changes the press to a released point.
    QMouseEvent up(QEvent::MouseButtonRelease, point, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &up);
    return pressed && !button->property("down").toBool();
}

QQuickItem* visualChild(QQuickItem& item, QStringView name)
{
    for (auto* child : item.childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto* match = visualChild(*child, name))
            return match;
    }
    return nullptr;
}

bool accessibleControl(QQuickItem* item, QAccessible::Role role, QStringView name)
{
    const auto* control = item ? QAccessible::queryAccessibleInterface(item) : nullptr;
    return control && control->isValid() && control->role() == role
        && control->text(QAccessible::Name) == name && control->state().focusable;
}

void checkTrayMenu(AppController& controller, QQuickWindow& window, const QObject* footer, const auto& check)
{
    // Build the production menu without calling show() or registering
    // a system tray icon. Exercise its actions against this profile.
    const auto shortcut = controller.cycleChord();
    TrayController tray(controller);
    auto& menu = tray.menu();
    const auto* status = menu.findChild<QAction*>(QStringLiteral("trayStatus"));
    auto* assistance = menu.findChild<QAction*>(QStringLiteral("trayAssistance"));
    auto* settings = menu.findChild<QAction*>(QStringLiteral("traySettings"));
    const auto* languages = menu.findChild<QMenu*>(QStringLiteral("trayLanguages"));
    const auto* group = tray.findChild<QActionGroup*>();
    check("detached tray menu is complete without registering an icon",
          status && assistance && settings && languages && group
          && !tray.findChild<QSystemTrayIcon*>() && menu.findChild<QAction*>(QStringLiteral("trayQuit")));
    if (status && assistance && settings && languages && group) {
        QStringList listed;
        const auto* automaticAction = languages->actions().value(1);
        const auto* automatic = automaticAction ? automaticAction->menu() : nullptr;
        bool grouped = automatic != nullptr;
        for (auto* action : group->actions()) {
            if (!action->isVisible())
                continue;
            const auto id = action->data().toString();
            listed.append(id);
            grouped = grouped && (automatic->actions().contains(action) == id.startsWith(QStringLiteral("auto")));
            action->trigger();
            check("tray selection sets the default without starting capture",
                  controller.languageId() == id && group->checkedAction() == action
                  && action->isChecked() && !controller.hookRunning());
        }
        QStringList expected;
        for (const auto& row : controller.languages())
            expected.append(row.toMap().value(QStringLiteral("id")).toString());
        listed.sort();
        expected.sort();
        check("tray groups listed profiles and custom rules only", grouped && listed == expected);
        controller.setLanguageId(QStringLiteral("auto"));
        const auto actions = group->actions();
        check("settings selection updates the exclusive tray checkmark",
              group->checkedAction() && group->checkedAction()->data() == QStringLiteral("auto")
              && std::count_if(actions.cbegin(), actions.cend(),
                               [](const QAction* action) { return action->isChecked(); }) == 1);
        controller.setCycleChord(QStringLiteral("none"));
        check("tray removes disabled cycle shortcut", languages->title() == QStringLiteral("Language"));
        controller.setCycleChord(shortcut);
        check("tray reflects restored cycle shortcut", languages->title().contains(controller.cycleChordName()));
        assistance->trigger();
        check("tray pause reflects actual assistance state", !controller.enabled()
              && status->text() == QStringLiteral("Paused") && assistance->text() == QStringLiteral("Resume assistance"));
        assistance->trigger();
        check("tray resume enables assistance in the session", controller.enabled());
        check("tray resume keeps no-hook capture stopped", !controller.hookRunning()
              && controller.captureStatus() == QStringLiteral("Capture stopped"));
        check("tray resume save acknowledged", !controller.unsavedPreferences());
        check("tray resume persisted", Settings{}.enabled());
        check("tray resume shows stopped capture without a warning", status->text() == QStringLiteral("Capture stopped"));
        controller.setTrayAvailable(true);
        check("close hides window with tray availability", footer && footer->property("text").toString()
              .contains(QStringLiteral("Close hides this window")) && window.close() && !window.isVisible());
        settings->trigger();
        check("tray settings action restores the window", window.isVisible() && !controller.hookRunning());
        controller.setTrayAvailable(false);
    }
}
} // namespace

// Use the real QML singleton, settings and detached menu. Both native entry
// points must be absent before this isolated scenario supplies its actions.
struct CaptureFixture {
    static void configure(AppController& app)
    {
        if (app.startCapture_ || app.requestAccess_)
            qFatal("Capture simulation requires a no-hook launch");
        app.requestAccess_ = [] { return platform::PermissionInfo{}; };
        app.startCapture_ = [&app] { report(app, HookService::State::Starting, "Synthetic startup"); };
    }

    static void report(AppController& app, HookService::State state, const char* message)
    {
        auto status = app.status_;
        status.state = state;
        status.message = message;
        app.onStatus(std::move(status));
    }

    static void exercise(AppController& app, QQuickWindow& window, const auto& check)
    {
        using State = HookService::State;
        TrayController tray(app);
        const auto* status = tray.menu().findChild<QAction*>(QStringLiteral("trayStatus"));
        auto item = [&](const char* name) { return window.findChild<QQuickItem*>(QString::fromLatin1(name)); };
        auto* review = item("reviewCapture");
        auto* retry = item("startCapture");
        auto* toggle = item("toggleAssistance");
        const auto* header = item("captureHeader");
        const auto* message = item("hookDetail");
        const auto* permission = item("permissionDetail");
        const auto* footer = item("statusFooter");
        const bool loaded = status && review && retry && toggle && header && footer && message && permission;
        check("capture controls loaded", loaded);
        if (!loaded)
            return;
        const auto matches = [&](const QString& text) {
            return status->text() == text && app.captureStatus() == text
                && header->property("text").toString().contains(text)
                && footer->property("text").toString().contains(text);
        };
        const auto activate = [&](QQuickItem* control) {
            control->forceActiveFocus(Qt::TabFocusReason);
            press(window, Qt::Key_Space);
        };
        check("startup awaits confirmation without an active badge",
              matches(QStringLiteral("Starting")) && app.trayBadge() == QStringLiteral("OFF")
              && !toggle->isVisible() && !review->isVisible());
        int requests = 0;
        bool grant = false;
        QScopedValueRollback<decltype(app.requestAccess_)> restore(app.requestAccess_);
        app.requestAccess_ = [&] {
            ++requests;
            if (requests == 1)
                app.requestPermissions(); // simulate reentry from the platform dialog
            platform::PermissionInfo info;
            info.state = grant ? platform::PermissionState::Granted : platform::PermissionState::Denied;
            info.detail = grant ? "Synthetic grant" : "Synthetic denial";
            return info;
        };
        app.requestPermissions();
        check("starting capture cannot issue a concurrent permission request", requests == 0);
        report(app, State::Failed, "Synthetic startup failure");
        check("failure offers diagnostics without a pause action",
              matches(QStringLiteral("Capture failed")) && review->isVisible() && !toggle->isVisible());
        activate(review);
        check("diagnostics offers capture retry", retry->isVisible()
              && message->property("text") == QStringLiteral("Synthetic startup failure")
              && retry->property("text") == QStringLiteral("Retry capture"));
        activate(retry);
        check("denied access does not restart the service",
              requests == 1 && app.permissionState() == QStringLiteral("denied")
              && permission->property("text") == QStringLiteral("Synthetic denial")
              && retry->isVisible() && retry->property("text") == QStringLiteral("Request keyboard access")
              && app.hookState() == QStringLiteral("failed"));
        grant = true;
        activate(retry);
        check("retry waits for the service and hides the request action",
              requests == 2 && matches(QStringLiteral("Starting")) && !retry->isVisible() && !toggle->isVisible());
        report(app, State::Running, "Synthetic running service");
        app.requestPermissions();
        check("running service ignores permission requests", requests == 2);
        check("running service updates the badge and pause action",
              matches(QStringLiteral("Capture active")) && app.trayBadge() != QStringLiteral("OFF")
              && toggle->isVisible());
        activate(toggle);
        check("pausing assistance leaves the service running", matches(QStringLiteral("Paused"))
              && app.hookRunning() && app.trayBadge() == QStringLiteral("OFF") && !Settings{}.enabled());
        report(app, State::Failed, "Synthetic delivery failure");
        check("paused assistance cannot conceal a failed service",
              matches(QStringLiteral("Capture failed")) && !toggle->isVisible() && retry->isVisible()
              && qvariant_cast<QColor>(header->property("color")) ==
                     QColor(app.presentationPalette().value(QStringLiteral("error")).toString()));
        activate(retry);
        check("paused assistance cannot conceal a pending retry",
              matches(QStringLiteral("Starting")) && !app.enabled() && !retry->isVisible());
        report(app, State::Running, "Synthetic restart");
        check("restart preserves the saved pause", matches(QStringLiteral("Paused"))
              && toggle->isVisible() && toggle->property("text") == QStringLiteral("Resume assistance"));
        activate(toggle);
        check("resume affects only assistance", matches(QStringLiteral("Capture active"))
              && Settings{}.enabled() && requests == 3);
        report(app, State::Stopped, "Synthetic stop");
        check("stopped service offers start", matches(QStringLiteral("Capture stopped"))
              && retry->isVisible() && retry->property("text") == QStringLiteral("Start capture"));
        grant = false;
        activate(retry);
        check("denied start remains unavailable", matches(QStringLiteral("Capture unavailable"))
              && requests == 4 && retry->isVisible() && app.trayBadge() == QStringLiteral("OFF"));
        check("native service stayed stopped", !app.hook_->isRunning()
              && app.hook_->status().state == State::Stopped);
    }
};

void configureCapture(AppController& controller)
{
    CaptureFixture::configure(controller);
}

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
        bool rendered = false;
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
        if (qEnvironmentVariableIntValue("SCHNELLERTYPE_SMOKE_CAPTURE") == 1) {
            timer->stop();
            check("capture scenario window loaded", window != nullptr);
            if (window)
                CaptureFixture::exercise(controller, *window, check);
            qInfo("Capture scenario: %d checks, %d failures", run->checks, run->failures);
            QCoreApplication::exit(run->failures ? 1 : 0);
            return;
        }
        if (qEnvironmentVariableIntValue("SCHNELLERTYPE_SMOKE_FIRST_LAUNCH") == 1) {
            timer->stop();
            if (!window || !QDir().mkpath(output)) {
                QCoreApplication::exit(1);
                return;
            }
            auto* guide = window->findChild<QQuickItem*>(QStringLiteral("quickStart"));
            auto* status = window->findChild<QQuickItem*>(QStringLiteral("quickStartCapture"));
            auto* shortcuts = window->findChild<QQuickItem*>(QStringLiteral("guideShortcuts"));
            auto* diagnostics = window->findChild<QQuickItem*>(QStringLiteral("guideDiagnostics"));
            auto* preferences = window->findChild<QQuickItem*>(QStringLiteral("preferencesPage"));
            auto* build = window->findChild<QQuickItem*>(QStringLiteral("diagnosticBuild"));
            auto* mode = window->findChild<QQuickItem*>(QStringLiteral("diagnosticMode"));
            check("new profile opens the workbench with its guide", window->isVisible() && controller.firstLaunch()
                  && guide && guide->property("checked").toBool() && status && status->isVisible());
            check("guide accurately describes disabled capture", status && !controller.captureAllowed()
                  && status->property("text").toString().contains(QStringLiteral("Practice only")));
            const auto* toggle = window->findChild<QQuickItem*>(QStringLiteral("toggleAssistance"));
            const auto* review = window->findChild<QQuickItem*>(QStringLiteral("reviewCapture"));
            check("no-hook launch hides the capture toolbar actions",
                  toggle && review && !toggle->isVisible() && !review->isVisible());
            check("new profile starts in Automatic with a working sample", controller.languageId() == QStringLiteral("auto")
                  && window->property("previewOutput") == QStringLiteral("hôm nay tôi đến New York"));
            check("first launch screenshot", window->grabWindow().save(QDir(output).filePath(QStringLiteral("first-launch.png"))));
            check("guide actions present", guide && status && shortcuts && preferences && diagnostics && build && mode);
            if (guide && status && shortcuts && preferences && diagnostics && build && mode) {
                const auto activate = [window](QQuickItem* button) {
                    button->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Space);
                };
                activate(guide);
                check("guide collapses", !status->isVisible());
                activate(guide);
                check("guide reopens", status->isVisible());
                activate(shortcuts);
                check("guide opens keyboard shortcuts", window->property("page") == QStringLiteral("preferences")
                      && preferences->property("section") == QStringLiteral("shortcuts"));
                window->setProperty("page", QStringLiteral("typing"));
                activate(diagnostics);
                check("guide opens diagnostics with the actual build and mode",
                      window->property("page") == QStringLiteral("setup") && mode->isVisible()
                      && mode->property("text") == controller.languageName()
                      && build->property("text").toString().contains(controller.buildRevision())
                      && build->property("text").toString().contains(QCoreApplication::applicationVersion()));
                check("opening help leaves capture stopped and settings unchanged",
                      !controller.hookRunning() && Settings{}.isNewProfile());
            }
            qInfo("First launch: %d checks, %d failures", run->checks, run->failures);
            QCoreApplication::exit(run->failures ? 1 : 0);
            return;
        }
        if (!run->ready) {
            run->ready = true;
            check("window loaded", window != nullptr);
            auto* guide = window ? window->findChild<QQuickItem*>(QStringLiteral("quickStart")) : nullptr;
            check("existing profiles can reopen the guide", guide && !controller.firstLaunch()
                  && !guide->property("checked").toBool());
            check("out-of-bounds geometry and unavailable page are ignored",
                  window && window->property("page") == QStringLiteral("typing")
                  && !controller.windowLayout().contains(QStringLiteral("width")));
            const Settings startupSettings;
            check("invalid saved profile recovers to the stable default",
                  controller.languageId() == QStringLiteral("auto")
                  && startupSettings.languageId() == controller.languageId());
            check("invalid language options use the established defaults",
                  controller.vnMethod() == QStringLiteral("telex") && controller.vnSpellCheck()
                  && controller.deSharpS());
            QTemporaryDir layoutRoot(Settings::configDirectory() + QStringLiteral("/layout-test-XXXXXX"));
            const bool layoutReady = layoutRoot.isValid() && QDir(layoutRoot.path()).mkdir(QStringLiteral("layouts"));
            check("prepare a private layout directory", layoutReady);
            if (layoutReady) {
                KeyMapper mapper;
                mapper.setCapsLock(true);
                LoadReport report;
                const auto y = KeyMapper::keycodeFromName("VC_Y");
                QFile file(layoutRoot.filePath(QStringLiteral("layouts/test.json")));
                const QByteArray json = R"({"keys":{"VC_Y":{"plain":"z","shift":"Z"}}})";
                check("write a synthetic layout", file.open(QIODevice::WriteOnly) && file.write(json) == json.size());
                file.close();
                RuleSetLoader::loadLayouts(layoutRoot.path(), mapper, report);
                check("layout reload preserves caps lock", report.errors.isEmpty()
                      && mapper.overrideFor(y) && mapper.fromPressed(y, 0).character == U'Z');
                check("remove the temporary override", file.remove());
                RuleSetLoader::loadLayouts(layoutRoot.path(), mapper, report);
                check("layout reload drops removed overrides", !mapper.overrideFor(y)
                      && mapper.fromPressed(y, 0).character == U'Y');
            }
            check("capture stopped", controller.hookState() == QStringLiteral("stopped"));
            controller.requestPermissions();
            check("retry cannot start capture in no-hook run", controller.hookState() == QStringLiteral("stopped"));
            const auto* start = window ? window->findChild<QQuickItem*>(QStringLiteral("startCapture")) : nullptr;
            check("capture controls respect the no-hook launch", start && !start->isVisible());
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
                check("requested mode selected in session", controller.languageId() == id);
                check("mode save acknowledged", !controller.unsavedPreferences());
                check("mode persistence", saved.languageId() == id);
                check("mode visible to a new settings reader", Settings{}.languageId() == id);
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
            check("standalone language preferences can change independently",
                  controller.saveAccentOptions(QStringLiteral("es"), false, QStringLiteral("~"))
                  && controller.languageId() == QStringLiteral("fr")
                  && controller.restoreAccents()
                  && controller.previewTypingFor(QStringLiteral("es"), QStringLiteral("manana ~'a ")) == QStringLiteral("manana á "));
            check("standalone options reject Automatic and malformed prefixes",
                  !controller.saveAccentOptions(QStringLiteral("auto-es-en"), false, QStringLiteral("~"))
                  && !controller.saveAccentOptions(QStringLiteral("es"), true, QStringLiteral("!")));
            const auto shortcut = controller.cycleChord();
            controller.setCycleChord(QStringLiteral("some-unsupported-shortcut"));
            check("invalid shortcut leaves the supported chord in place", controller.cycleChord() == shortcut);
            controller.setLanguageId(QStringLiteral("auto"));
            check("QML preview binding", window && window->property("previewOutput").toString() == QStringLiteral("hôm nay tôi đến New York"));
            const auto limitedText = QString(controller.previewLimit() - 1, QLatin1Char('0')) + QStringLiteral("😀extra");
            check("preview limit preserves UTF-16 boundaries",
                  controller.previewTypingFor(QStringLiteral("missing"), limitedText).size() == controller.previewLimit() - 1);
            const auto* footer = window ? window->findChild<QObject*>(QStringLiteral("statusFooter")) : nullptr;
            check("no-tray footer reports stopped capture", footer && footer->property("text").toString().contains(
                QStringLiteral("Close quits · Capture stopped")));
            check("seed a newer literal preference outside the controller",
                  saved.saveEngineOptions(QStringLiteral("auto"), {{"literalWords", "external"}}));
            controller.setEnabled(false);
            check("pausing preserves unrelated preferences",
                  !saved.enabled() && saved.engineOptions(QStringLiteral("auto"))["literalWords"] == "external");
            check("clear the isolated literal preference",
                  saved.saveEngineOptions(QStringLiteral("auto"), {{"literalWords", ""}}));
            check("paused footer follows assistance state", footer && footer->property("text").toString().contains(
                QStringLiteral("Close quits · Paused")));
            controller.setEnabled(true);
            check("resuming assistance preserves the no-hook state", !controller.hookRunning()
                  && controller.captureStatus() == QStringLiteral("Capture stopped"));
            if (window) {
                checkTrayMenu(controller, *window, footer, check);
                for (const auto* route : {u"typing", u"languages", u"preferences", u"applications", u"setup", u"about"}) {
                    const auto name = QString::fromUtf16(route);
                    auto* glyph = window->findChild<QQuickItem*>(name + QStringLiteral("Glyph"));
                    check("navigation icon loaded at display scale", glyph && glyph->isVisible()
                          && glyph->property("status").toInt() == 1 // Image.Ready
                          && glyph->property("sourceSize").toSize().width() >= qRound(glyph->width() * window->devicePixelRatio()));
                    const QColor ink("#24528a");
                    for (int size : {16, 20, 24, 32}) {
                        const auto image = retro::workbenchIcon(name, ink, size);
                        bool painted = false;
                        for (int y = 0; y < image.height(); ++y)
                            for (int x = 0; x < image.width(); ++x)
                                painted |= image.pixelColor(x, y) == ink;
                        check("line icon has solid ink and clear corners", painted && image.size() == QSize(size, size)
                              && !image.pixelColor(0, 0).alpha() && !image.pixelColor(size - 1, size - 1).alpha());
                    }
                }
                auto* nav = window->findChild<QQuickItem*>(QStringLiteral("preferencesNavigation"));
                check("preferences navigation is focusable", nav && nav->property("activeFocusOnTab").toBool());
                check("preferences navigation exposes its accessible tab name",
                      accessibleControl(nav, QAccessible::PageTab, u"Preferences page"));
                if (nav) {
                    nav->forceActiveFocus(Qt::TabFocusReason);
                    check("keyboard focus reaches navigation", nav->hasActiveFocus());
                    press(*window, Qt::Key_Space);
                    check("Space opens Preferences", window->property("page") == QStringLiteral("preferences"));
                    press(*window, Qt::Key_Space);
                    check("selected page stays checked when activated again", nav->property("checked").toBool());
                    const auto* tab = QAccessible::queryAccessibleInterface(nav);
                    check("active preferences tab exposes selection",
                          tab && tab->state().selectable && tab->state().selected);
                    press(*window, window->property("wideNavigation").toBool() ? Qt::Key_Down : Qt::Key_Right);
                    check("arrow key selects the next navigation tab and moves focus",
                          window->property("page") == QStringLiteral("applications")
                          && window->activeFocusItem() && window->activeFocusItem()->property("route") == QStringLiteral("applications"));
                    press(*window, Qt::Key_End);
                    check("End selects the last navigation tab", window->property("page") == QStringLiteral("about"));
                    press(*window, Qt::Key_Home);
                    check("Home selects the first navigation tab", window->property("page") == QStringLiteral("typing"));
                }
                window->setProperty("page", QStringLiteral("typing"));
                const auto* tab = nav ? QAccessible::queryAccessibleInterface(nav) : nullptr;
                check("preferences tab loses accessibility selection when another page opens",
                      tab && !tab->state().selected);
                auto* input = window->findChild<QQuickItem*>(QStringLiteral("practiceInput"));
                auto* result = window->findChild<QQuickItem*>(QStringLiteral("practiceResult"));
                auto* mode = window->findChild<QQuickItem*>(QStringLiteral("typingMode"));
                check("practice input exists", input != nullptr);
                check("practice result is read-only", result && result->property("readOnly").toBool());
                check("practice profile exposes its accessible combo name",
                      accessibleControl(mode, QAccessible::ComboBox, u"Preview mode"));
                check("raw practice field exposes its accessible name",
                      accessibleControl(input, QAccessible::EditableText, u"Raw practice keys"));
                check("composed practice field exposes its accessible name and read-only state",
                      accessibleControl(result, QAccessible::EditableText, u"Composed practice result")
                          && QAccessible::queryAccessibleInterface(result)->state().readOnly);
                if (input) {
                    input->forceActiveFocus(Qt::TabFocusReason);
                    check("practice input receives keyboard focus", input->hasActiveFocus());
                    press(*window, Qt::Key_Tab);
                    check("Tab leaves the editor without entering text", !input->hasActiveFocus()
                          && input->property("text") == window->property("defaultPracticeExample"));
                }
                auto* typing = window->findChild<QQuickItem*>(QStringLiteral("typingPage"));
                auto* literal = window->findChild<QQuickItem*>(QStringLiteral("literalPracticeWord"));
                auto* undo = window->findChild<QQuickItem*>(QStringLiteral("undoPracticeEdit"));
                check("practice command controls are present", typing && input && literal && undo);
                if (typing && input && literal && undo) {
                    const auto draft = QStringLiteral("😀\nhoom");
                    // Qt offscreen uses the in-process QPlatformClipboard.
                    // Never exercise paste or copy on a desktop platform plugin.
                    if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
                        auto* copy = window->findChild<QQuickItem*>(QStringLiteral("copyPracticeResult"));
                        QGuiApplication::clipboard()->setText(draft);
                        input->forceActiveFocus(Qt::TabFocusReason);
                        press(*window, Qt::Key_A, Qt::ControlModifier);
                        press(*window, Qt::Key_V, Qt::ControlModifier);
                        check("paste replaces selected raw keys and composes once",
                              input->property("text") == draft
                              && window->property("previewOutput") == QStringLiteral("😀\nhôm"));
                        check("paste keeps the editor focused with the cursor after the text",
                              input->hasActiveFocus() && input->property("cursorPosition").toInt() == draft.size());
                        check("copy result has an accessible button", accessibleControl(copy, QAccessible::Button, u"Copy result"));
                        if (copy) {
                            copy->forceActiveFocus(Qt::TabFocusReason);
                            press(*window, Qt::Key_Space);
                            input->forceActiveFocus(Qt::TabFocusReason);
                            press(*window, Qt::Key_A, Qt::ControlModifier);
                            press(*window, Qt::Key_V, Qt::ControlModifier);
                            check("explicit copy returns composed Unicode without changing accents on paste",
                                  input->property("text") == QStringLiteral("😀\nhôm")
                                  && window->property("previewOutput") == input->property("text"));
                        }
                    }
                    input->setProperty("text", draft);
                    check("Automatic composes the word after a Unicode line",
                          window->property("previewOutput") == QStringLiteral("😀\nhôm"));
                    literal->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Space);
                    check("literal command recovers the active word without editing raw keys",
                          window->property("previewOutput") == draft && input->property("text") == draft);
                    undo->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Space);
                    check("undo uses the Automatic engine history after Escape",
                          window->property("previewOutput") == QStringLiteral("😀\nhôm")
                          && input->property("text") == draft && !controller.hookRunning());
                    input->setProperty("text", draft + QLatin1Char(' '));
                    press(*window, Qt::Key_Space);
                    check("practice undo cannot reach a committed word",
                          window->property("previewOutput") == QStringLiteral("😀\nhôm ")
                          && !typing->property("editMessage").toString().isEmpty());
                    input->setProperty("text", limitedText);
                    check("truncated practice blocks both composition actions",
                          !literal->isEnabled() && !undo->isEnabled() && input->property("text") == limitedText);
                    typing->setProperty("previewModeId", QStringLiteral("de"));
                    check("standalone German hides unsupported commands", !literal->isVisible() && !undo->isVisible());
                    typing->setProperty("previewModeId", QString());
                    input->setProperty("text", window->property("defaultPracticeExample"));
                }
                auto* languages = window->findChild<QQuickItem*>(QStringLiteral("languagesPage"));
                auto* filter = window->findChild<QQuickItem*>(QStringLiteral("languageFilter"));
                auto* tryMode = window->findChild<QQuickItem*>(QStringLiteral("tryLanguageMode"));
                check("language finder controls are loaded", typing && languages && filter && tryMode);
                if (typing && languages && filter && tryMode && input) {
                    window->setProperty("page", QStringLiteral("languages"));
                    check("language filter exposes its accessible field name",
                          accessibleControl(filter, QAccessible::EditableText, u"Search by language or code"));
                    filter->setProperty("text", QStringLiteral("nonexistent synthetic language"));
                    check("language finder reports no results", languages->property("matchCount").toInt() == 0);
                    filter->setProperty("text", QStringLiteral("french"));
                    check("language finder matches standalone, Automatic and shipped custom example",
                          languages->property("matchCount").toInt() == 3);
                    auto* choice = visualChild(*window->contentItem(), u"languageChoice-fr");
                    check("French search result is keyboard reachable", choice != nullptr);
                    if (choice) {
                        choice->forceActiveFocus(Qt::TabFocusReason);
                        press(*window, Qt::Key_Space);
                    }
                    const auto example = controller.practiceSample(QStringLiteral("fr"));
                    check("language details show the configured keys and real French composition",
                          example.contains(QStringLiteral("~gu")) && languages->property("exampleKeys") == example
                          && languages->property("exampleResult") == controller.previewTypingFor(QStringLiteral("fr"), example));
                    tryMode->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Space);
                    check("try mode opens the laboratory without switching capture",
                          window->property("page") == QStringLiteral("typing")
                          && typing->property("effectiveModeId") == QStringLiteral("fr")
                          && controller.languageId() == QStringLiteral("auto"));
                    input->setProperty("text", QStringLiteral("etudiant "));
                    check("practice uses the preview mode and real engine",
                          window->property("previewOutput") == QStringLiteral("étudiant "));
                    typing->setProperty("previewModeId", QStringLiteral("es"));
                    check("changing mode keeps edited practice text", input->property("text") == QStringLiteral("etudiant "));
                    auto* sample = window->findChild<QQuickItem*>(QStringLiteral("loadPracticeSample"));
                    auto* dialog = window->findChild<QObject*>(QStringLiteral("replacePracticeSample"));
                    check("practice sample replacement controls exist", sample && dialog);
                    if (sample && dialog) {
                        sample->forceActiveFocus(Qt::TabFocusReason);
                        press(*window, Qt::Key_Space);
                        check("loading a sample confirms before replacing edits",
                              dialog->property("visible").toBool() && input->property("text") == QStringLiteral("etudiant "));
                        QMetaObject::invokeMethod(dialog, "reject");
                    }
                    auto* clear = window->findChild<QQuickItem*>(QStringLiteral("clearPractice"));
                    check("practice clear control exists", clear != nullptr);
                    if (clear) {
                        clear->forceActiveFocus(Qt::TabFocusReason);
                        QKeyEvent down(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier);
                        QCoreApplication::sendEvent(window, &down);
                        check("practice clear shows its pressed state before release", clear->property("down").toBool());
                        QKeyEvent up(QEvent::KeyRelease, Qt::Key_Space, Qt::NoModifier);
                        QCoreApplication::sendEvent(window, &up);
                        check("practice clear resets raw and composed text",
                              input->property("text").toString().isEmpty()
                              && window->property("previewOutput").toString().isEmpty());
                        const auto* clearInterface = QAccessible::queryAccessibleInterface(clear);
                        check("empty practice disables its clear action",
                              !clear->isEnabled() && clearInterface && clearInterface->state().disabled);
                        check("disabled practice action remains readable", readableDisabledLabel(clear, window->color()));
                    }
                    typing->setProperty("previewModeId", QString());
                    input->setProperty("text", window->property("defaultPracticeExample"));
                    filter->setProperty("text", QString());
                    window->setProperty("page", QStringLiteral("languages"));
                    auto* useMode = window->findChild<QQuickItem*>(QStringLiteral("useLanguageMode"));
                    check("apply language control exists", useMode != nullptr);
                    if (useMode) {
                        useMode->forceActiveFocus(Qt::TabFocusReason);
                        press(*window, Qt::Key_Space);
                        check("use mode updates the actual and saved typing profile",
                              controller.languageId() == QStringLiteral("fr")
                              && Settings{}.languageId() == controller.languageId());
                    }
                    controller.setLanguageId(QStringLiteral("auto"));
                }
                auto* preferences = window->findChild<QQuickItem*>(QStringLiteral("preferencesPage"));
                auto* words = window->findChild<QQuickItem*>(QStringLiteral("literalWordsEditor"));
                auto* entry = window->findChild<QQuickItem*>(QStringLiteral("literalWordEntry"));
                auto* list = window->findChild<QQuickItem*>(QStringLiteral("literalWordList"));
                auto* applyWords = window->findChild<QQuickItem*>(QStringLiteral("applyLiteralWords"));
                auto* discardWords = window->findChild<QQuickItem*>(QStringLiteral("discardLiteralWords"));
                const auto activate = [window](QQuickItem* button) {
                    button->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Space);
                };
                auto* details = window->findChild<QQuickItem*>(QStringLiteral("languagePreferences"));
                check("language details have a settings action", details && preferences && languages);
                if (details && preferences && languages) {
                    window->setProperty("page", QStringLiteral("languages"));
                    languages->setProperty("selectedId", QStringLiteral("auto-european"));
                    activate(details);
                    check("Automatic links to literal words instead of unrelated standalone settings",
                          window->property("page") == QStringLiteral("preferences")
                          && preferences->property("section") == QStringLiteral("literal"));
                    window->setProperty("page", QStringLiteral("languages"));
                    languages->setProperty("selectedId", QStringLiteral("fr"));
                    activate(details);
                    check("French links to standalone French options",
                          window->property("page") == QStringLiteral("preferences")
                          && preferences->property("section") == QStringLiteral("languages")
                          && preferences->property("language") == QStringLiteral("fr"));
                }
                auto* reset = window->findChild<QQuickItem*>(QStringLiteral("resetAccentOptions"));
                auto* dialog = window->findChild<QObject*>(QStringLiteral("confirmAccentReset"));
                auto* restore = window->findChild<QQuickItem*>(QStringLiteral("restoreStandaloneAccents"));
                auto* prefix = window->findChild<QQuickItem*>(QStringLiteral("standaloneComposePrefix"));
                check("standalone preference controls loaded", preferences && reset && dialog && restore && prefix);
                if (preferences && reset && dialog && restore && prefix) {
                    window->setProperty("page", QStringLiteral("preferences"));
                    preferences->setProperty("section", QStringLiteral("languages"));
                    preferences->setProperty("language", QStringLiteral("es"));
                    const auto french = Settings{}.engineOptions(QStringLiteral("fr"));
                    const auto spanish = Settings{}.engineOptions(QStringLiteral("es"));
                    check("Spanish controls reflect disabled restoration and tilde",
                          !restore->property("checked").toBool() && prefix->property("currentIndex").toInt() == 1);
                    activate(restore);
                    check("enabling restoration preserves the compose prefix and updates the real preview",
                          restore->property("checked").toBool()
                          && controller.previewTypingFor(QStringLiteral("es"), QStringLiteral("manana ~'a ")) == QStringLiteral("mañana á "));
                    activate(restore);
                    prefix->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Up);
                    check("keyboard prefix change preserves disabled restoration",
                          prefix->property("currentIndex").toInt() == 0
                          && controller.previewTypingFor(QStringLiteral("es"), QStringLiteral("manana `'a ")) == QStringLiteral("manana á "));
                    press(*window, Qt::Key_Down);
                    check("changing both controls back restores the original Spanish settings",
                          Settings{}.engineOptions(QStringLiteral("es")) == spanish);
                    activate(reset);
                    check("reset confirmation identifies Spanish and defaults to Cancel",
                          dialog->property("visible").toBool() && dialog->property("title").toString().contains(QStringLiteral("Spanish"))
                          && window->activeFocusItem() && window->activeFocusItem()->property("text") == QStringLiteral("Cancel"));
                    press(*window, Qt::Key_Escape);
                    check("cancelling reset preserves Spanish options", !dialog->property("visible").toBool()
                          && Settings{}.engineOptions(QStringLiteral("es")) == spanish);
                    activate(reset);
                    press(*window, Qt::Key_Backtab, Qt::ShiftModifier);
                    press(*window, Qt::Key_Space);
                    auto options = Settings{}.engineOptions(QStringLiteral("es"));
                    check("confirmed reset changes only the selected language",
                          !dialog->property("visible").toBool() && options["restoreAccents"] == "true"
                          && options["composePrefix"] == "`" && Settings{}.engineOptions(QStringLiteral("fr")) == french
                          && restore->property("checked").toBool() && prefix->property("currentIndex").toInt() == 0
                          && controller.languageId() == QStringLiteral("auto"));
                    preferences->setProperty("language", QStringLiteral("vi"));
                }
                check("literal draft controls loaded", preferences && words && entry && list && applyWords && discardWords);
                if (preferences && words && entry && list && applyWords && discardWords) {
                    window->setProperty("page", QStringLiteral("preferences"));
                    preferences->setProperty("section", QStringLiteral("literal"));
                    entry->setProperty("text", QStringLiteral("heens"));
                    entry->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Return);
                    check("literal editor stages a word without changing saved options",
                          list->property("count").toInt() == 1 && controller.literalWords().isEmpty());
                    auto* quitPrompt = window->findChild<QObject*>(QStringLiteral("discardOnQuit"));
                    check("staged words alone require a quit decision",
                          !window->close() && quitPrompt && quitPrompt->property("visible").toBool());
                    press(*window, Qt::Key_Escape);
                    entry->forceActiveFocus(Qt::TabFocusReason);
                    entry->setProperty("text", QStringLiteral("pending"));
                    check("Apply cannot silently omit a pending word", !applyWords->isEnabled()
                          && discardWords->isEnabled() && controller.literalWords().isEmpty());
                    entry->setProperty("text", QStringLiteral("HEENS"));
                    press(*window, Qt::Key_Return);
                    check("duplicate input leaves the draft unchanged", list->property("count").toInt() == 1);
                    discardWords->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Space);
                    check("discard restores the saved draft", list->property("count").toInt() == 0);
                    entry->setProperty("text", QStringLiteral("heens"));
                    entry->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Return);
                    applyWords->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Space);
                    const auto savedOptions = Settings{}.engineOptions(QStringLiteral("auto"));
                    const auto savedWords = savedOptions.find("literalWords");
                    check("applied literal word roundtrips and changes the real preview",
                          savedWords != savedOptions.end() && savedWords->second == "heens"
                          && controller.previewTyping(QStringLiteral("heens ")) == QStringLiteral("heens "));
                    check("Unicode words and duplicates are handled during save",
                          controller.saveLiteralWordList(QStringLiteral("heens, Über \n HEENS")).isEmpty()
                          && controller.literalWords() == QStringLiteral("heens\nÜber"));
                    check("invalid literal data leaves prior values intact",
                          !controller.saveLiteralWordList(QString(QChar(0x0001))).isEmpty()
                          && controller.literalWords() == QStringLiteral("heens\nÜber"));
                    auto* filterWords = window->findChild<QQuickItem*>(QStringLiteral("literalWordFilter"));
                    auto* remove = window->findChild<QQuickItem*>(QStringLiteral("removeLiteralWord"));
                    auto* undoChange = window->findChild<QQuickItem*>(QStringLiteral("undoLiteralWord"));
                    auto* confirm = window->findChild<QObject*>(QStringLiteral("confirmWordRemoval"));
                    check("personal word editing controls exist", filterWords && remove && undoChange && confirm);
                    if (filterWords && remove && undoChange && confirm) {
                        filterWords->setProperty("text", QStringLiteral("über"));
                        check("Unicode filter matches the second entry", list->property("count").toInt() == 1);
                        list->setProperty("currentIndex", 0);
                        activate(remove);
                        activate(applyWords);
                        check("removing a filtered word requires confirmation", confirm->property("visible").toBool()
                              && list->property("count").toInt() == 0 && controller.literalWords() == QStringLiteral("heens\nÜber"));
                        QMetaObject::invokeMethod(confirm, "reject");
                        activate(undoChange);
                        check("undo restores the removed word after cancellation", !words->property("dirty").toBool()
                              && list->property("count").toInt() == 1 && !confirm->property("visible").toBool());
                    }
                    entry->setProperty("text", QStringLiteral("unsaved"));
                    entry->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Return);
                    window->setProperty("page", QStringLiteral("typing"));
                    window->setProperty("page", QStringLiteral("preferences"));
                    preferences->setProperty("section", QStringLiteral("shortcuts"));
                    controller.reloadLiteralWords();
                    preferences->setProperty("section", QStringLiteral("literal"));
                    check("literal draft survives navigation", words->property("dirty").toBool()
                          && list->property("count").toInt() == 3 && controller.literalWords() == QStringLiteral("heens\nÜber"));
                    check("second writer changes the personal list",
                          saved.saveEngineOptions(QStringLiteral("auto"), {{"literalWords", "newer"}}));
                    activate(applyWords);
                    check("Apply protects a newer list and keeps the draft", words->property("error").toBool()
                          && list->property("count").toInt() == 3
                          && saved.engineOptions(QStringLiteral("auto"))["literalWords"] == "newer");
                    activate(discardWords);
                    check("discard reloads the newer list", !words->property("dirty").toBool()
                          && list->property("count").toInt() == 1 && controller.literalWords() == QStringLiteral("newer"));
                    check("reset the isolated word list", controller.saveLiteralWordList(QString()).isEmpty());
                    preferences->setProperty("section", QStringLiteral("languages"));
                }
                // Exercise the real editor model even on a no-hook desktop where
                // the Windows-only page is hidden. Never write application rules.
                {
                    auto* apps = window->findChild<QQuickItem*>(QStringLiteral("applicationsPage"));
                    auto* combo = window->findChild<QQuickItem*>(QStringLiteral("applicationMode"));
                    auto* stage = window->findChild<QQuickItem*>(QStringLiteral("stageApplicationRule"));
                    check("application profile reload fixture", apps && combo && stage);
                    if (apps && combo && stage) {
                        const auto rules = Settings::configDirectory() + QStringLiteral("/rules/");
                        QTemporaryFile earlier(rules + QStringLiteral("aa-XXXXXX.json"));
                        QTemporaryFile chosen(rules + QStringLiteral("zz-XXXXXX.json"));
                        const auto addProfile = [](QTemporaryFile& file, const QByteArray& id) {
                            const QByteArray data = R"({"id":")" + id
                                + R"(","rules":[{"trigger":"zz","replacement":"z"}]})";
                            const bool ok = file.open() && !file.fileName().isEmpty() && file.write(data) == data.size();
                            file.close();
                            return ok;
                        };
                        check("write synthetic selected profile", addProfile(chosen, "chosen"));
                        controller.reloadCustomRules();
                        const QString id = QStringLiteral("custom:chosen");
                        const QVariant row = QVariantMap{{"image", "scratch.exe"}, {"mode", id}};
                        check("open custom mode by ID", QMetaObject::invokeMethod(apps, "edit", Q_ARG(QVariant, row))
                              && combo->property("currentValue") == id);
                        const auto before = combo->property("currentIndex").toInt();
                        check("insert an earlier synthetic profile", addProfile(earlier, "earlier"));
                        controller.reloadCustomRules();
                        check("reorder preserves the selected ID without making the editor dirty",
                              combo->property("currentValue") == id && combo->property("currentIndex").toInt() > before
                              && !apps->property("editorChanged").toBool());
                        check("remove selected synthetic profile", chosen.remove());
                        controller.reloadCustomRules();
                        check("missing profile blocks staging without silently selecting a replacement",
                              combo->property("currentIndex").toInt() == -1 && !stage->isEnabled()
                              && !apps->property("editorChanged").toBool());
                        QMetaObject::invokeMethod(apps, "stage");
                        check("missing mode cannot enter the draft", !apps->property("dirty").toBool());
                        check("explicit pass-through recovers a missing mode",
                              QMetaObject::invokeMethod(combo, "activated", Q_ARG(int, 0))
                              && combo->property("currentValue") == QStringLiteral("literal")
                              && stage->isEnabled() && apps->property("editorChanged").toBool());
                        QMetaObject::invokeMethod(apps, "clearEditor");
                        check("remove earlier synthetic profile", earlier.remove());
                        controller.reloadCustomRules();
                    }
                }
                if (controller.applicationRulesSupported()) {
                    window->setProperty("page", QStringLiteral("applications"));
                    auto* image = window->findChild<QQuickItem*>(QStringLiteral("applicationImage"));
                    auto* stage = window->findChild<QQuickItem*>(QStringLiteral("stageApplicationRule"));
                    auto* apply = window->findChild<QQuickItem*>(QStringLiteral("saveApplicationRules"));
                    check("application rule fields loaded", image && stage && apply);
                    check("executable field exposes its accessible name",
                          accessibleControl(image, QAccessible::EditableText, u"Executable name"));
                    if (image && stage && apply) {
                        check("inactive rule actions keep readable labels",
                              readableDisabledLabel(stage, window->color()) && readableDisabledLabel(apply, window->color()));
                        image->setProperty("text", QStringLiteral("diagnostic-app-canary.exe"));
                        auto* exitDialog = window->findChild<QObject*>(QStringLiteral("discardOnQuit"));
                        check("close protects an unstaged Windows rule", !window->close() && exitDialog
                              && exitDialog->property("visible").toBool());
                        press(*window, Qt::Key_Escape);
                        stage->forceActiveFocus(Qt::TabFocusReason);
                        press(*window, Qt::Key_Space);
                        check("application changes stay staged before Apply", controller.applicationRules().isEmpty());
                        image->setProperty("text", QStringLiteral("pending.exe"));
                        check("Apply cannot erase an unstaged executable", !apply->isEnabled()
                              && stage->isEnabled() && controller.applicationRules().isEmpty());
                        image->setProperty("text", QString());
                        check("clearing the pending executable restores Apply", apply->isEnabled());
                        check("close protects a staged Windows rule", !window->close() && exitDialog
                              && exitDialog->property("visible").toBool());
                        press(*window, Qt::Key_Escape);
                        apply->forceActiveFocus(Qt::TabFocusReason);
                        press(*window, Qt::Key_Space);
                        const auto savedRules = Settings{}.windowsApplicationRules();
                        check("application rules roundtrip without changing the default or native config",
                              savedRules.value(QStringLiteral("diagnostic-app-canary.exe")) == QStringLiteral("literal")
                              && controller.languageId() == QStringLiteral("auto")
                              && Settings{}.applicationModes().empty());
                        const QVariantList duplicates{
                            QVariantMap{{"image", "first.exe"}, {"mode", "literal"}},
                            QVariantMap{{"image", "FIRST.EXE"}, {"mode", "fr"}}};
                        const QVariantList path{QVariantMap{{"image", "folder/private.exe"}, {"mode", "de"}}};
                        const QVariantList missing{QVariantMap{{"image", "file.exe"}, {"mode", "missing"}}};
                        check("application rule validation leaves the saved list intact",
                              !controller.saveApplicationRules(duplicates).isEmpty()
                              && !controller.saveApplicationRules(path).isEmpty()
                              && !controller.saveApplicationRules(missing).isEmpty()
                              && Settings{}.windowsApplicationRules() == savedRules);
                        auto* apps = window->findChild<QQuickItem*>(QStringLiteral("applicationsPage"));
                        auto* discard = window->findChild<QQuickItem*>(QStringLiteral("discardApplicationRules"));
                        image->setProperty("text", QStringLiteral("draft.exe"));
                        activate(stage);
                        window->setProperty("page", QStringLiteral("about"));
                        window->setProperty("page", QStringLiteral("applications"));
                        check("application draft survives navigation", apps && discard && apps->property("dirty").toBool()
                              && controller.applicationRules().size() == 1);
                        const QVariantMap newer{{QStringLiteral("newer.exe"), QStringLiteral("fr")}};
                        check("second writer changes application rules", saved.saveWindowsApplicationRules(newer));
                        controller.reloadCustomRules();
                        check("reload preserves a staged list and its conflict baseline",
                              apps && apps->property("dirty").toBool()
                              && apps->property("saved").toList() != controller.applicationRules());
                        activate(apply);
                        check("Apply protects newer rules and keeps the draft", apps && apps->property("error").toBool()
                              && apps->property("dirty").toBool() && saved.windowsApplicationRules() == newer);
                        if (apps && discard) {
                            activate(discard);
                            check("discard reloads newer rules", !apps->property("dirty").toBool()
                                  && apps->property("saved").toList() == controller.applicationRules()
                                  && saved.windowsApplicationRules() == newer);
                        }
                        auto* search = window->findChild<QQuickItem*>(QStringLiteral("applicationFilter"));
                        auto* rows = window->findChild<QQuickItem*>(QStringLiteral("applicationList"));
                        auto* remove = window->findChild<QQuickItem*>(QStringLiteral("removeApplicationRule"));
                        auto* confirm = window->findChild<QObject*>(QStringLiteral("confirmRuleRemoval"));
                        check("application editing controls exist", search && rows && remove && confirm);
                        if (search && rows && remove && confirm) {
                            search->setProperty("text", QStringLiteral("NEWER"));
                            rows->setProperty("currentIndex", 0);
                            image->setProperty("text", QStringLiteral("pending.exe"));
                            rows->forceActiveFocus(Qt::TabFocusReason);
                            press(*window, Qt::Key_Return);
                            check("opening a rule preserves an unfinished executable",
                                  image->property("text") == QStringLiteral("pending.exe") && image->hasActiveFocus());
                            image->setProperty("text", QString());
                            rows->forceActiveFocus(Qt::TabFocusReason);
                            press(*window, Qt::Key_Return);
                            check("Enter edits the filtered application", image->property("text") == QStringLiteral("newer.exe"));
                            activate(remove);
                            activate(apply);
                            check("removing a rule requires confirmation", confirm->property("visible").toBool()
                                  && saved.windowsApplicationRules() == newer);
                            QMetaObject::invokeMethod(confirm, "reject");
                            check("cancelling preserves the saved rule and draft", saved.windowsApplicationRules() == newer
                                  && apply->isEnabled() && rows->property("count").toInt() == 0);
                            activate(apply);
                            QMetaObject::invokeMethod(confirm, "accept");
                            check("confirming removes the saved rule", saved.windowsApplicationRules().isEmpty());
                            search->setProperty("text", QString());
                            image->setProperty("text", QStringLiteral("diagnostic-app-canary.exe"));
                            activate(stage);
                            activate(apply);
                            check("restore synthetic application canary", saved.windowsApplicationRules() == savedRules);
                            check("external writer changes the clean rule list", saved.saveWindowsApplicationRules(newer));
                            controller.reloadCustomRules();
                            check("reload refreshes clean saved and draft rules together",
                                  apps && !apps->property("dirty").toBool()
                                  && apps->property("saved").toList() == controller.applicationRules()
                                  && apps->property("draft").toList() == controller.applicationRules()
                                  && saved.windowsApplicationRules() == newer);
                            check("restore after external reload", saved.saveWindowsApplicationRules(savedRules));
                            controller.reloadCustomRules();
                        }
                    }
                }
            }
            check("screenshot directory", QDir().mkpath(output));
            check("seed private synthetic diagnostic canaries",
                  controller.saveLiteralWordList(QStringLiteral("diagnostic-personal-canary")).isEmpty());
            const QString reportPath = QDir(output).absoluteFilePath(QStringLiteral("diagnostics.json"));
            check("export local diagnostic report", controller.exportDiagnostics(QUrl::fromLocalFile(reportPath)));
            QFile diagnosticFile(reportPath);
            const bool reportOpened = diagnosticFile.open(QIODevice::ReadOnly);
            const auto diagnosticBytes = diagnosticFile.readAll();
            const auto diagnostic = QJsonDocument::fromJson(diagnosticBytes).object();
            check("report matches the no-capture launch and build",
                  reportOpened && diagnostic.size() == 8
                  && diagnostic.value(QStringLiteral("capture")) == QStringLiteral("stopped")
                  && diagnostic.value(QStringLiteral("captureAllowed")) == false
                  && diagnostic.value(QStringLiteral("source")) == controller.buildRevision());
            check("report excludes literal words and local paths",
                  !diagnosticBytes.contains("diagnostic-personal-canary")
                  && !diagnosticBytes.contains("diagnostic-app-canary.exe")
                  && !diagnosticBytes.contains(QDir(output).absolutePath().toUtf8())
                  && !diagnostic.contains(QStringLiteral("settings")));
            check("diagnostics reject non-local destinations",
                  !controller.exportDiagnostics(QUrl(QStringLiteral("https://example.invalid/report.json"))));
            check("clear diagnostic canary from isolated settings", controller.saveLiteralWordList(QString()).isEmpty());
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
            if (qEnvironmentVariableIntValue("SCHNELLERTYPE_SMOKE_SYSTEM_COLORS") == 1) {
                QPalette palette;
                palette.setColor(QPalette::Window, Qt::black);
                palette.setColor(QPalette::WindowText, Qt::white);
                palette.setColor(QPalette::Base, Qt::black);
                palette.setColor(QPalette::Button, Qt::black);
                palette.setColor(QPalette::Highlight, Qt::yellow);
                palette.setColor(QPalette::HighlightedText, Qt::black);
                palette.setColor(QPalette::Light, Qt::white);
                palette.setColor(QPalette::Dark, Qt::black);
                QApplication::setPalette(palette);
                controller.setAppearance(QStringLiteral("system-colors"));
                const auto actual = controller.presentationPalette();
                check("system contrast palette reaches the workbench",
                      window && window->color() == QColor(Qt::black)
                      && actual.value(QStringLiteral("ink")).value<QColor>() == QColor(Qt::white)
                      && actual.value(QStringLiteral("focus")).value<QColor>() == QColor(Qt::yellow));
                check("system contrast palette distinguishes text, selection and focus",
                      contrast(actual, "ink", "canvas") >= 4.5
                      && contrast(actual, "onSelect", "select") >= 4.5
                      && contrast(actual, "focus", "field") >= 3);
            }
            if (auto* pending = window->findChild<QQuickItem*>(QStringLiteral("literalWordEntry")))
                pending->setProperty("text", QStringLiteral("unfinished"));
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
        const QStringList pages = {QStringLiteral("typing"), QStringLiteral("languages"),
                                   QStringLiteral("preferences"), QStringLiteral("applications"),
                                   QStringLiteral("setup"), QStringLiteral("about")};
        const QList<QSize> sizes = {QSize(820, 740), QSize(640, 560), QSize(920, 720), QSize(1024, 768)};
        const QStringList labels = {QStringLiteral("normal"), QStringLiteral("minimum"),
                                    QStringLiteral("wide"), QStringLiteral("large")};
        const auto frames = 2 * pages.size() * sizes.size();
        // Let actual bindings/layout/render settle between changing and grabbing.
        if (run->frame % 2 == 0 && run->frame < frames) {
            const int shot = run->frame / 2;
            // A slow duplicate launch can leave this timer overdue before
            // Qt Quick has presented the resized layout. Wait for a frame
            // from the requested page before measuring or grabbing it.
            run->rendered = false;
            window->resize(sizes[shot / pages.size()]);
            window->setProperty("page", pages[shot % pages.size()]);
            window->show();
            QObject::connect(window, &QQuickWindow::frameSwapped, timer,
                             [run] { run->rendered = true; },
                             static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection));
            window->update();
        } else if (run->frame < frames) {
            if (!run->rendered)
                return;
            const int shot = run->frame / 2;
            const auto size = sizes[shot / pages.size()];
            const int railWidth = window->property("navigationWidth").toInt();
            check("navigation adapts to window width and text size",
                  railWidth >= 156 && window->property("wideNavigation").toBool() == (size.width() >= 664 + railWidth));
            const bool largeText = QCoreApplication::arguments().contains(QStringLiteral("--smoke-large-text"));
            if (largeText)
                check("large application font reaches the navigation controls", railWidth >= 216);
            if (shot % pages.size() == 0) {
                auto* typing = window->findChild<QQuickItem*>(QStringLiteral("typingPage"));
                check("practice panes adapt to the workbench width",
                      typing && typing->property("practiceColumns").toInt() == (size.width() >= 920 && !largeText ? 2 : 1));
                if (size.width() == 640 && !largeText) {
                    const auto visibleEditor = [typing](const QQuickItem* editor) {
                        if (!typing || !editor || !editor->isVisible() || editor->property("text").toString().isEmpty())
                            return false;
                        const auto bounds = editor->mapRectToItem(typing, QRectF(0, 0, editor->width(), editor->height()));
                        const auto padding = editor->property("topPadding").toReal() + editor->property("bottomPadding").toReal();
                        return QRectF(0, 0, typing->width(), typing->height()).contains(bounds)
                            && bounds.height() >= 48 && bounds.height() >= editor->property("contentHeight").toReal() + padding;
                    };
                    check("raw keys and composed result fit together at minimum size",
                          visibleEditor(window->findChild<QQuickItem*>(QStringLiteral("practiceInput")))
                          && visibleEditor(window->findChild<QQuickItem*>(QStringLiteral("practiceResult"))));
                }
            }
            if (pages[shot % pages.size()] == QStringLiteral("preferences")) {
                auto* preferences = window->findChild<QQuickItem*>(QStringLiteral("preferencesPage"));
                const auto* picker = window->findChild<QQuickItem*>(QStringLiteral("preferencesSection"));
                const auto* indicator = picker ? picker->property("indicator").value<QQuickItem*>() : nullptr;
                const auto* label = picker ? picker->property("contentItem").value<QQuickItem*>() : nullptr;
                check("preferences selector keeps its label clear of the indicator",
                      indicator && label && label->x() + label->width() + 6 <= indicator->x());
                if (size.width() == 640) {
                    const auto* scrollBar = preferences ? visualChild(*preferences, u"workbenchScrollBar") : nullptr;
                    check("minimum preferences exposes a scrollbar before scrolling",
                          scrollBar && scrollBar->isVisible() && scrollBar->property("size").toDouble() < 1
                          && scrollBar->height() >= preferences->height() - 1
                          && scrollBar->x() + scrollBar->width() >= preferences->width() - 1);
                }
            }
            const auto image = window->grabWindow();
            const auto scale = window->devicePixelRatio();
            check("window snapshot follows effective display scaling",
                  std::abs(image.width() - qRound(window->width() * scale)) <= 1
                  && std::abs(image.height() - qRound(window->height() * scale)) <= 1);
            check("window-only runtime screenshot", !image.isNull() && image.save(
                QDir(output).filePath(QStringLiteral("%1-%2.png").arg(pages[shot % pages.size()], labels[shot / pages.size()]))));
            const auto next = pages[(shot + 1) % pages.size()];
            auto* nextTab = window->findChild<QQuickItem*>(next + QStringLiteral("Navigation"));
            check("mouse activates the next page through its visible tab",
                  clickButton(*window, nextTab) && window->property("page") == next
                  && nextTab->property("checked").toBool());
        } else if (run->frame == frames) {
            window->resize(640, 560);
            window->setProperty("page", QStringLiteral("typing"));
        } else if (run->frame < frames + 6) {
            auto* typing = window->findChild<QQuickItem*>(QStringLiteral("typingPage"));
            auto* input = window->findChild<QQuickItem*>(QStringLiteral("practiceInput"));
            auto* sample = window->findChild<QQuickItem*>(QStringLiteral("loadPracticeSample"));
            auto* dialog = window->findChild<QObject*>(QStringLiteral("replacePracticeSample"));
            const auto draft = QStringLiteral("Unsaved practice, tiếng Việt and français.");
            if (!typing || !input || !sample || !dialog) {
                check("minimum-window typing and dialog controls exist", false);
            } else if (run->frame == frames + 1) {
                auto* nav = window->findChild<QQuickItem*>(QStringLiteral("preferencesNavigation"));
                if (nav) {
                    nav->forceActiveFocus(Qt::TabFocusReason);
                    press(*window, Qt::Key_Right);
                }
                check("minimum-window navigation selects the neighboring tab",
                      nav && window->property("page") == QStringLiteral("applications"));
                press(*window, Qt::Key_Home);
                window->setProperty("page", QStringLiteral("typing"));
                input->setProperty("text", draft);
                sample->forceActiveFocus(Qt::TabFocusReason);
            } else if (run->frame == frames + 2) {
                const auto button = sample->mapRectToItem(typing, QRectF(0, 0, sample->width(), sample->height()));
                check("focus scroll reveals the practice action at minimum size", sample->hasActiveFocus()
                      && button.top() >= -1 && button.bottom() <= typing->height() + 1);
                press(*window, Qt::Key_Space);
                check("keyboard opens the confirmation at minimum size", dialog->property("visible").toBool());
            } else if (run->frame == frames + 3) {
                const auto image = window->grabWindow();
                check("window-only confirmation screenshot", dialog->property("visible").toBool()
                      && !image.isNull() && image.save(QDir(output).filePath(QStringLiteral("confirmation-minimum.png"))));
                press(*window, Qt::Key_Escape);
                check("Escape closes confirmation and preserves the draft",
                      !dialog->property("visible").toBool() && input->property("text") == draft);
            } else if (run->frame == frames + 4) {
                sample->forceActiveFocus(Qt::TabFocusReason);
                press(*window, Qt::Key_Space);
            } else {
                press(*window, Qt::Key_Backtab, Qt::ShiftModifier);
                press(*window, Qt::Key_Space);
                check("keyboard confirms and loads the replacement sample",
                      !dialog->property("visible").toBool()
                      && input->property("text") == typing->property("sample"));
            }
        } else if (run->frame == frames + 6) {
            window->setProperty("page", QStringLiteral("preferences"));
            const auto profile = Settings::configDirectory();
            QTemporaryDir blocked(profile + QStringLiteral("/blocked-XXXXXX"));
            QFile obstruction(blocked.filePath(QStringLiteral("schnellerTyp-e")));
            const bool ready = blocked.isValid() && obstruction.open(QIODevice::WriteOnly);
            check("prepare a blocked private settings directory", ready);
            if (ready) {
                obstruction.close();
                QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blocked.path());
                controller.setEnabled(false);
                controller.setCycleChord(QStringLiteral("none"));
                controller.setVnMethod(QStringLiteral("vni"));
                controller.setDeSharpS(false);
                QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile);
                check("pause takes effect even if saving fails", controller.unsavedPreferences()
                      && !controller.enabled() && Settings{}.enabled() && !controller.hookRunning());
            }
        } else if (run->frame == frames + 7) {
            auto* warning = window->findChild<QQuickItem*>(QStringLiteral("sessionSaveWarning"));
            auto* retry = window->findChild<QQuickItem*>(QStringLiteral("retrySessionSave"));
            check("session save error has a keyboard-accessible retry", warning && warning->isVisible()
                  && retry && retry->isVisible() && retry->property("activeFocusOnTab").toBool());
            check("minimum-window save failure screenshot",
                  window->grabWindow().save(QDir(output).filePath(QStringLiteral("save-error-minimum.png"))));
            if (retry) {
                retry->forceActiveFocus(Qt::TabFocusReason);
                press(*window, Qt::Key_Space);
            }
            Settings saved;
            check("keyboard retry confirms only the edited settings and clears the warning",
                  !controller.unsavedPreferences() && warning && !warning->isVisible()
                  && !saved.enabled() && saved.cycleChord() == QStringLiteral("none")
                  && saved.engineOptions(QStringLiteral("vi"))["method"] == "vni"
                  && saved.engineOptions(QStringLiteral("vi"))["spellCheck"] == "invalid"
                  && saved.engineOptions(QStringLiteral("de"))["sharpS"] == "false");
            // Exercise the dependent switches only after checking that Retry
            // preserved the untouched invalid spelling option.
            auto* preferences = window->findChild<QQuickItem*>(QStringLiteral("preferencesPage"));
            if (preferences) {
                window->setProperty("page", QStringLiteral("preferences"));
                preferences->setProperty("section", QStringLiteral("languages"));
                preferences->setProperty("language", QStringLiteral("vi"));
                controller.setVnSpellCheck(false);
            }
        } else if (run->frame <= frames + 11) {
            const bool vietnamese = run->frame <= frames + 9;
            auto* preferences = window->findChild<QQuickItem*>(QStringLiteral("preferencesPage"));
            auto* option = window->findChild<QQuickItem*>(vietnamese ? QStringLiteral("restoreVietnameseWords")
                                                                      : QStringLiteral("capitalSharpS"));
            auto* view = preferences ? preferences->property("contentItem").value<QQuickItem*>() : nullptr;
            check("dependent preference and viewport exist", option && view);
            if (option && view && (run->frame == frames + 8 || run->frame == frames + 10)) {
                const auto bottom = view->property("contentHeight").toReal() - view->height();
                view->setProperty("contentY", std::max(qreal(0), bottom));
            } else if (option && view) {
                const auto required = vietnamese ? QStringLiteral("Spelling check") : QStringLiteral("Sharp S");
                check("disabled preference explains its dependency and retains contrast",
                      readableDisabledLabel(option, window->color())
                      && option->property("text").toString().contains(required));
                check("disabled preference fits the minimum viewport",
                      option->isVisible() && view->boundingRect().contains(option->mapRectToItem(view, option->boundingRect())));
                const auto file = vietnamese ? QStringLiteral("disabled-vi-minimum.png")
                                             : QStringLiteral("disabled-de-minimum.png");
                check("disabled preference screenshot", window->grabWindow().save(QDir(output).filePath(file)));
                if (vietnamese)
                    controller.setVnSpellCheck(true);
                else
                    controller.setDeSharpS(true);
                check("enabling the prerequisite restores the option", option->isEnabled());
                if (vietnamese)
                    preferences->setProperty("language", QStringLiteral("de"));
                else
                    controller.setDeSharpS(false);
            }
        } else {
            check("second isolated launch revealed the primary window",
                  run->revealRequests == run->revealsBeforeSecondLaunch + 1);
            auto* pending = window->findChild<QQuickItem*>(QStringLiteral("literalWordEntry"));
            auto* dialog = window->findChild<QObject*>(QStringLiteral("discardOnQuit"));
            auto* footerQuit = window->findChild<QQuickItem*>(QStringLiteral("quitButton"));
            const bool confirmExit = QCoreApplication::arguments().contains(QStringLiteral("--smoke-dark"));
            check("quit controls loaded", pending && dialog && footerQuit);
            if (pending && dialog && footerQuit) {
                const auto unfinished = [&] { return pending->property("text") == QStringLiteral("unfinished"); };
                const auto prompting = [&] { return dialog->property("visible").toBool(); };
                check("second launch and section changes preserve pending input", unfinished());
                check("no-tray close keeps unfinished text visible for a decision",
                      !window->close() && window->isVisible() && prompting());
                press(*window, Qt::Key_Escape);
                check("Escape preserves the pending word", !prompting() && unfinished());
                footerQuit->forceActiveFocus(Qt::TabFocusReason);
                press(*window, Qt::Key_Space);
                check("footer Quit prompts before losing pending input", prompting());
                press(*window, Qt::Key_Space);
                check("Cancel is the default action", !prompting() && unfinished());
                controller.setTrayAvailable(true);
                check("hide preserves pending input without a prompt",
                      window->close() && !window->isVisible() && !prompting() && unfinished());
                TrayController tray(controller);
                if (auto* quit = tray.menu().findChild<QAction*>(QStringLiteral("trayQuit")))
                    quit->trigger();
                check("tray Quit reveals the confirmation", window->isVisible() && prompting() && unfinished());
                controller.setTrayAvailable(false);
                if (!confirmExit) {
                    press(*window, Qt::Key_Escape);
                    pending->setProperty("text", QString());
                }
            }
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
            else if (confirmExit) {
                press(*window, Qt::Key_Backtab, Qt::ShiftModifier);
                press(*window, Qt::Key_Space);  // Discard and quit before the watchdog.
            } else if (qEnvironmentVariableIntValue("SCHNELLERTYPE_SMOKE_SYSTEM_COLORS") == 1) {
                TrayController tray(controller);
                if (auto* quit = tray.menu().findChild<QAction*>(QStringLiteral("trayQuit")))
                    quit->trigger();  // The real Quit action must exit before the watchdog.
                else
                    QCoreApplication::exit(1);
            } else
                window->close();  // A no-tray close must exit before the watchdog.
        }
        ++run->frame;
    });
    timer->start();
    QTimer::singleShot(15000, &controller, [] { QCoreApplication::exit(3); });
}
} // namespace st::smoke
