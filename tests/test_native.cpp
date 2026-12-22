// SPDX-License-Identifier: MIT
#include "app/NativeEngine.hpp"
#include "app/Settings.hpp"
#include "core/CompositionSession.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <cstdio>

namespace {
int refusedWrites = 0;
int writeAttempts = 0;

bool readProfile(QIODevice& file, QSettings::SettingsMap& values)
{
    const auto data = QJsonDocument::fromJson(file.readAll());
    if (!data.isObject())
        return false;
    values = data.toVariant().toMap();
    return true;
}

bool writeProfile(QIODevice& file, const QSettings::SettingsMap& values)
{
    ++writeAttempts;
    if (refusedWrites > 0) {
        --refusedWrites;
        return false;
    }
    const auto data = QJsonDocument::fromVariant(values).toJson();
    return file.write(data) == data.size();
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QTemporaryDir temporary(QDir::currentPath() + QStringLiteral("/native-settings-XXXXXX"));
    if (!temporary.isValid())
        return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temporary.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, temporary.path());
    QSettings isolation(QSettings::defaultFormat(), QSettings::UserScope,
                        QStringLiteral("schnellerTyp-e"), QStringLiteral("schnellerTyp-e"));
    if (!isolation.fileName().startsWith(temporary.path())) {
        std::printf("Refusing to run outside the temporary settings profile\n");
        return 1;
    }

    int failures = 0;
    int checks = 0;
    const auto check = [&](const char* name, bool condition) {
        ++checks;
        if (!condition) {
            std::printf("FAIL %s\n", name);
            ++failures;
        }
    };
    st::Settings settings;
    check("empty settings qualify for the first-launch guide", settings.isNewProfile());
    auto engine = st::loadNativeEngine();
    check("new-install defaults to Automatic", engine && engine->id() == "auto");

    settings.setEnabled(false);
    settings.sync();
    check("existing profiles retain tray startup", !st::Settings{}.isNewProfile());
    check("disabled native input passes through", !st::loadNativeEngine());

    settings.setEnabled(true);
    settings.setEngineOptions(QStringLiteral("auto"), {{"literalWords", "hoom"}});
    settings.sync();
    st::CompositionSession session(st::loadNativeEngine());
    for (const auto c : U"hoom")
        if (c != 0)
            (void)session.processKey(st::KeyEvent::character_(c));
    check("personal literal preference shared", session.finish().text == U"hoom");

    settings.setLanguageId(QStringLiteral("vi"));
    settings.setEngineOptions(QStringLiteral("vi"), {{"method", "vni"}});
    settings.sync();
    engine = st::loadNativeEngine();
    check("explicit saved mode preserved", engine && engine->id() == "vi");
    st::CompositionSession vni(std::move(engine));
    for (const auto c : U"to6i")
        if (c != 0)
            (void)vni.processKey(st::KeyEvent::character_(c));
    check("Vietnamese options shared", vni.finish().text == U"tôi");

    settings.setLanguageId(QStringLiteral("missing"));
    settings.sync();
    check("unsupported profile passes through literally", !st::loadNativeEngine());
    check("app preference saves", settings.setApplicationModes({{"editor", "literal"}, {"chat", "de"}}));
    settings.sync();
    check("literal app bypasses unsupported global profile", !st::loadNativeEngine("editor"));
    check("built-in app override works with unsupported global profile", st::loadNativeEngine("chat")->id() == "de");
    check("unknown app does not silently choose Automatic", !st::loadNativeEngine("other"));
    check("invalid app mode rejected", !settings.setApplicationModes({{"editor", "custom"}}));
    check("invalid app ID rejected", !settings.setApplicationModes({{"bad name", "auto"}}));
    check("rejected map preserves preferences", settings.applicationModes().at("editor") == "literal");
    const auto priorRules = settings.applicationModes();
    bool invalidRejected = true;
    for (int byte = 0; byte <= 255; ++byte) {
        // An isolated non-ASCII byte between ASCII characters is invalid UTF-8.
        if (byte > 32 && byte < 127 && byte != '=' && byte != ';')
            continue;
        const auto id = std::string("client") + static_cast<char>(byte) + "suffix";
        if (settings.setApplicationModes({{id, "de"}}))
            invalidRejected = false;
    }
    check("invalid bytes and delimiters cannot alter saved application IDs",
          invalidRejected && settings.applicationModes() == priorRules);
    // With '=de' and '; ' each row occupies 512 bytes. The final row has
    // no delimiter, so two extra ASCII bytes bring the list to 64 KiB.
    st::EngineOptions limit;
    const auto prefix = QString(168, QChar(0x6e2c)).toStdString();
    for (int i = 100; i < 228; ++i)
        limit.emplace(prefix + std::to_string(i) + (i == 100 ? "ab" : ""), "de");
    check("128 Unicode application rules fit exactly at the native byte limit",
          settings.setApplicationModes(limit));
    settings.sync();
    check("Unicode application rule IDs roundtrip byte for byte", st::Settings{}.applicationModes() == limit);
    auto oversized = limit;
    oversized.erase(oversized.begin());
    oversized.emplace(prefix + "100abc", "de");
    check("an extra byte cannot create a rule set that the native adapter cannot reload",
          !settings.setApplicationModes(oversized) && settings.applicationModes() == limit);
    check("restore the private rule fixture", settings.setApplicationModes(priorRules));
    settings.setLanguageId(QStringLiteral("auto"));
    settings.setEngineOptions(QStringLiteral("auto"), {{"literalWords", ""}});
    check("literal word saves", settings.addLiteralWord(QStringLiteral("hoom")));
    check("case-insensitive learning is idempotent", settings.addLiteralWord(QStringLiteral("HOOM"))
          && settings.engineOptions(QStringLiteral("auto")).at("literalWords") == "hoom");
    check("phrases and addresses cannot be learned", !settings.addLiteralWord(QStringLiteral("two words"))
          && !settings.addLiteralWord(QStringLiteral("test@example.com")));
    st::CompositionSession learned(st::loadNativeEngine());
    for (const auto c : U"hoom") if (c) (void)learned.processKey(st::KeyEvent::character_(c));
    check("learned word is literal after reload", learned.finish().text == U"hoom");

    settings.setLanguageId(QStringLiteral("fr"));
    settings.setEngineOptions(QStringLiteral("fr"), {{"composePrefix", "~"}, {"restoreAccents", "false"}});
    check("standalone app overrides save",
          settings.setApplicationModes({{"french-editor", "fr"}, {"spanish-chat", "es"}, {"raw", "literal"}}));
    settings.sync();
    engine = st::loadNativeEngine();
    check("native global French uses shared compose settings", engine && engine->id() == "fr"
          && engine->options().at("composePrefix") == "~"
          && engine->options().at("restoreAccents") == "false");
    engine = st::loadNativeEngine("spanish-chat");
    check("native Spanish app override keeps its own defaults", engine && engine->id() == "es"
          && engine->options().at("composePrefix") == "`"
          && engine->options().at("restoreAccents") == "true");
    settings.setLanguageId(QStringLiteral("es"));
    settings.sync();
    engine = st::loadNativeEngine();
    check("native Spanish saved mode is independently selectable", engine && engine->id() == "es");
    engine = st::loadNativeEngine("french-editor");
    check("native French app override takes precedence", engine && engine->id() == "fr"
          && engine->options().at("composePrefix") == "~");
    check("native literal override bypasses standalone modes", !st::loadNativeEngine("raw"));

    settings.setLanguageId(QStringLiteral("auto-de-en"));
    settings.setEngineOptions(QStringLiteral("de"), {{"sharpS", "false"}});
    check("English + German is a valid native per-app selection",
          settings.setApplicationModes({{"german-editor", "auto-de-en"}, {"raw", "literal"}}));
    settings.sync();
    engine = st::loadNativeEngine();
    check("native English + German reloads with its saved identity",
          engine && engine->id() == "auto-de-en" && engine->badge() == "DE+EN");
    const auto germanOptions = engine ? engine->options() : st::EngineOptions{};
    check("native English + German uses shared literals and German options without Vietnamese settings",
          germanOptions.contains("sharpS") && germanOptions.at("sharpS") == "false"
          && germanOptions.contains("literalWords") && germanOptions.at("literalWords") == "hoom"
          && !germanOptions.contains("method"));

    settings.setLanguageId(QStringLiteral("auto-vi-en"));
    settings.sync();
    engine = st::loadNativeEngine("german-editor");
    check("native English + German exact app override wins over global Vietnamese + English",
          engine && engine->id() == "auto-de-en");
    engine = st::loadNativeEngine("legacy-editor");
    const auto vietnameseOptions = engine ? engine->options() : st::EngineOptions{};
    check("native Vietnamese + English still reloads its VNI setting without German options",
          engine && engine->id() == "auto-vi-en" && vietnameseOptions.contains("method")
          && vietnameseOptions.at("method") == "vni" && !vietnameseOptions.contains("sharpS"));

    settings.setLanguageId(QStringLiteral("auto-fr-en"));
    check("native English + French app preference saves",
          settings.setApplicationModes({{"french-editor", "auto-fr-en"}, {"manual-french", "fr"}}));
    settings.sync();
    engine = st::loadNativeEngine();
    check("native English + French reloads only Automatic options",
          engine && engine->id() == "auto-fr-en" && engine->badge() == "FR+EN"
          && engine->options() == settings.engineOptions(QStringLiteral("auto")));
    settings.setLanguageId(QStringLiteral("auto-de-en"));
    settings.sync();
    engine = st::loadNativeEngine("french-editor");
    check("native English + French app override wins over the global mode",
          engine && engine->id() == "auto-fr-en");
    engine = st::loadNativeEngine("manual-french");
    check("native standalone French retains its own settings",
          engine && engine->id() == "fr" && engine->options().at("restoreAccents") == "false"
          && engine->options().at("composePrefix") == "~");

    settings.setLanguageId(QStringLiteral("auto-es-en"));
    settings.setEngineOptions(QStringLiteral("es"), {{"composePrefix", "~"}, {"restoreAccents", "false"}});
    check("native English + Spanish app preference saves",
          settings.setApplicationModes({{"spanish-editor", "auto-es-en"}, {"manual-spanish", "es"}}));
    settings.sync();
    engine = st::loadNativeEngine();
    check("native English + Spanish reloads with shared Automatic options",
          engine && engine->id() == "auto-es-en" && engine->badge() == "ES+EN"
          && engine->options() == settings.engineOptions(QStringLiteral("auto")));
    settings.setLanguageId(QStringLiteral("auto-fr-en"));
    settings.sync();
    engine = st::loadNativeEngine("spanish-editor");
    check("native English + Spanish app override wins over the global mode",
          engine && engine->id() == "auto-es-en");
    engine = st::loadNativeEngine("manual-spanish");
    check("native standalone Spanish retains its independent preferences",
          engine && engine->id() == "es" && engine->options().at("restoreAccents") == "false"
          && engine->options().at("composePrefix") == "~");

    settings.setLanguageId(QStringLiteral("auto-european"));
    check("native combined mode per-app IDs are valid without migration",
          settings.setApplicationModes({{"european-editor", "auto-european"}, {"all-five-editor", "auto-multilingual"}}));
    settings.sync();
    engine = st::loadNativeEngine();
    check("native European mode reloads with German options and no Vietnamese settings",
          engine && engine->id() == "auto-european" && engine->badge() == "EU"
          && engine->options().at("sharpS") == "false" && !engine->options().contains("method"));
    engine = st::loadNativeEngine("all-five-editor");
    check("explicit experimental app override reloads with Vietnamese and German settings",
          engine && engine->id() == "auto-multilingual" && engine->badge() == "MULTI"
          && engine->options().at("method") == "vni" && engine->options().at("sharpS") == "false");
    settings.setLanguageId(QStringLiteral("auto-multilingual"));
    settings.sync();
    engine = st::loadNativeEngine();
    check("explicit experimental global selection reloads without changing its ID",
          engine && engine->id() == "auto-multilingual"
          && st::Settings().languageId() == QStringLiteral("auto-multilingual"));
    engine = st::loadNativeEngine("european-editor");
    check("European per-app override wins over the experimental global selection",
          engine && engine->id() == "auto-european");

    check("transactional engine preferences save",
          settings.saveEngineOptions(QStringLiteral("fr"), {{"restoreAccents", "true"}})
          && st::Settings{}.engineOptions(QStringLiteral("fr")).at("restoreAccents") == "true"
          && settings.engineOptions(QStringLiteral("fr")).at("composePrefix") == "~");
    QTemporaryDir blocked(temporary.path() + QStringLiteral("/blocked-XXXXXX"));
    QFile obstruction(blocked.filePath(QStringLiteral("schnellerTyp-e")));
    const bool ready = blocked.isValid() && obstruction.open(QIODevice::WriteOnly);
    check("prepare an isolated blocked settings path", ready);
    if (ready) {
        obstruction.close();
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blocked.path());
        QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, blocked.path());
        st::Settings unavailable;
        unavailable.stageEnabled(false);
        unavailable.stageLanguageId(QStringLiteral("fr"));
        unavailable.stageCycleChord(QStringLiteral("none"));
        unavailable.stageEngineOption(QStringLiteral("vi"), QStringLiteral("method"), QStringLiteral("vni"));
        check("blocked immediate preferences stay out of the saved profile",
              !unavailable.saveSessionChanges() && unavailable.enabled()
              && unavailable.languageId() == QStringLiteral("auto")
              && unavailable.cycleChord() == QStringLiteral("ctrl+shift")
              && unavailable.engineOptions(QStringLiteral("vi")).empty());
        check("engine preferences report a blocked write and retain old values",
              !unavailable.saveEngineOptions(QStringLiteral("fr"), {{"restoreAccents", "false"}})
              && unavailable.engineOptions(QStringLiteral("fr")).empty());
        check("appearance reports a blocked write and retains System",
              !unavailable.setAppearance(QStringLiteral("retro-dark"))
              && unavailable.appearance() == QStringLiteral("system"));
        const QVariantMap rules{{QStringLiteral("scratch-editor.exe"), QStringLiteral("literal")}};
        check("application rules reject a blocked write without exposing the draft",
              !unavailable.saveWindowsApplicationRules(rules) && unavailable.windowsApplicationRules().isEmpty());
        check("remove the private settings obstruction", obstruction.remove());
        unavailable.stageLanguageId(QStringLiteral("es"));
        check("retry saves only the latest changes after repair",
              unavailable.saveSessionChanges() && !st::Settings{}.enabled()
              && st::Settings{}.languageId() == QStringLiteral("es")
              && st::Settings{}.cycleChord() == QStringLiteral("none")
              && st::Settings{}.engineOptions(QStringLiteral("vi")) == st::EngineOptions{{"method", "vni"}});
        st::Settings other;
        other.setLanguageId(QStringLiteral("de"));
        other.sync();
        check("successful retry clears previously pending values",
              unavailable.saveSessionChanges() && st::Settings{}.languageId() == QStringLiteral("de"));
        check("appearance can be retried on the same settings object",
              unavailable.setAppearance(QStringLiteral("retro-dark"))
              && st::Settings{}.appearance() == QStringLiteral("retro-dark"));
        check("engine preferences can be retried on the same settings object",
              unavailable.saveEngineOptions(QStringLiteral("fr"), {{"restoreAccents", "false"}, {"composePrefix", "~"}})
              && st::Settings{}.engineOptions(QStringLiteral("fr")) == st::EngineOptions{
                  {"restoreAccents", "false"}, {"composePrefix", "~"}});
        check("application rules can be retried on the same settings object",
              unavailable.saveWindowsApplicationRules(rules) && st::Settings{}.windowsApplicationRules() == rules);
    }

    QTemporaryDir malformed(temporary.path() + QStringLiteral("/malformed-XXXXXX"));
    if (malformed.isValid()) {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, malformed.path());
        QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, malformed.path());
        QSettings profile(QSettings::IniFormat, QSettings::UserScope,
                          QStringLiteral("schnellerTyp-e"), QStringLiteral("schnellerTyp-e"));
        QFile file(profile.fileName());
        const QByteArray broken = "[presentation]\nappearance=retro-light\nbad entry\n";
        const bool prepared = QDir().mkpath(QFileInfo(file).absolutePath()) && file.open(QIODevice::WriteOnly)
            && file.write(broken) == broken.size() && file.flush();
        file.close();
        check("prepare isolated malformed settings", prepared);
        check("checked save preserves a malformed settings file",
              prepared && !st::Settings{}.setAppearance(QStringLiteral("retro-dark"))
              && file.open(QIODevice::ReadOnly) && file.readAll() == broken);
    } else {
        check("prepare isolated malformed settings", false);
    }

    // Fail an actual atomic QSettings write after a successful preflight.
    // Read the file directly as a separate check on the process-wide cache.
    const auto format = QSettings::registerFormat(QStringLiteral("testprefs"), readProfile, writeProfile);
    if (format == QSettings::InvalidFormat)
        return 1;
    QSettings::setPath(format, QSettings::UserScope, temporary.path());
    QSettings::setPath(format, QSettings::SystemScope, temporary.path());
    QSettings::setDefaultFormat(format);
    QSettings profile(format, QSettings::UserScope, QStringLiteral("schnellerTyp-e"), QStringLiteral("schnellerTyp-e"));
    if (!profile.fileName().startsWith(temporary.path()))
        return 1;
    const auto persisted = [&](bool enabled) {
        QFile file(profile.fileName());
        QSettings::SettingsMap values;
        return file.open(QIODevice::ReadOnly) && readProfile(file, values)
            && values.value(QStringLiteral("app/enabled")) == QVariant(enabled)
            && values.value(QStringLiteral("app/language")) == QStringLiteral("es");
    };
    st::Settings sessionSettings;
    sessionSettings.setEnabled(false);
    sessionSettings.setLanguageId(QStringLiteral("es"));
    sessionSettings.sync();
    check("prepare isolated preference fixture on disk", persisted(false));
    writeAttempts = 0;
    refusedWrites = 1;
    sessionSettings.stageEnabled(true);
    check("one transient write error recovers the complete preference change",
          sessionSettings.saveSessionChanges() && writeAttempts == 2 && sessionSettings.enabled() && persisted(true));
    writeAttempts = 0;
    refusedWrites = 100;
    sessionSettings.stageEnabled(false);
    check("persistent write errors leave the last confirmed state visible",
          !sessionSettings.saveSessionChanges() && writeAttempts > 0 && writeAttempts < 10
          && sessionSettings.enabled() && persisted(true));
    refusedWrites = 0;
    check("explicit retry after persistent failure keeps the pending change",
          sessionSettings.saveSessionChanges() && !sessionSettings.enabled() && persisted(false));
    std::printf("%d native settings checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
