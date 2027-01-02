// SPDX-License-Identifier: MIT
#include <fcitx/instance.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputmethodengine.h>

#include <fcitx/inputcontext.h>
#include <fcitx/focusgroup.h>
#include <fcitx/inputmethodentry.h>
#include <fcitx/inputpanel.h>
#include <fcitx/action.h>
#include <fcitx/statusarea.h>
#include <fcitx/userinterfacemanager.h>

#include "app/Settings.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

#include <cstdio>
#include <algorithm>
#include <functional>
#include <string>
#include <utility>

// An in-memory client exercises real Fcitx callbacks without connecting to a
// display, owning the session bus, or sending keys to desktop applications.
class Client final : public fcitx::InputContext {
public:
    explicit Client(fcitx::InputContextManager &manager, const std::string& program = {}) : InputContext(manager, program)
    {
        setCapabilityFlags(fcitx::CapabilityFlag::Preedit);
        created();
    }
    ~Client() override { destroy(); }
    const char *frontend() const override { return "schnellertype-test"; }

    std::string committed;
    std::string preedit;
    int cursor = 0;
    bool commitHadPreedit = false;
    bool moveOnInsert = false;
    bool sensitiveOnClear = false;
    std::function<void()> onClear;
    std::function<void()> onInsert;
    std::string lastCommit;

private:
    void commitStringImpl(const std::string &text) override
    {
        commitHadPreedit = !preedit.empty();
        lastCommit = text;
        committed += text;
        // Model a widget advancing focus inside its changed callback.
        // A client that owns focus-out commits also inserts any preedit
        // still visible at that moment.
        if (moveOnInsert && capabilityFlags().test(fcitx::CapabilityFlag::ClientUnfocusCommit))
            committed += preedit;
        if (onInsert)
            std::exchange(onInsert, nullptr)();
    }
    void deleteSurroundingTextImpl(int, unsigned int) override {}
    void forwardKeyImpl(const fcitx::ForwardKeyEvent &) override {}
    void updatePreeditImpl() override
    {
        preedit = inputPanel().clientPreedit().toString();
        cursor = inputPanel().clientPreedit().cursor();
        if (preedit.empty() && sensitiveOnClear) {
            sensitiveOnClear = false;
            setCapabilityFlags(capabilityFlags() | fcitx::CapabilityFlag::Sensitive);
        }
        if (preedit.empty() && onClear)
            std::exchange(onClear, nullptr)();
    }
};

int main(int argc, char **argv)
{
    if (argc != 4)
        return 1;
    QTemporaryDir temporary(QDir::currentPath() + QStringLiteral("/fcitx5-test-XXXXXX"));
    if (!temporary.isValid())
        return 1;
    for (const auto *variable : {"XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME"})
        qputenv(variable, temporary.path().toUtf8());
    const auto data = temporary.path() + QStringLiteral("/data");
    QDir().mkpath(data + QStringLiteral("/fcitx5/addon"));
    QDir().mkpath(data + QStringLiteral("/fcitx5/inputmethod"));
    if (!QFile::copy(QString::fromLocal8Bit(argv[1]), data + QStringLiteral("/fcitx5/addon/schnellerTyp-e-fcitx5.conf"))
        || !QFile::copy(QString::fromLocal8Bit(argv[2]), data + QStringLiteral("/fcitx5/inputmethod/schnellerTyp-e.conf")))
        return 1;
    qputenv("XDG_DATA_DIRS", data.toUtf8() + ":/usr/local/share:/usr/share");
    qputenv("FCITX_ADDON_DIRS", argv[3]);
    QCoreApplication app(argc, argv);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temporary.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, temporary.path());
    QSettings isolation(QSettings::IniFormat, QSettings::UserScope,
                        QStringLiteral("schnellerTyp-e"), QStringLiteral("schnellerTyp-e"));
    if (!isolation.fileName().startsWith(temporary.path()))
        return 1;

    char program[] = "schnellertype-fcitx5-test";
    char disable[] = "--disable=all";
    char enable[] = "--enable=schnellerTyp-e-fcitx5";
    char *arguments[] = {program, disable, enable, nullptr};
    fcitx::Instance instance(3, arguments);
    instance.addonManager().registerDefaultLoader(nullptr);
    instance.initialize();
    auto *loaded = dynamic_cast<fcitx::InputMethodEngine *>(
        instance.addonManager().addon("schnellerTyp-e-fcitx5", true));
    if (!loaded) {
        std::puts("FAIL loading the built shared addon through Fcitx");
        return 1;
    }
    auto &engine = *loaded;
    const fcitx::InputMethodEntry entry("schnellerTyp-e", "schnellerTyp-e", "en",
                                       "schnellerTyp-e-fcitx5");
    fcitx::FocusGroup group("test", instance.inputContextManager());
    Client client(instance.inputContextManager());
    Client other(instance.inputContextManager());
    client.setFocusGroup(&group);
    other.setFocusGroup(&group);
    const auto activate = [&](Client &target) {
        fcitx::InputContextEvent event(&target, fcitx::EventType::InputContextFocusIn);
        engine.activate(entry, event);
    };
    const auto reset = [&](Client &target) {
        fcitx::InputContextEvent event(&target, fcitx::EventType::InputContextReset);
        engine.reset(entry, event);
        target.committed.clear();
        target.lastCommit.clear();
    };
    const auto key = [&](Client &target, const fcitx::Key &value, bool release = false) {
        fcitx::KeyEvent event(&target, value, release);
        engine.keyEvent(entry, event);
        return event.accepted();
    };
    const auto type = [&](Client &target, const std::string &text) {
        for (unsigned char c : text)
            key(target, fcitx::Key(static_cast<fcitx::KeySym>(c)));
    };
    int checks = 0;
    int failures = 0;
    const auto check = [&](const char *name, bool condition) {
        ++checks;
        if (!condition) {
            std::printf("FAIL %s\n", name);
            ++failures;
        }
    };

    activate(client);
    type(client, "hoom");
    check("Vietnamese is held in preedit", client.preedit == "hôm" && client.committed.empty());
    check("cursor follows UTF-8 preedit", client.cursor == static_cast<int>(client.preedit.size()));
    check("key release passes through", !key(client, fcitx::Key(FcitxKey_m), true)
          && client.preedit == "hôm");
    check("Space is consumed", key(client, fcitx::Key(FcitxKey_space)));
    check("commit precedes preedit clearing", client.commitHadPreedit);
    check("Space commits and clears preedit", client.committed == "hôm " && client.preedit.empty());
    client.setCapabilityFlags(fcitx::CapabilityFlags(fcitx::CapabilityFlag::Preedit)
                              | fcitx::CapabilityFlag::ClientUnfocusCommit);
    client.moveOnInsert = true;
    for (const bool blocked : {false, true}) {
        reset(client);
        type(client, "hoom");
        check("client retains preedit until explicit commit", client.preedit == "hôm"
              && client.inputPanel().clientPreedit().toStringForCommit() == "hôm");
        if (blocked) {
            fcitx::InputContextEventBlocker blocker(&client);
            key(client, fcitx::Key(FcitxKey_space));
            check("blocked client has not received the commit", client.committed.empty());
        } else {
            key(client, fcitx::Key(FcitxKey_space));
        }
        check("focus inside insertion cannot duplicate the word", !client.commitHadPreedit
              && client.committed == "hôm " && client.preedit.empty());
    }
    reset(client);
    type(client, "tooi");
    check("client-side focus Tab stays unhandled", !key(client, fcitx::Key(FcitxKey_Tab)));
    check("client-side focus Tab commits once", client.committed == "tôi" && client.preedit.empty());
    reset(client);
    type(client, "hoom");
    client.onClear = [&] {
        fcitx::InputContextEvent event(&client, fcitx::EventType::InputContextReset);
        engine.reset(entry, event);
        type(client, "tooi");
    };
    check("reset during clear consumes the old boundary", key(client, fcitx::Key(FcitxKey_space)));
    check("reset during clear cancels stale insertion", !client.onClear && client.committed.empty()
          && client.preedit == "tôi");
    key(client, fcitx::Key(FcitxKey_space));
    check("replacement preedit commits once", client.committed == "tôi " && client.preedit.empty());
    reset(client);
    type(client, "hoom");
    client.onInsert = [&] {
        fcitx::InputContextEvent event(&client, fcitx::EventType::InputContextFocusOut);
        engine.deactivate(entry, event);
    };
    check("deactivation inside insertion consumes the boundary", key(client, fcitx::Key(FcitxKey_space)));
    check("deactivation leaves the client inactive", !client.onInsert && client.committed == "hôm "
          && client.preedit.empty() && !key(client, fcitx::Key(FcitxKey_a)));
    activate(client);
    reset(client);
    type(client, "hoom");
    client.onInsert = [&] {
        check("retiring session ignores keys", !key(client, fcitx::Key(FcitxKey_a)));
        activate(client);
        type(client, "tooi");
    };
    {
        fcitx::InputContextEvent event(&client, fcitx::EventType::InputContextFocusOut);
        engine.deactivate(entry, event);
    }
    check("reactivation inside final commit keeps its preedit", !client.onInsert && client.committed == "hôm"
          && client.preedit == "tôi");
    check("reactivated session still accepts input", key(client, fcitx::Key(FcitxKey_space))
          && client.committed == "hômtôi " && client.preedit.empty());
    reset(client);
    type(client, "hoom");
    client.sensitiveOnClear = true;
    key(client, fcitx::Key(FcitxKey_space));
    check("sensitive transition during preedit removal blocks insertion",
          client.capabilityFlags().test(fcitx::CapabilityFlag::Sensitive)
          && client.preedit.empty() && client.committed.empty());
    client.moveOnInsert = false;
    client.setCapabilityFlags(fcitx::CapabilityFlag::Preedit);
    reset(client);
    type(client, "hoom");
    client.onInsert = [&] { type(client, "tooi"); };
    key(client, fcitx::Key(FcitxKey_space));
    check("server-owned insertion preserves newer preedit", !client.onInsert && client.committed == "hôm "
          && client.preedit == "tôi");
    key(client, fcitx::Key(FcitxKey_space));
    check("new server-owned word commits once", client.committed == "hôm tôi " && client.preedit.empty());
    reset(client);
    type(client, "tooi ddeens Berlin und moechte coffee ");
    check("mixed-language sentence", client.committed == "tôi đến Berlin und möchte coffee ");
    reset(client);
    type(client, "nuawx ");
    check("delayed Telex marks", client.committed == "nữa ");
    reset(client);
    type(client, "ww ");
    check("literal undo", client.committed == "w ");
    reset(client);
    type(client, "hoom");
    check("Escape is consumed", key(client, fcitx::Key(FcitxKey_Escape)));
    key(client, fcitx::Key(FcitxKey_space));
    check("Escape restores literal input", client.committed == "hoom ");
    reset(client);
    type(client, "hoom");
    key(client, fcitx::Key(FcitxKey_BackSpace));
    check("Backspace edits composition", client.preedit == "hô");
    reset(client);
    check("empty Backspace passes through", !key(client, fcitx::Key(FcitxKey_BackSpace)));
    for (const auto sym : {FcitxKey_Return, FcitxKey_Tab, FcitxKey_Up, FcitxKey_Page_Down}) {
        reset(client);
        type(client, "hoom");
        check("boundary passes through", !key(client, fcitx::Key(sym)));
        check("boundary commits once", client.committed == "hôm" && client.preedit.empty());
    }
    reset(client);
    type(client, "hoom");
    check("shortcut passes through", !key(client, fcitx::Key(FcitxKey_c, fcitx::KeyState::Ctrl)));
    check("shortcut commits pending text", client.committed == "hôm" && client.preedit.empty());
    reset(client);
    type(client, "hoom");
    check("Left edits uncommitted word", key(client, fcitx::Key(FcitxKey_Left))
          && client.preedit == "hôm" && client.committed.empty() && client.cursor == 3);
    key(client, fcitx::Key(FcitxKey_BackSpace));
    check("Backspace at composition caret", client.preedit == "hm" && client.cursor == 1 && client.committed.empty());
    check("undo composition shortcut consumed", key(client, fcitx::Key(FcitxKey_z,
          fcitx::KeyStates(fcitx::KeyState::Ctrl) | fcitx::KeyState::Alt)));
    check("undo restores text and UTF-8 cursor", client.preedit == "hôm" && client.cursor == 3 && client.committed.empty());
    key(client, fcitx::Key(FcitxKey_Delete));
    check("Delete at composition caret", client.preedit == "hô" && client.committed.empty());
    key(client, fcitx::Key(FcitxKey_space));
    check("edited composition commits once", client.committed == "hô " && client.preedit.empty());
    reset(client);
    type(client, "as");
    key(client, fcitx::Key(FcitxKey_Escape));
    check("word override shortcut consumed", key(client, fcitx::Key(FcitxKey_v,
          fcitx::KeyStates(fcitx::KeyState::Ctrl) | fcitx::KeyState::Alt)));
    check("word override previews before commit", client.preedit == "á" && client.committed.empty());
    key(client, fcitx::Key(FcitxKey_space));
    type(client, "as ");
    check("override expires after current word", client.committed == "á á ");
    reset(client);
    type(client, "hoom");
    other.focusIn();
    activate(other);
    type(other, "tooi");
    check("fields have independent preedit", client.preedit == "hôm" && other.preedit == "tôi");
    reset(client);
    check("reset discards without committing", client.preedit.empty() && client.committed.empty()
          && other.preedit == "tôi");
    other.focusOut();
    check("focus out commits original field", other.committed == "tôi" && other.preedit.empty()
          && client.committed.empty());
    for (const auto flag : {fcitx::CapabilityFlag::Password, fcitx::CapabilityFlag::Sensitive, fcitx::CapabilityFlag::Disable}) {
        reset(client);
        type(client, "hoom");
        bool bypassedOnClear = false;
        client.onClear = [&] {
            const bool accepted = key(client, fcitx::Key(FcitxKey_a));
            const bool preview = !client.preedit.empty();
            const bool committed = key(client, fcitx::Key(FcitxKey_space));
            bypassedOnClear = !accepted && !preview && !committed && client.committed.empty()
                && engine.subModeLabel(entry, client) == "RAW";
        };
        client.setCapabilityFlags(fcitx::CapabilityFlags(fcitx::CapabilityFlag::Preedit) | flag);
        check("keys pass through inside the sensitive preedit clear", bypassedOnClear);
        check("sensitive transition discards composition", client.preedit.empty() && client.committed.empty());
        check("sensitive keys pass through", !key(client, fcitx::Key(FcitxKey_a))
              && client.preedit.empty() && client.committed.empty());
        for (const auto command : {FcitxKey_v, FcitxKey_z})
            check("sensitive composition commands pass through", !key(client, fcitx::Key(command,
                  fcitx::KeyStates(fcitx::KeyState::Ctrl) | fcitx::KeyState::Alt))
                  && client.preedit.empty() && client.committed.empty());
        client.setCapabilityFlags(fcitx::CapabilityFlag::Preedit);
    }
    type(client, "hoom");
    fcitx::InputContextEvent deactivate(&client, fcitx::EventType::InputContextFocusOut);
    engine.deactivate(entry, deactivate);
    check("deactivate commits", client.committed == "hôm" && client.preedit.empty());
    check("inactive keys pass through", !key(client, fcitx::Key(FcitxKey_a)));

    st::Settings settings;
    settings.setEnabled(false);
    settings.sync();
    activate(client);
    check("disabled preference passes through", !key(client, fcitx::Key(FcitxKey_a)));
    settings.setEnabled(true);
    settings.setLanguageId(QStringLiteral("vi"));
    settings.setEngineOptions(QStringLiteral("vi"), {{"method", "vni"}});
    settings.sync();
    reset(client);
    activate(client);
    type(client, "to6i ");
    check("activation reloads saved VNI settings", client.committed == "tôi ");

    fcitx::RawConfig saved;
    check("native configuration is available", engine.getConfig() != nullptr);
    engine.getConfig()->save(saved);
    check("configuration reads shared mode", saved.get("Mode")->value() == "Vietnamese"
          && saved.get("Method")->value() == "VNI");
    fcitx::RawConfig update;
    update.setValueByPath("Mode", "Automatic (Vietnamese + English)");
    update.setValueByPath("Method", "Telex");
    reset(client);
    client.setCapabilityFlags(fcitx::CapabilityFlags(fcitx::CapabilityFlag::Preedit)
                              | fcitx::CapabilityFlag::ClientUnfocusCommit);
    type(client, "to6i");
    check("reload starts with the old VNI preedit", client.preedit == "tôi");
    client.onClear = [&] {
        fcitx::InputContextEvent event(&client, fcitx::EventType::InputContextReset);
        engine.reset(entry, event);
        check("reset cannot type into a retiring session", !key(client, fcitx::Key(FcitxKey_a)));
    };
    engine.setConfig(update);
    check("reset during reload cancels old insertion", !client.onClear && client.committed.empty()
          && client.preedit.empty());
    type(client, "hoom ");
    check("same field accepts new Telex after reset during reload", client.committed == "hôm ");
    reset(client);
    type(client, "hoom");
    client.onClear = [&] { engine.deactivate(entry, deactivate); };
    engine.setConfig(update);
    check("deactivation during reload cancels both insertion and restart", !client.onClear
          && client.committed.empty() && client.preedit.empty() && !key(client, fcitx::Key(FcitxKey_a)));
    activate(client);
    type(client, "hoom");
    client.onClear = [&] {
        activate(client);
        type(client, "tooi");
    };
    engine.setConfig(update);
    check("reactivation supersedes the pending reload", !client.onClear && client.committed.empty()
          && client.preedit == "tôi");
    key(client, fcitx::Key(FcitxKey_space));
    check("reactivated preedit survives the outer reload", client.committed == "tôi " && client.preedit.empty());
    reset(client);
    type(client, "hoom");
    client.sensitiveOnClear = true;
    engine.setConfig(update);
    check("sensitive reload suppresses pending text and bypasses keys",
          client.capabilityFlags().test(fcitx::CapabilityFlag::Sensitive) && client.preedit.empty()
          && client.committed.empty() && !key(client, fcitx::Key(FcitxKey_a)));
    client.setCapabilityFlags(fcitx::CapabilityFlag::Preedit);
    type(client, "hoom");
    check("ordinary field resumes after sensitive reload", client.preedit == "hôm");
    client.onInsert = [&] {
        fcitx::InputContextEvent event(&client, fcitx::EventType::InputContextReset);
        engine.reset(entry, event);
    };
    engine.setConfig(update);
    type(client, "tooi ");
    check("server-owned reload survives reset inside insertion", !client.onInsert
          && client.committed == "hômtôi " && client.preedit.empty());
    engine.setConfig(update);
    reset(client);
    type(client, "heens nuawx ww New York Strasse ");
    check("two-language Automatic leaves German spelling literal",
          client.committed == "hến nữa w New York Strasse ");
    engine.getConfig()->save(saved);
    check("two-language Automatic persists and round-trips through Fcitx",
          st::Settings().languageId() == QStringLiteral("auto-vi-en")
          && saved.get("Mode")->value() == "Automatic (Vietnamese + English)");
    reset(client);
    activate(client);
    type(client, "Strasse ");
    check("reactivation keeps saved two-language mode", client.committed == "Strasse ");
    reset(client);
    type(client, "heens");
    check("two-language Automatic can learn a literal", key(client, fcitx::Key(FcitxKey_l,
          fcitx::KeyStates(fcitx::KeyState::Ctrl) | fcitx::KeyState::Alt)) && client.committed == "heens"
          && st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == "heens");
    update.setValueByPath("Mode", "Automatic");
    update.setValueByPath("Method", "Telex");
    update.setValueByPath("LiteralWords", "hoom");
    engine.setConfig(update);
    reset(client);
    type(client, "hoom ");
    check("native configuration applies to existing fields", client.committed == "hoom ");
    check("native configuration persists to shared settings",
          st::Settings().languageId() == QStringLiteral("auto")
          && st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == "hoom");
    update.setValueByPath("Mode", "invalid");
    engine.setConfig(update);
    check("invalid mode keeps prior selection", st::Settings().languageId() == QStringLiteral("auto"));
    update.setValueByPath("Mode", "Automatic");
    update.setValueByPath("Enabled", "False");
    engine.setConfig(update);
    check("native disable takes effect immediately", !key(client, fcitx::Key(FcitxKey_a)));

    auto* status = instance.userInterfaceManager().lookupAction("schnellertype-status");
    auto* pause = instance.userInterfaceManager().lookupAction("schnellertype-enabled");
    auto* learn = instance.userInterfaceManager().lookupAction("schnellertype-learn-literal");
    check("native actions registered", status && pause && learn
          && instance.userInterfaceManager().lookupAction("schnellertype-setup"));
    if (!status || !pause || !learn) return 1;
    check("paused state visible", status->shortText(&client) == "Paused");
    pause->activate(&client);
    check("native enable action persists", st::Settings().enabled()
          && status->shortText(&client) == "Active — Automatic");
    auto* forceWord = instance.userInterfaceManager().lookupAction("schnellertype-word-vietnamese");
    auto* undoWord = instance.userInterfaceManager().lookupAction("schnellertype-word-undo");
    check("native word commands registered", forceWord && undoWord);
    if (!forceWord || !undoWord) return 1;
    reset(client);
    type(client, "as");
    key(client, fcitx::Key(FcitxKey_Escape));
    forceWord->activate(&client);
    check("native action overrides only the word", client.preedit == "á" && client.committed.empty()
          && status->shortText(&client).find("Vietnamese for this word") != std::string::npos
          && st::Settings().languageId() == QStringLiteral("auto"));
    undoWord->activate(&client);
    check("native action undoes override", client.preedit == "as" && client.committed.empty()
          && status->shortText(&client) == "Active — Automatic");
    reset(client);
    update = fcitx::RawConfig();
    update.setValueByPath("LiteralWords", "");
    engine.setConfig(update);
    reset(client);
    type(client, "hoom");
    check("learn shortcut consumes only active word", key(client, fcitx::Key(FcitxKey_l,
          fcitx::KeyStates(fcitx::KeyState::Ctrl) | fcitx::KeyState::Alt)));
    check("learn restores raw word once", client.committed == "hoom" && client.preedit.empty());
    check("learn persists raw spelling", st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == "hoom");
    key(client, fcitx::Key(FcitxKey_space));
    type(client, "hoom ");
    check("learned spelling survives next word", client.committed == "hoom hoom ");
    reset(client);
    type(client, "tooi");
    learn->activate(&client);
    check("native learn action uses same path", client.committed == "tooi" && client.preedit.empty());
    const auto literals = st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords");
    client.setCapabilityFlags(fcitx::CapabilityFlags(fcitx::CapabilityFlag::Preedit) | fcitx::CapabilityFlag::Password);
    type(client, "secret");
    learn->activate(&client);
    check("sensitive words cannot be learned", st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == literals);
    check("sensitive status visible", status->shortText(&client).find("Sensitive") == 0);
    client.setCapabilityFlags(fcitx::CapabilityFlag::Preedit);

    reset(client);
    type(client, "test@example.com");
    learn->activate(&client);
    check("address-like input cannot be learned", st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == literals);
    check("learning does not truncate address", client.committed + client.preedit == "test@example.com");
    reset(client);

    Client editor(instance.inputContextManager(), "test.editor");
    Client chat(instance.inputContextManager(), "test.chat");
    update.setValueByPath("ApplicationModes", "test.editor=literal; test.chat=de; test.bilingual=auto-vi-en");
    engine.setConfig(update);
    activate(editor);
    activate(chat);
    check("app ID visible locally for exact preferences", status->longText(&editor).find("test.editor") != std::string::npos);
    check("literal app passes keys through", !key(editor, fcitx::Key(FcitxKey_h))
          && editor.preedit.empty() && status->shortText(&editor) == "Literal for this application");
    type(chat, "moechte ");
    check("app-specific German mode", chat.committed == "möchte "
          && status->shortText(&chat) == "Active — German");
    Client bilingual(instance.inputContextManager(), "test.bilingual");
    activate(bilingual);
    type(bilingual, "heens Strasse ");
    check("app-specific two-language Automatic under global three-language Automatic",
          bilingual.committed == "hến Strasse "
          && status->shortText(&bilingual) == "Active — Automatic (Vietnamese + English)");
    update.setValueByPath("ApplicationModes", "test.editor=de; test.editor=literal");
    engine.setConfig(update);
    auto modes = st::Settings().applicationModes();
    check("duplicate app preference rejected without losing saved map", modes.contains("test.editor") && modes.at("test.editor") == "literal");
    update.setValueByPath("ApplicationModes", "test.editor=custom");
    engine.setConfig(update);
    modes = st::Settings().applicationModes();
    check("unsupported app mode rejected", modes.contains("test.editor") && modes.at("test.editor") == "literal");
    update.setValueByPath("ApplicationModes", "test.\x01" "editor=fr");
    engine.setConfig(update);
    check("control characters in app IDs cannot replace saved rules", st::Settings{}.applicationModes() == modes);
    const auto rulesKey = QStringLiteral("applications/modes");
    const QVariantMap unsupported{{QStringLiteral("legacy.editor"), QStringLiteral("unavailable")}};
    isolation.setValue(rulesKey, unsupported);
    isolation.sync();
    update = fcitx::RawConfig();
    update.setValueByPath("Enabled", "True");
    engine.setConfig(update);
    check("unrelated edit preserves rules the chooser cannot display", isolation.value(rulesKey).toMap() == unsupported);
    update.setValueByPath("ApplicationModes", "");
    engine.setConfig(update);
    check("empty chooser cannot erase unsupported rules", isolation.value(rulesKey).toMap() == unsupported);
    check("restore private application rules", settings.setApplicationModes(modes));
    settings.sync();
    settings.setLanguageId(QStringLiteral("custom-profile"));
    settings.sync();
    activate(client);
    check("unsupported global profile visible and literal", !key(client, fcitx::Key(FcitxKey_h))
          && status->shortText(&client).find("Unsupported saved profile") == 0);
    update = fcitx::RawConfig();
    update.setValueByPath("Enabled", "True");
    engine.setConfig(update);
    check("unrelated config edit preserves custom profile", st::Settings().languageId() == QStringLiteral("custom-profile"));
    update.setValueByPath("Mode", "invalid");
    engine.setConfig(update);
    check("invalid mode preserves nondefault profile", st::Settings().languageId() == QStringLiteral("custom-profile"));
    update.setValueByPath("Mode", "Automatic");
    update.setValueByPath("LiteralWords", "");
    engine.setConfig(update);
    reset(client);
    type(client, "hoom");
    check("AltGr modifier does not finish composition", !key(client, fcitx::Key(FcitxKey_ISO_Level3_Shift)) && client.preedit == "hôm");
    check("AltGr does not clear pending preedit on release", !key(client, fcitx::Key(FcitxKey_EuroSign, fcitx::KeyState::Mod5), true)
          && client.preedit == "hôm");
    check("AltGr printable symbol commits together with pending text",
          key(client, fcitx::Key(FcitxKey_EuroSign, fcitx::KeyState::Mod5))
          && client.lastCommit == "hôm€" && client.preedit.empty());
    key(client, fcitx::Key(FcitxKey_space));
    check("AltGr printable symbol survives in typing order", client.committed == "hôm€ ");
    reset(client);
    key(client, fcitx::Key(FcitxKey_udiaeresis));
    key(client, fcitx::Key(FcitxKey_space));
    check("non-US Unicode key survives", client.committed == "ü ");
    reset(client);
    for (const auto sym : {FcitxKey_X, FcitxKey_Y, FcitxKey_Z})
        key(client, fcitx::Key(sym, fcitx::KeyState::CapsLock));
    key(client, fcitx::Key(FcitxKey_space));
    check("Caps Lock symbols retain case", client.committed == "XYZ ");

    struct StandaloneCase {
        const char* id;
        const char* name;
        const char* badge;
        const char* raw;
        const char* restored;
        const char* sequence;
        const char* composed;
    };
    const auto controlAlt = fcitx::KeyStates(fcitx::KeyState::Ctrl) | fcitx::KeyState::Alt;
    for (const auto& sample : {StandaloneCase{"fr", "French", "FR", "etudiant", "étudiant", "`'E", "É"},
                               StandaloneCase{"es", "Spanish", "ES", "manana", "mañana", "`?`~N", "¿Ñ"}}) {
        reset(client);
        update = fcitx::RawConfig();
        update.setValueByPath("Mode", sample.name);
        engine.setConfig(update);
        saved = fcitx::RawConfig();
        engine.getConfig()->save(saved);
        check("standalone config and status round-trip",
              st::Settings().languageId().toStdString() == sample.id && saved.get("Mode")->value() == sample.name
              && status->shortText(&client) == std::string("Active — ") + sample.name
              && engine.subModeLabel(entry, client) == sample.badge);
        const auto actions = client.statusArea().actions(fcitx::StatusGroup::InputMethod);
        check("standalone menu exposes undo and hides Automatic actions",
              std::find(actions.begin(), actions.end(), undoWord) != actions.end()
              && std::find(actions.begin(), actions.end(), learn) == actions.end()
              && std::find(actions.begin(), actions.end(), forceWord) == actions.end());
        type(client, sample.raw);
        check("standalone restoration stays in preedit with UTF-8 cursor",
              client.preedit == sample.restored && client.committed.empty()
              && client.cursor == static_cast<int>(client.preedit.size()));
        check("standalone Escape consumes the word", key(client, fcitx::Key(FcitxKey_Escape))
              && client.preedit == sample.raw);
        key(client, fcitx::Key(FcitxKey_space));
        check("standalone Escape stays literal through Space", client.committed == std::string(sample.raw) + " ");

        reset(client);
        type(client, sample.sequence);
        check("standalone explicit compose and Unicode cursor", client.preedit == sample.composed
              && client.cursor == static_cast<int>(client.preedit.size()));
        undoWord->activate(&client);
        check("standalone undo action restores the compose keys", client.preedit == sample.sequence);
        reset(client);
        type(client, sample.sequence);
        key(client, fcitx::Key(FcitxKey_BackSpace));
        check("standalone Backspace deletes one composed character",
              client.preedit == (std::string(sample.id) == "fr" ? "" : "¿"));
        reset(client);
        type(client, sample.raw);
        check("standalone force Vietnamese is passed through",
              !key(client, fcitx::Key(FcitxKey_v, controlAlt))
              && client.committed == sample.restored && client.preedit.empty());

        reset(client);
        type(client, "`");
        check("standalone AltGr and compose prefix commit together",
              key(client, fcitx::Key(FcitxKey_EuroSign, fcitx::KeyState::Mod5))
              && client.lastCommit == "`€" && client.preedit.empty());

        reset(client);
        type(client, std::string(sample.raw) + " ");
        check("AltGr between two spaces commits before the second space",
              key(client, fcitx::Key(FcitxKey_EuroSign, fcitx::KeyState::Mod5))
              && client.lastCommit == "€" && client.preedit.empty());
        key(client, fcitx::Key(FcitxKey_space));
        check("standalone AltGr keeps the spacing in typing order",
              client.committed == std::string(sample.restored) + " € ");

        reset(client);
        type(client, sample.raw);
        check("Ctrl+AltGr shortcut is passed through after committing preedit",
              !key(client, fcitx::Key(FcitxKey_at, fcitx::KeyStates(fcitx::KeyState::Mod5) | fcitx::KeyState::Ctrl))
              && client.lastCommit == sample.restored && client.preedit.empty());

        reset(client);
        type(client, sample.raw);
        check("AltGr address separator commits with the original literal prefix",
              key(client, fcitx::Key(FcitxKey_at, fcitx::KeyState::Mod5))
              && client.lastCommit == std::string(sample.raw) + '@' && client.preedit.empty());
        type(client, std::string(sample.raw) + " ");
        check("standalone address suffix stays literal", client.committed == std::string(sample.raw) + '@' + sample.raw + " ");

        reset(client);
        type(client, sample.raw);
        for (const auto flag : {fcitx::CapabilityFlag::Password, fcitx::CapabilityFlag::Sensitive,
                                fcitx::CapabilityFlag::Disable}) {
            client.setCapabilityFlags(fcitx::CapabilityFlags(fcitx::CapabilityFlag::Preedit) | flag);
            check("standalone sensitive capability bypasses compose",
                  !key(client, fcitx::Key(FcitxKey_grave))
                  && !key(client, fcitx::Key(FcitxKey_z, controlAlt))
                  && !key(client, fcitx::Key(FcitxKey_at, fcitx::KeyState::Mod5))
                  && client.preedit.empty() && client.committed.empty());
            client.setCapabilityFlags(fcitx::CapabilityFlag::Preedit);
        }
    }

    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "French");
    update.setValueByPath("FrenchRestoreAccents", "False");
    update.setValueByPath("FrenchComposePrefix", "Tilde");
    update.setValueByPath("ApplicationModes", "test.editor=fr; test.chat=es; test.bilingual=auto-vi-en");
    engine.setConfig(update);
    reset(editor);
    reset(chat);
    activate(editor);
    activate(chat);
    type(editor, "ca ~'e ");
    type(chat, "manana `~n ");
    check("application-specific French uses its own compose-only options",
          editor.committed == "ca é " && status->shortText(&editor) == "Active — French");
    check("application-specific Spanish retains default restoration and prefix",
          chat.committed == "mañana ñ " && status->shortText(&chat) == "Active — Spanish");
    saved = fcitx::RawConfig();
    engine.getConfig()->save(saved);
    check("standalone options survive settings reload", saved.get("FrenchComposePrefix")->value() == "Tilde"
          && saved.get("FrenchRestoreAccents")->value() == "False"
          && saved.get("SpanishComposePrefix")->value() == "Backtick");
    reset(editor);
    reset(chat);
    editor.focusIn();
    type(editor, "~'");
    editor.focusOut();
    chat.focusIn();
    type(chat, "e ");
    check("unfinished prefix on focus loss commits once without affecting the next app",
          editor.committed == "~'" && chat.committed == "e " && editor.preedit.empty());
    chat.focusOut();

    reset(client);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (English + German)");
    update.setValueByPath("Method", "VNI");
    update.setValueByPath("LiteralWords", "");
    engine.setConfig(update);
    saved = fcitx::RawConfig();
    engine.getConfig()->save(saved);
    check("English + German configuration persists and reports its profile",
          st::Settings().languageId() == QStringLiteral("auto-de-en")
          && saved.get("Mode")->value() == "Automatic (English + German)"
          && status->shortText(&client) == "Active — Automatic (English + German)"
          && engine.subModeLabel(entry, client) == "DE+EN");
    const auto germanActions = client.statusArea().actions(fcitx::StatusGroup::InputMethod);
    check("English + German menu exposes learn and undo only for supported word actions",
          std::find(germanActions.begin(), germanActions.end(), undoWord) != germanActions.end()
          && std::find(germanActions.begin(), germanActions.end(), learn) != germanActions.end()
          && std::find(germanActions.begin(), germanActions.end(), forceWord) == germanActions.end());

    type(client, "moechte");
    check("English + German previews a restored word before committing",
          client.preedit == "möchte" && client.committed.empty() && client.cursor == 7);
    key(client, fcitx::Key(FcitxKey_Home));
    key(client, fcitx::Key(FcitxKey_Right));
    check("English + German cursor precedes the two-byte umlaut", client.cursor == 1);
    key(client, fcitx::Key(FcitxKey_Right));
    check("English + German cursor follows the full umlaut", client.cursor == 3);
    key(client, fcitx::Key(FcitxKey_End));
    check("English + German Space consumes and commits once", key(client, fcitx::Key(FcitxKey_space))
          && client.committed == "möchte " && client.preedit.empty() && client.commitHadPreedit);

    reset(client);
    type(client, "Ich moechte Strasse fuer Wasser Kuss Masse. ");
    check("English + German restores German while protecting specific ss words",
          client.committed == "Ich möchte Straße für Wasser Kuss Masse. ");
    reset(client);
    type(client, "The gross total caused a fuss. Coffee on the street at this address. ");
    check("English + German preserves English literals in context",
          client.committed == "The gross total caused a fuss. Coffee on the street at this address. ");
    reset(client);
    type(client, "heens nuawx ww to6i etudiant manana ");
    check("English + German bypasses disabled language conversions even with VNI saved",
          client.committed == "heens nuawx ww to6i etudiant manana ");
    reset(client);
    type(client, "as");
    forceWord->activate(&client);
    check("English + German ignores the Vietnamese action when invoked directly",
          client.preedit == "as" && client.committed.empty());
    check("English + German forwards Ctrl+Alt+V without forcing Vietnamese",
          !key(client, fcitx::Key(FcitxKey_v, controlAlt)) && client.committed == "as"
          && client.preedit.empty() && engine.subModeLabel(entry, client) == "DE+EN");

    reset(client);
    type(client, "Strasse");
    check("English + German Escape restores the current raw spelling",
          key(client, fcitx::Key(FcitxKey_Escape)) && client.preedit == "Strasse" && client.committed.empty());
    undoWord->activate(&client);
    check("English + German menu undo brings back the restored spelling", client.preedit == "Straße");
    key(client, fcitx::Key(FcitxKey_Escape));
    key(client, fcitx::Key(FcitxKey_space));
    check("English + German Escape stays literal through Space", client.committed == "Strasse ");
    reset(client);
    type(client, "moechte");
    check("English + German Ctrl+Alt+L saves the shared literal spelling",
          key(client, fcitx::Key(FcitxKey_l, controlAlt)) && client.committed == "moechte"
          && client.preedit.empty() && st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == "moechte");

    reset(client);
    reset(editor);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (Vietnamese + English)");
    update.setValueByPath("Method", "Telex");
    update.setValueByPath("ApplicationModes", "test.editor=auto-de-en; test.chat=literal");
    engine.setConfig(update);
    activate(editor);
    type(editor, "heens Strasse moechte ");
    type(client, "heens Strasse ");
    check("English + German per-app selection overrides the global mode and respects learned words",
          editor.committed == "heens Straße moechte " && engine.subModeLabel(entry, editor) == "DE+EN"
          && status->shortText(&editor) == "Active — Automatic (English + German)"
          && st::Settings().applicationModes().at("test.editor") == "auto-de-en");
    check("global Vietnamese + English stays active in other applications",
          client.committed == "hến Strasse " && engine.subModeLabel(entry, client) == "VI+EN");

    reset(client);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (English + French)");
    update.setValueByPath("LiteralWords", "");
    engine.setConfig(update);
    saved = fcitx::RawConfig();
    engine.getConfig()->save(saved);
    check("English + French config round-trips with its own label and badge",
          st::Settings().languageId() == QStringLiteral("auto-fr-en")
          && saved.get("Mode")->value() == "Automatic (English + French)"
          && status->shortText(&client) == "Active — Automatic (English + French)"
          && engine.subModeLabel(entry, client) == "FR+EN");
    const auto frenchActions = client.statusArea().actions(fcitx::StatusGroup::InputMethod);
    check("English + French keeps undo and learn and hides force Vietnamese",
          std::find(frenchActions.begin(), frenchActions.end(), undoWord) != frenchActions.end()
          && std::find(frenchActions.begin(), frenchActions.end(), learn) != frenchActions.end()
          && std::find(frenchActions.begin(), frenchActions.end(), forceWord) == frenchActions.end());

    type(client, "L'etudiant");
    check("English + French preserves elision and previews the accent independently of standalone preferences",
          saved.get("FrenchRestoreAccents")->value() == "False" && client.preedit == "L'étudiant"
          && client.committed.empty() && client.cursor == 11);
    check("English + French Escape restores raw keys", key(client, fcitx::Key(FcitxKey_Escape))
          && client.preedit == "L'etudiant");
    check("English + French undo and space restore and commit once",
          key(client, fcitx::Key(FcitxKey_z, controlAlt)) && client.preedit == "L'étudiant"
          && key(client, fcitx::Key(FcitxKey_space)) && client.committed == "L'étudiant "
          && client.preedit.empty() && client.commitHadPreedit);
    reset(client);
    type(client, "TRES InterEssant. Alice will resume coffee at the cafe. ");
    check("English + French keeps case and English text",
          client.committed == "TRÈS IntérEssant. Alice will resume coffee at the cafe. ");
    reset(client);
    type(client, "heens moechte manana ou a du sur https://etudiant.test l'etudiant@example.org ");
    check("English + French protects other languages, ambiguous words, and technical tokens",
          client.committed == "heens moechte manana ou a du sur https://etudiant.test l'etudiant@example.org ");

    reset(client);
    reset(editor);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (English + German)");
    update.setValueByPath("LiteralWords", "interessant");
    update.setValueByPath("ApplicationModes", "test.editor=auto-fr-en; test.chat=literal");
    engine.setConfig(update);
    activate(editor);
    type(editor, "tres interessant Strasse ");
    type(client, "tres Strasse ");
    check("English + French app override respects shared literals and leaves the global profile active",
          editor.committed == "très interessant Strasse " && engine.subModeLabel(entry, editor) == "FR+EN"
          && st::Settings().applicationModes().at("test.editor") == "auto-fr-en"
          && client.committed == "tres Straße " && engine.subModeLabel(entry, client) == "DE+EN");

    reset(client);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (English + Spanish)");
    update.setValueByPath("LiteralWords", "");
    update.setValueByPath("SpanishRestoreAccents", "False");
    engine.setConfig(update);
    saved = fcitx::RawConfig();
    engine.getConfig()->save(saved);
    check("English + Spanish config round-trips with its own label and badge",
          st::Settings().languageId() == QStringLiteral("auto-es-en")
          && saved.get("Mode")->value() == "Automatic (English + Spanish)"
          && status->shortText(&client) == "Active — Automatic (English + Spanish)"
          && engine.subModeLabel(entry, client) == "ES+EN");
    const auto spanishActions = client.statusArea().actions(fcitx::StatusGroup::InputMethod);
    check("English + Spanish keeps undo and learn and hides force Vietnamese",
          std::find(spanishActions.begin(), spanishActions.end(), undoWord) != spanishActions.end()
          && std::find(spanishActions.begin(), spanishActions.end(), learn) != spanishActions.end()
          && std::find(spanishActions.begin(), spanishActions.end(), forceWord) == spanishActions.end());

    key(client, fcitx::Key(FcitxKey_questiondown));
    type(client, "MANANA tambien? ");
    key(client, fcitx::Key(FcitxKey_exclamdown));
    type(client, "Buenos dias! ");
    type(client, "Espa");
    key(client, fcitx::Key(FcitxKey_ntilde));
    type(client, "ol. ");
    check("English + Spanish preserves typed punctuation, case, and existing accents",
          client.committed == "¿MAÑANA también? ¡Buenos días! Español. "
          && saved.get("SpanishRestoreAccents")->value() == "False");
    reset(client);
    type(client, "Manana? We will resume coffee at this address. ");
    check("English + Spanish restores a word without adding opening punctuation or changing English",
          client.committed == "Mañana? We will resume coffee at this address. ");
    reset(client);
    type(client, "si el tu te mas solo heens moechte etudiant manana@example.org /tmp/espanol.md ");
    check("English + Spanish preserves homographs, disabled languages, and technical tokens",
          client.committed == "si el tu te mas solo heens moechte etudiant manana@example.org /tmp/espanol.md ");

    reset(client);
    type(client, "manana");
    check("English + Spanish holds restoration at the UTF-8 preedit cursor",
          client.preedit == "mañana" && client.cursor == 7 && client.committed.empty());
    key(client, fcitx::Key(FcitxKey_Escape));
    undoWord->activate(&client);
    check("English + Spanish menu undo restores the accent", client.preedit == "mañana");
    check("English + Spanish passes the disabled force shortcut through",
          !key(client, fcitx::Key(FcitxKey_v, controlAlt)) && client.committed == "mañana"
          && client.preedit.empty());
    reset(client);
    type(client, "tambien");
    check("English + Spanish learning commits and saves the raw spelling",
          client.preedit == "también" && key(client, fcitx::Key(FcitxKey_l, controlAlt))
          && client.committed == "tambien" && client.preedit.empty()
          && st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == "tambien");

    reset(client);
    reset(editor);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (English + French)");
    update.setValueByPath("ApplicationModes", "test.editor=auto-es-en; test.chat=literal");
    engine.setConfig(update);
    activate(editor);
    type(editor, "manana tambien etudiant ");
    type(client, "manana etudiant ");
    check("English + Spanish app override respects shared literals and preserves the global profile",
          editor.committed == "mañana tambien etudiant " && engine.subModeLabel(entry, editor) == "ES+EN"
          && st::Settings().applicationModes().at("test.editor") == "auto-es-en"
          && client.committed == "manana étudiant " && engine.subModeLabel(entry, client) == "FR+EN");

    reset(client);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (European)");
    update.setValueByPath("LiteralWords", "");
    engine.setConfig(update);
    saved = fcitx::RawConfig();
    engine.getConfig()->save(saved);
    check("European Automatic persists and reports its own profile",
          st::Settings().languageId() == QStringLiteral("auto-european")
          && saved.get("Mode")->value() == "Automatic (European)"
          && status->shortText(&client) == "Active — Automatic (European)"
          && engine.subModeLabel(entry, client) == "EU");
    type(client, "Ich moechte Kaffee. Bonjour, comment ca va? Manana tambien. ");
    check("European Automatic restores three languages in one field",
          client.committed == "Ich möchte Kaffee. Bonjour, comment ça va? Mañana también. ");
    reset(client);
    type(client, "I will resume work at the cafe. I play solo. He will die. No gross change. ");
    type(client, "r");
    key(client, fcitx::Key(FcitxKey_eacute));
    type(client, "sum");
    key(client, fcitx::Key(FcitxKey_eacute));
    type(client, " caf");
    key(client, fcitx::Key(FcitxKey_eacute));
    type(client, " ");
    check("European Automatic preserves collision words and their explicitly accented alternatives",
          client.committed == "I will resume work at the cafe. I play solo. He will die. No gross change. résumé café ");
    reset(client);
    type(client, "as");
    const auto europeanActions = client.statusArea().actions(fcitx::StatusGroup::InputMethod);
    check("European Automatic omits force Vietnamese and forwards its shortcut",
          std::find(europeanActions.begin(), europeanActions.end(), forceWord) == europeanActions.end()
          && !key(client, fcitx::Key(FcitxKey_v, controlAlt)) && client.committed == "as");

    fcitx::RawConfig description;
    engine.getConfig()->dumpDescription(description);
    bool europeanChoice = false;
    bool experimentalChoice = false;
    bool keepSavedCaption = false;
    description.visitSubItems([&](const fcitx::RawConfig& item, const std::string& path) {
        if (path.find("Mode/Enum") != std::string::npos) {
            europeanChoice |= item.value() == "Automatic (European)";
            experimentalChoice |= item.value() == "Automatic (all five, experimental)";
            keepSavedCaption |= item.value() == "Keep current saved mode";
        }
        return true;
    }, "", true);
    check("native mode chooser lists European with a neutral saved-mode fallback",
          europeanChoice && !experimentalChoice && keepSavedCaption);

    reset(client);
    settings.setLanguageId(QStringLiteral("auto-multilingual"));
    settings.sync();
    activate(client);
    saved = fcitx::RawConfig();
    engine.getConfig()->save(saved);
    check("experimental global mode is active behind the saved-mode fallback",
          saved.get("Mode")->value() == "Unsupported" && engine.subModeLabel(entry, client) == "MULTI"
          && status->shortText(&client) == "Active — Automatic (all five, experimental)");
    saved.setValueByPath("LiteralWords", "meme");
    engine.setConfig(saved);
    check("saving a full native config preserves the explicit experimental ID",
          st::Settings().languageId() == QStringLiteral("auto-multilingual")
          && st::Settings().engineOptions(QStringLiteral("auto")).at("literalWords") == "meme"
          && engine.subModeLabel(entry, client) == "MULTI");
    type(client, "as");
    key(client, fcitx::Key(FcitxKey_Escape));
    const auto experimentalActions = client.statusArea().actions(fcitx::StatusGroup::InputMethod);
    check("experimental mode enables the Vietnamese override",
          std::find(experimentalActions.begin(), experimentalActions.end(), forceWord) != experimentalActions.end()
          && key(client, fcitx::Key(FcitxKey_v, controlAlt)) && client.preedit == "á"
          && engine.subModeLabel(entry, client) == "VI*");
    undoWord->activate(&client);
    check("experimental mode undoes the override without changing its saved ID",
          client.preedit == "as" && engine.subModeLabel(entry, client) == "MULTI"
          && st::Settings().languageId() == QStringLiteral("auto-multilingual"));

    reset(client);
    reset(editor);
    update = fcitx::RawConfig();
    update.setValueByPath("Mode", "Automatic (European)");
    update.setValueByPath("ApplicationModes", "test.editor=auto-multilingual; test.chat=literal");
    engine.setConfig(update);
    activate(editor);
    type(editor, "heens meme ");
    type(client, "heens meme ");
    check("experimental app override retains Vietnamese priority and shared literals",
          editor.committed == "hến meme " && engine.subModeLabel(entry, editor) == "MULTI"
          && st::Settings().applicationModes().at("test.editor") == "auto-multilingual"
          && client.committed == "heens meme " && engine.subModeLabel(entry, client) == "EU");
    reset(editor);
    type(editor, "heens");
    editor.setCapabilityFlags(fcitx::CapabilityFlags(fcitx::CapabilityFlag::Preedit) | fcitx::CapabilityFlag::Password);
    check("experimental app override bypasses protected fields and word commands",
          !key(editor, fcitx::Key(FcitxKey_l, controlAlt)) && !key(editor, fcitx::Key(FcitxKey_v, controlAlt))
          && editor.preedit.empty() && editor.committed.empty() && engine.subModeLabel(entry, editor) == "RAW");

    std::printf("%d Fcitx adapter checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
