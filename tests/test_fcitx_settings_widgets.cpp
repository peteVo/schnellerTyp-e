// SPDX-License-Identifier: MIT
#include "app/RetroPalette.hpp"
#include "app/Settings.hpp"
#include "app/TypingPreview.hpp"
#include "platform/fcitx5/SettingsClient.hpp"
#include "platform/fcitx5/SetupWindow.hpp"

#include <QAccessible>
#include <QApplication>
#include <QKeyEvent>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDBusConnection>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>

#include <cstdio>
#include <string_view>

namespace {

bool choose(QComboBox& combo, const QString& value)
{
    const auto index = combo.findData(value);
    if (index < 0)
        return false;
    combo.setCurrentIndex(index);
    return QMetaObject::invokeMethod(&combo, "activated", Qt::DirectConnection, Q_ARG(int, index));
}

bool answerPrompt(QPushButton& load, QMessageBox::StandardButton answer)
{
    bool prompted = false;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, &load, [&] {
        auto* prompt = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!prompt)
            return;
        prompted = prompt->defaultButton() == prompt->button(QMessageBox::Cancel)
            && prompt->button(answer);
        if (prompted)
            prompt->button(answer)->click();
        else
            prompt->reject();
    });
    timer.start(0);
    load.click();
    return prompted;
}

} // namespace

int main(int argc, char** argv)
{
    const bool expectUnavailable = argc == 2 && std::string_view(argv[1]) == "--unavailable";
    if (argc != 1 && !expectUnavailable)
        return 2;
    const auto output = QString::fromUtf8(qgetenv("SCHNELLERTYPE_TEST_OUTPUT"));
    const auto config = QString::fromUtf8(qgetenv("XDG_CONFIG_HOME"));
    const auto bus = qgetenv("DBUS_SESSION_BUS_ADDRESS");
    if (output.isEmpty() || config != QDir(output).filePath(QStringLiteral("config"))
        || !QDir(config + QStringLiteral("/fcitx5")).exists()
        || bus.isEmpty() || bus == qgetenv("SCHNELLERTYPE_ORIGINAL_BUS")
        || qgetenv("QT_QPA_PLATFORM") != "offscreen") {
        std::puts("Run the settings probe inside verify-linux-desktop.py's private session.");
        return 2;
    }

    QApplication app(argc, argv);
    if (QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) != config)
        return 2;
    const auto original = st::fcitx5::readTypingSettings();
    if (expectUnavailable && (QDBusConnection::sessionBus().isConnected() || original.error.isEmpty())) {
        std::puts("Expected an unavailable private D-Bus connection.");
        return 2;
    }
    if (!expectUnavailable && (!original.error.isEmpty() || original.currentSource != QStringLiteral("schnellerTyp-e"))) {
        std::puts("The private Fcitx addon is not selected.");
        return 2;
    }

    int total = 0;
    int failures = 0;
    const auto check = [&](const char* description, bool passed) {
        ++total;
        if (!passed)
            ++failures;
        std::printf("%s %s\n", passed ? "PASS" : "FAIL", description);
    };
    const auto read = [](const char* key) {
        return st::fcitx5::readTypingSettings().values.value(QString::fromLatin1(key)).toString();
    };

    auto window = st::fcitx5::makeSettingsWindow();
    window->show();
    QApplication::processEvents();
    auto* tabs = window->findChild<QTabWidget*>("settingsTabs");
    auto* source = window->findChild<QComboBox*>("inputSource");
    auto* switchSource = window->findChild<QPushButton*>("switchInputSource");
    auto* assistance = window->findChild<QCheckBox*>("typingAssistance");
    auto* mode = window->findChild<QComboBox*>("typingMode");
    auto* raw = window->findChild<QPlainTextEdit*>("practiceInput");
    auto* result = window->findChild<QPlainTextEdit*>("practiceResult");
    auto* load = window->findChild<QPushButton*>("loadPracticeSample");
    auto* limit = window->findChild<QLabel*>("practiceLimit");
    auto* literal = window->findChild<QPushButton*>("literalPracticeWord");
    auto* undo = window->findChild<QPushButton*>("undoPracticeEdit");
    auto* method = window->findChild<QComboBox*>("Method");
    auto* apply = window->findChild<QPushButton*>("applyPreferences");
    auto* reset = window->findChild<QPushButton*>("resetPreferencesDraft");
    auto* appearance = window->findChild<QComboBox*>("appearancePicker");
    auto* applications = window->findChild<QTableWidget*>("applicationRules");
    auto* add = window->findChild<QPushButton*>("addApplicationRule");
    auto* save = window->findChild<QPushButton*>("saveApplicationRules");
    auto* status = window->findChild<QLabel*>("settingsMessage");
    auto* service = window->findChild<QLabel*>("inputSourceStatus");
    auto* setupChecks = window->findChild<QTreeWidget*>("setupChecks");
    if (!tabs || !source || !switchSource || !assistance || !mode || !raw || !result || !method || !load || !limit
        || !literal || !undo || !apply || !reset || !appearance || !applications || !add || !save || !status
        || !service || !setupChecks) {
        std::puts("Expected controls are missing.");
        return 2;
    }

    window->resize(640, 560);
    window->activateWindow();
    QApplication::processEvents();
    raw->setFocus(Qt::TabFocusReason);
    auto* editor = QAccessible::queryAccessibleInterface(raw);
    check("compact practice exposes a named keyboard editor",
          editor && editor->role() == QAccessible::EditableText && editor->state().focusable
          && editor->text(QAccessible::Name) == QStringLiteral("Raw keys") && raw->hasFocus());
    QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
    QApplication::sendEvent(raw, &tab);
    check("Tab leaves the practice editor without inserting text",
          !raw->hasFocus() && window->focusWidget() && !raw->toPlainText().contains(QLatin1Char('\t')));

    if (expectUnavailable) {
        check("unavailable controller reports the connection error", service->text() == original.error);
        check("unavailable controller leaves source and assistance unconfirmed",
              source->count() == 0 && !switchSource->isEnabled() && !assistance->isEnabled() && !assistance->isChecked());
        check("unavailable controller prevents native settings writes",
              !mode->isEnabled() && !method->isEnabled() && !apply->isEnabled() && !add->isEnabled() && !save->isEnabled());
        raw->setPlainText(QStringLiteral("12345 "));
        check("private practice still runs when Fcitx is unavailable",
              result->isReadOnly() && result->toPlainText() == QStringLiteral("12345 "));
        const auto snapshot = window->grab();
        check("unavailable settings screenshot",
              !snapshot.isNull() && snapshot.save(QDir(output).filePath(QStringLiteral("settings-unavailable.png"))));
        std::printf("%d unavailable settings widget checks, %d failures\n", total, failures);
        return failures ? 1 : 0;
    }

    check("all native settings routes exist", tabs->count() == 4);
    for (int i = 0; i < tabs->count(); ++i)
        check("native tabs pair text with scalable line icons", !tabs->tabText(i).isEmpty()
              && tabs->tabIcon(i).availableSizes().contains(QSize(32, 32)));
    check("source and assistance are confirmed at startup",
          source->currentData().toString() == original.currentSource && assistance->isChecked());
    assistance->click();
    check("pause reaches real addon", read("Enabled").compare(QStringLiteral("False"), Qt::CaseInsensitive) == 0);
    assistance->click();
    check("resume reaches real addon", read("Enabled").compare(QStringLiteral("True"), Qt::CaseInsensitive) == 0);

    check("choose the plain keyboard source", choose(*source, QStringLiteral("keyboard-us")));
    switchSource->click();
    check("source switches to plain keyboard", st::fcitx5::readTypingSettings().currentSource == QStringLiteral("keyboard-us"));
    check("choose the native source again", choose(*source, original.currentSource));
    switchSource->click();
    check("source returns to the native addon", st::fcitx5::readTypingSettings().currentSource == original.currentSource);

    check("select French via the real mode control",
          choose(*mode, QStringLiteral("French")) && read("Mode") == QStringLiteral("French"));
    const auto frenchSample = raw->toPlainText();
    const auto french = QStringLiteral("Je suis etudiant");
    for (auto* action : {literal, undo}) {
        raw->setPlainText(french);
        const bool composed = result->toPlainText() == QStringLiteral("Je suis étudiant");
        action->click();
        check(action == literal ? "French Escape replays the raw word" : "French undo replays the raw word",
              composed && action->isVisible() && raw->toPlainText() == french && result->toPlainText() == french);
    }
    const auto prefix = QString(st::MaxTypingPreviewLength - 1, QLatin1Char('0'));
    const auto draft = prefix + QStringLiteral("😀\nétudiant");
    raw->setPlainText(draft);
    check("long Unicode draft stays intact with a bounded preview",
          raw->toPlainText() == draft && result->toPlainText() == prefix && limit->isVisible()
          && !literal->isEnabled() && !undo->isEnabled());
    check("cancelling example replacement keeps the draft",
          answerPrompt(*load, QMessageBox::Cancel) && raw->toPlainText() == draft);
    check("confirming replacement restores the selected example",
          answerPrompt(*load, QMessageBox::Yes) && !frenchSample.isEmpty()
          && raw->toPlainText() == frenchSample && !limit->isVisible());
    check("practice editors allow Tab traversal without capturing input",
          raw->tabChangesFocus() && result->tabChangesFocus() && !raw->testAttribute(Qt::WA_InputMethodEnabled));
    raw->setPlainText(QStringLiteral("Je suis etudiant "));
    check("native practice shows actual accented output",
          result->isReadOnly() && result->toPlainText() == QStringLiteral("Je suis étudiant "));

    tabs->setCurrentIndex(1);
    const auto initialMethod = read("Method");
    const auto alternate = initialMethod == QStringLiteral("VNI") ? QStringLiteral("Telex") : QStringLiteral("VNI");
    method->setCurrentText(alternate);
    check("method change remains staged", apply->isEnabled() && read("Method") == initialMethod);
    reset->click();
    check("reset draft reloads known values", method->currentText() == initialMethod && !apply->isEnabled());
    method->setCurrentText(alternate);
    apply->click();
    check("applying method verifies addon write", read("Method") == alternate && !apply->isEnabled());
    check("native light appearance sets the alternate surface",
          choose(*appearance, QStringLiteral("retro-light"))
          && window->palette().color(QPalette::AlternateBase) == QColor(st::retro::light.output));
    const auto lightIcon = tabs->tabIcon(1).pixmap(16, 16).toImage();
    check("native dark appearance persists independently",
          choose(*appearance, QStringLiteral("retro-dark"))
          && st::Settings{}.appearance() == QStringLiteral("retro-dark")
          && window->palette().color(QPalette::Window) == QColor("#242923")
          && read("Mode") == QStringLiteral("French"));
    const auto icon = tabs->tabIcon(1);
    check("native tab ink follows theme and selection", !lightIcon.isNull()
          && icon.pixmap(16, 16).toImage() != lightIcon
          && icon.pixmap(16, 16, QIcon::Normal, QIcon::On).toImage() != icon.pixmap(16, 16).toImage());

    tabs->setCurrentIndex(2);
    const int row = applications->rowCount();
    add->click();
    check("add opens a staged application row", applications->rowCount() == row + 1);
    if (applications->rowCount() == row + 1) {
        auto* picker = qobject_cast<QComboBox*>(applications->cellWidget(row, 1));
        auto* accessible = picker ? QAccessible::queryAccessibleInterface(picker) : nullptr;
        const auto longId = QStringLiteral("org.example.") + QString(244, QLatin1Char('x'));
        applications->item(row, 0)->setText(longId);
        QApplication::processEvents();
        check("application mode exposes the full ID even at minimum width",
              accessible && accessible->role() == QAccessible::ComboBox && accessible->state().focusable
              && accessible->text(QAccessible::Description).contains(longId)
              && window->width() == 640 && picker->width() <= applications->columnWidth(1));
        check("long application ID snapshot", window->grab().save(
              QDir(output).filePath(QStringLiteral("settings-long-id.png"))));
        applications->item(row, 0)->setText(QStringLiteral("invalid rule"));
        save->click();
        check("invalid rule is rejected before write", !status->text().isEmpty()
              && read("ApplicationModes") == original.values.value(QStringLiteral("ApplicationModes")).toString());
        applications->item(row, 0)->setText(QStringLiteral("org.example.Scratch"));
        check("editing the application ID updates the mode label", accessible
              && accessible->text(QAccessible::Description).contains(QStringLiteral("org.example.Scratch"))
              && !accessible->text(QAccessible::Description).contains(longId));
        save->click();
        check("exact application rule is confirmed by addon", read("ApplicationModes").contains(QStringLiteral("org.example.Scratch=literal")));
    }
    if (applications->rowCount() > row) {
        auto* item = applications->item(row, 0);
        applications->setCurrentItem(item);
        applications->editItem(item);
        QApplication::processEvents();
        auto* editor = qobject_cast<QLineEdit*>(applications->indexWidget(applications->currentIndex()));
        check("existing rule opens an inline editor", editor != nullptr);
        if (editor) {
            editor->setText(QStringLiteral("org.example.Pending"));
            QPushButton closeWindow;
            QObject::connect(&closeWindow, &QPushButton::clicked, window.get(), &QWidget::close);
            check("closing during inline editing offers Cancel",
                  answerPrompt(closeWindow, QMessageBox::Cancel) && window->isVisible());
            const auto* active = qobject_cast<QLineEdit*>(applications->indexWidget(applications->currentIndex()));
            check("Cancel preserves the draft without writing it",
                  (active ? active->text() : item->text()) == QStringLiteral("org.example.Pending")
                  && read("ApplicationModes").contains(QStringLiteral("org.example.Scratch=literal")));
        }
    }
    tabs->setCurrentIndex(3);
    window->resize(window->minimumSize());
    QApplication::processEvents();
    const auto snapshot = window->grab();
    check("compact settings window renders with the private addon",
          !snapshot.isNull() && snapshot.save(QDir(output).filePath(QStringLiteral("settings-confirmed.png"))));
    const auto alternateRow = setupChecks->visualItemRect(setupChecks->topLevelItem(1));
    const auto viewport = setupChecks->viewport()->grab();
    const auto pixels = viewport.toImage();
    const auto scale = viewport.devicePixelRatio();
    const QPoint sample(qRound((setupChecks->viewport()->width() - 8) * scale),
                        qRound(alternateRow.center().y() * scale));
    check("dark setup alternates rows with the theme surface",
          alternateRow.isValid() && pixels.rect().contains(sample)
          && window->palette().color(QPalette::AlternateBase) == QColor(st::retro::dark.output)
          && pixels.pixelColor(sample) == window->palette().color(QPalette::AlternateBase));

    auto* repair = window->findChild<QPushButton*>("repairSetup");
    auto* undoRepair = window->findChild<QPushButton*>("undoSetupRepair");
    const auto envFile = QDir(config).filePath(QStringLiteral("environment.d/20-schnellertype.conf"));
    const auto flags = QDir(config).filePath(QStringLiteral("chromium-flags.conf"));
    const auto absent = [&] { return !QFileInfo::exists(envFile) && !QFileInfo::exists(flags); };
    check("repair actions start in an empty private config", repair && undoRepair && !undoRepair->isEnabled() && absent());
    if (repair && undoRepair && absent()) {
        check("repair defaults to Cancel", answerPrompt(*repair, QMessageBox::Cancel) && absent());
        check("repair creates both private files", answerPrompt(*repair, QMessageBox::Yes)
              && QFileInfo::exists(envFile) && QFileInfo::exists(flags) && undoRepair->isEnabled());
        check("undo defaults to Cancel", answerPrompt(*undoRepair, QMessageBox::Cancel)
              && QFileInfo::exists(envFile) && QFileInfo::exists(flags));
        check("undo restores the empty private setup", answerPrompt(*undoRepair, QMessageBox::Yes)
              && absent() && !undoRepair->isEnabled() && read("Mode") == QStringLiteral("French"));
    }

    QVariantMap restore;
    for (const auto* key : {"Mode", "Enabled", "Method", "ApplicationModes"}) {
        const auto name = QString::fromLatin1(key);
        restore.insert(name, original.values.value(name));
    }
    check("scratch probe restores original private configuration", st::fcitx5::applyTypingSettings(restore).isEmpty());
    QSettings profile(QSettings::defaultFormat(), QSettings::UserScope,
                      QStringLiteral("schnellerTyp-e"), QStringLiteral("schnellerTyp-e"));
    if (!profile.fileName().startsWith(config + QLatin1Char('/')))
        return 2;
    const auto key = QStringLiteral("applications/modes");
    const auto priorRules = profile.value(key);
    const QVariantMap unsupported{{QStringLiteral("org.example.Legacy"), QStringLiteral("unknown")}};
    profile.setValue(key, unsupported);
    profile.sync();
    auto invalid = st::fcitx5::makeSettingsWindow();
    const auto* help = invalid->findChild<QLabel*>(QStringLiteral("applicationHelp"));
    const auto* insert = invalid->findChild<QPushButton*>(QStringLiteral("addApplicationRule"));
    const auto* applyRules = invalid->findChild<QPushButton*>(QStringLiteral("saveApplicationRules"));
    check("unreadable application rules remain protected with recovery guidance",
          help && !help->text().isEmpty() && insert && !insert->isEnabled() && applyRules && !applyRules->isEnabled()
          && profile.value(key).toMap() == unsupported);
    if (priorRules.isValid())
        profile.setValue(key, priorRules);
    else
        profile.remove(key);
    profile.sync();
    check("restore the private rule map after the malformed fixture",
          profile.status() == QSettings::NoError && profile.value(key) == priorRules);
    std::printf("%d settings widget checks, %d failures\n", total, failures);
    return failures ? 1 : 0;
}
