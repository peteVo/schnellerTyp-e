// SPDX-License-Identifier: MIT
#include "Fcitx5Engine.hpp"

#include "app/NativeEngine.hpp"
#include "core/Types.hpp"
#include "core/Unicode.hpp"
#include "core/auto/AutomaticProfile.hpp"

#include <fcitx-utils/key.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputpanel.h>
#include <fcitx/text.h>
#include <fcitx/statusarea.h>
#include <fcitx/userinterfacemanager.h>

#include "app/Settings.hpp"
#include <QString>
#include <QProcess>

#include <cstdint>
#include <utility>

namespace st::fcitx5 {
namespace {

bool bypass(const fcitx::CapabilityFlags &flags)
{
    return flags.test(fcitx::CapabilityFlag::Password)
        || flags.test(fcitx::CapabilityFlag::Sensitive)
        || flags.test(fcitx::CapabilityFlag::Disable);
}

bool bypass(fcitx::InputContext *ic, const ContextState &context)
{
    return context.pendingBypass || bypass(ic->capabilityFlags());
}

KeyEvent toCoreKey(const fcitx::KeyEvent &event)
{
    const auto &key = event.key();
    const auto &states = key.states();
    KeyEvent result;
    result.rawCode = static_cast<std::uint16_t>(key.code());
    result.ctrl = states.test(fcitx::KeyState::Ctrl);
    result.alt = states.test(fcitx::KeyState::Alt);
    result.altGr = event.rawKey().states().test(fcitx::KeyState::Mod5);
    result.shift = event.rawKey().states().test(fcitx::KeyState::Shift);
    result.meta = states.test(fcitx::KeyState::Super)
        || states.test(fcitx::KeyState::Super2)
        || states.test(fcitx::KeyState::Hyper)
        || states.test(fcitx::KeyState::Hyper2)
        || states.test(fcitx::KeyState::Meta);

    switch (key.sym()) {
    case FcitxKey_BackSpace: result.kind = KeyKind::Backspace; return result;
    case FcitxKey_Return:
    case FcitxKey_KP_Enter: result.kind = KeyKind::Enter; return result;
    case FcitxKey_Tab:
    case FcitxKey_ISO_Left_Tab: result.kind = KeyKind::Tab; return result;
    case FcitxKey_space: result.kind = KeyKind::Space; return result;
    case FcitxKey_Escape: result.kind = KeyKind::Escape; return result;
    case FcitxKey_Left: result.kind = KeyKind::Left; return result;
    case FcitxKey_Right: result.kind = KeyKind::Right; return result;
    case FcitxKey_Home: result.kind = KeyKind::Home; return result;
    case FcitxKey_End: result.kind = KeyKind::End; return result;
    case FcitxKey_Delete: result.kind = KeyKind::Delete; return result;
    case FcitxKey_Up:
    case FcitxKey_Down:
    case FcitxKey_Page_Up:
    case FcitxKey_Page_Down:
        result.kind = KeyKind::Navigation;
        return result;
    default:
        break;
    }

    if (key.isModifier() || key.sym() == FcitxKey_ISO_Level3_Shift
        || key.sym() == FcitxKey_ISO_Level5_Shift || key.sym() == FcitxKey_Mode_switch) {
        result.kind = KeyKind::Modifier;
        return result;
    }

    const auto codepoint = fcitx::Key::keySymToUnicode(key.sym());
    if (codepoint >= 0x20 && codepoint != 0x7f && codepoint <= 0x10ffff
        && !(codepoint >= 0xd800 && codepoint <= 0xdfff)) {
        result.kind = KeyKind::Character;
        result.character = static_cast<char32_t>(codepoint);
        return result;
    }

    result.kind = KeyKind::Other;
    return result;
}

} // namespace

class StateAction final : public fcitx::Action {
public:
    explicit StateAction(Engine& engine) : engine_(engine) {}
    std::string shortText(fcitx::InputContext *ic) const override { return engine_.statusText(ic); }
    std::string icon(fcitx::InputContext *) const override { return "input-keyboard"; }
    std::string longText(fcitx::InputContext *ic) const override {
        return ic ? "Client ID for app preferences: " + ic->program() : "Select schnellerTyp-e in Fcitx";
    }
private:
    Engine& engine_;
};

Engine::Engine(fcitx::Instance *instance) : instance_(instance)
{
    statusAction_ = std::make_unique<StateAction>(*this);
    statusAction_->registerAction("schnellertype-status", &instance_->userInterfaceManager());
    learnAction_.setShortText("Keep current word literal in Automatic (Ctrl+Alt+L)");
    learnAction_.setIcon("document-save");
    learnAction_.registerAction("schnellertype-learn-literal", &instance_->userInterfaceManager());
    learnConnection_ = learnAction_.connect<fcitx::SimpleAction::Activated>([this](fcitx::InputContext *ic) {
        learnCurrentWord(ic);
    });
    vietnameseAction_.setShortText("Vietnamese for this word (Ctrl+Alt+V)");
    vietnameseAction_.registerAction("schnellertype-word-vietnamese", &instance_->userInterfaceManager());
    vietnameseConnection_ = vietnameseAction_.connect<fcitx::SimpleAction::Activated>([this](fcitx::InputContext *ic) {
        wordCommand(ic, KeyKind::ForceVietnamese);
    });
    undoAction_.setShortText("Undo current-word edit (Ctrl+Alt+Z)");
    undoAction_.registerAction("schnellertype-word-undo", &instance_->userInterfaceManager());
    undoConnection_ = undoAction_.connect<fcitx::SimpleAction::Activated>([this](fcitx::InputContext *ic) {
        wordCommand(ic, KeyKind::UndoComposition);
    });
    pauseAction_.setShortText("Enable typing assistance");
    pauseAction_.setCheckable(true);
    pauseAction_.registerAction("schnellertype-enabled", &instance_->userInterfaceManager());
    pauseConnection_ = pauseAction_.connect<fcitx::SimpleAction::Activated>([this](fcitx::InputContext *) {
        Settings settings;
        settings.setEnabled(!settings.enabled());
        settings.sync();
        refreshContexts();
    });
    setupAction_.setShortText("schnellerTyp-e Settings…");
    setupAction_.setIcon("preferences-system");
    setupAction_.registerAction("schnellertype-setup", &instance_->userInterfaceManager());
    setupConnection_ = setupAction_.connect<fcitx::SimpleAction::Activated>([](fcitx::InputContext *) {
        QProcess::startDetached(QStringLiteral("schnellertype-setup"), {});
    });
    instance_->inputContextManager().registerProperty("schnellerTypEComposition",
                                                      &stateFactory_);
    focusOutHandler_ = instance_->watchEvent(
        fcitx::EventType::InputContextFocusOut,
        fcitx::EventWatcherPhase::PreInputMethod,
        [this](fcitx::Event &baseEvent) {
            auto &event = static_cast<fcitx::FocusOutEvent &>(baseEvent);
            // The client or Fcitx already owns the focus-out commit.
            if (auto* context = state(event.inputContext()))
                context->reloadPending = false;
            discard(event.inputContext());
        });
    capabilityHandler_ = instance_->watchEvent(
        fcitx::EventType::InputContextCapabilityAboutToChange,
        fcitx::EventWatcherPhase::PreInputMethod,
        [this](fcitx::Event &baseEvent) {
            auto &event = static_cast<fcitx::CapabilityAboutToChangeEvent &>(baseEvent);
            if (bypass(event.newFlags())) {
                // Fcitx still exposes the old flags during this event.
                // Clearing preedit may synchronously deliver another key.
                if (auto *context = state(event.inputContext()))
                    ++context->pendingBypass;
                discard(event.inputContext());
            }
        });
    capabilityChangedHandler_ = instance_->watchEvent(
        fcitx::EventType::InputContextCapabilityChanged,
        fcitx::EventWatcherPhase::PreInputMethod,
        [this](fcitx::Event &baseEvent) {
            auto &event = static_cast<fcitx::CapabilityChangedEvent &>(baseEvent);
            if (bypass(event.newFlags())) {
                if (auto *context = state(event.inputContext()); context && context->pendingBypass)
                    --context->pendingBypass;
                discard(event.inputContext());
            }
            statusAction_->update(event.inputContext());
            event.inputContext()->updateUserInterface(fcitx::UserInterfaceComponent::StatusArea);
        });
}

const fcitx::Configuration *Engine::getConfig() const
{
    config_.readSettings();
    return &config_;
}

const fcitx::Configuration *Engine::getSubConfig(const std::string& path) const
{
    if (path != "application")
        return nullptr;
    auto* context = instance_->mostRecentInputContext();
    const auto* current = state(context);
    applicationInfo_.program.setValue(current && !bypass(context, *current) ? context->program() : "");
    return &applicationInfo_;
}

void Engine::setConfig(const fcitx::RawConfig &config)
{
    // Configuration::load resets invalid options to defaults. Reject malformed
    // app maps before loading so a typo cannot silently erase saved preferences.
    std::optional<EngineOptions> updatedApplications;
    if (const auto apps = config.get("ApplicationModes")) {
        updatedApplications = parseApplicationModes(apps->value());
        if (!updatedApplications || !Settings::serializeApplicationModes(Settings{}.applicationModes()))
            return;
    }
    Mode mode;
    if (const auto value = config.get("Mode"); value && !unmarshallOption(mode, *value, false))
        return;
    ComposePrefix prefix;
    for (const auto* name : {"FrenchComposePrefix", "SpanishComposePrefix"})
        if (const auto value = config.get(name); value && !unmarshallOption(prefix, *value, false))
            return;
    config_.readSettings();
    config_.load(config, true);
    config_.writeSettings(updatedApplications);
    refreshContexts();
}

void Engine::refreshContexts()
{
    instance_->inputContextManager().foreach([this](fcitx::InputContext *ic) {
        endSession(ic, true);
        return true;
    });
}

Engine::~Engine()
{
    instance_->userInterfaceManager().unregisterAction(&undoAction_);
    instance_->userInterfaceManager().unregisterAction(&vietnameseAction_);
    instance_->userInterfaceManager().unregisterAction(&pauseAction_);
    instance_->userInterfaceManager().unregisterAction(&setupAction_);
    instance_->userInterfaceManager().unregisterAction(&learnAction_);
    instance_->userInterfaceManager().unregisterAction(statusAction_.get());
}

void Engine::configureContext(fcitx::InputContext *ic, ContextState& contextState)
{
    contextState.reloadPending = false;
    ++contextState.revision;
    Settings settings;
    contextState.mode = settings.enabled() ? settings.nativeLanguageId(ic->program()).toStdString() : "off";
    if (!Settings::isNativeMode(contextState.mode)
        && contextState.mode != "literal" && contextState.mode != "off")
        contextState.mode = "unsupported";
    contextState.session = std::make_unique<CompositionSession>(loadNativeEngine(ic->program()));
    ic->statusArea().clearGroup(fcitx::StatusGroup::InputMethod);
    ic->statusArea().addAction(fcitx::StatusGroup::InputMethod, statusAction_.get());
    const auto* profile = automaticProfile(contextState.mode);
    if (!isAccentMode(modeFromId(contextState.mode))) {
        ic->statusArea().addAction(fcitx::StatusGroup::InputMethod, &learnAction_);
        if (!profile || profile->includes(AutoLanguage::Vietnamese))
            ic->statusArea().addAction(fcitx::StatusGroup::InputMethod, &vietnameseAction_);
    }
    ic->statusArea().addAction(fcitx::StatusGroup::InputMethod, &undoAction_);
    pauseAction_.setChecked(settings.enabled());
    ic->statusArea().addAction(fcitx::StatusGroup::InputMethod, &pauseAction_);
    ic->statusArea().addAction(fcitx::StatusGroup::InputMethod, &setupAction_);
    statusAction_->update(ic);
    ic->updateUserInterface(fcitx::UserInterfaceComponent::StatusArea);
}

std::string Engine::statusText(fcitx::InputContext *ic) const
{
    auto *context = state(ic);
    if (!context || !context->session)
        return "Inactive";
    if (bypass(ic, *context))
        return "Sensitive or disabled field — literal input";
    if (context->mode == "off") return "Paused";
    if (context->mode == "literal") return "Literal for this application";
    if (context->mode == "unsupported") return "Unsupported saved profile — literal input; choose a built-in mode";
    const auto* profile = automaticProfile(context->mode);
    auto text = "Active — " + (profile ? std::string(profile->label) : ModeToString(modeFromId(context->mode)));
    if (profile && profile->includes(AutoLanguage::Vietnamese) && context->session->vietnameseOverride())
        text += " (Vietnamese for this word)";
    return text;
}

std::string Engine::subMode(const fcitx::InputMethodEntry&, fcitx::InputContext& ic)
{
    return statusText(&ic);
}

std::string Engine::subModeLabelImpl(const fcitx::InputMethodEntry&, fcitx::InputContext& ic)
{
    auto *context = state(&ic);
    if (!context || context->mode == "off") return "OFF";
    if (bypass(&ic, *context) || context->mode == "literal") return "RAW";
    if (context->mode == "unsupported") return "!";
    if (const auto* profile = automaticProfile(context->mode)) {
        if (profile->includes(AutoLanguage::Vietnamese) && context->session && context->session->vietnameseOverride())
            return "VI*";
        return std::string(profile->badge);
    }
    return std::string(modeBadge(modeFromId(context->mode)));
}

bool Engine::learnCurrentWord(fcitx::InputContext *ic)
{
    auto *context = state(ic);
    if (!context || !context->hasPreedit || !context->session || !automaticProfile(context->mode)
        || bypass(ic, *context))
        return false;
    const auto raw = context->session->literalWord();
    if (raw.empty()) return false;
    Settings settings;
    if (!settings.addLiteralWord(QString::fromStdString(unicode::toUtf8(raw))))
        return false;
    ++context->revision;
    context->session->reset();
    commit(ic, *context, raw);
    refreshContexts();
    return true;
}

bool Engine::wordCommand(fcitx::InputContext *ic, KeyKind command)
{
    auto* context = state(ic);
    if (!context || !context->session || bypass(ic, *context))
        return false;
    const auto* profile = automaticProfile(context->mode);
    const bool supported = command == KeyKind::ForceVietnamese
        ? profile && profile->includes(AutoLanguage::Vietnamese)
        : command == KeyKind::UndoComposition && (profile || isAccentMode(modeFromId(context->mode)));
    if (!supported)
        return false;
    const auto result = context->session->processKey(KeyEvent::of(command));
    if (applyResult(ic, *context, result)) {
        statusAction_->update(ic);
        ic->updateUserInterface(fcitx::UserInterfaceComponent::StatusArea);
    }
    return result.handled;
}

ContextState *Engine::state(fcitx::InputContext *ic) const
{
    return ic ? ic->propertyFor(&stateFactory_) : nullptr;
}

void Engine::showPreedit(fcitx::InputContext *ic, ContextState &contextState,
                         const std::u32string &text, std::size_t cursor)
{
    fcitx::Text preedit(unicode::toUtf8(text));
    preedit.setCursor(static_cast<int>(unicode::toUtf8(std::u32string_view(text).substr(0, cursor)).size()));
    ic->inputPanel().setClientPreedit(preedit);
    contextState.hasPreedit = !text.empty();
    ic->updatePreedit();
}

bool Engine::applyResult(fcitx::InputContext *ic, ContextState& context, const CompositionSession::Result& result)
{
    if (!result.commit && !result.handled)
        return true;
    auto owner = ic->watch();
    const auto revision = ++context.revision;
    if (result.commit) {
        commit(ic, context, result.text);
    } else {
        showPreedit(ic, context, result.text, result.cursor);
    }
    return owner.get() && context.revision == revision;
}

void Engine::commit(fcitx::InputContext *ic, ContextState &context, std::u32string_view text)
{
    // Insertion can synchronously move focus. Clients which commit their
    // own preedit on focus loss must retire it before the insertion.
    // Preserve commit-before-clear delivery for server-owned preedit.
    auto owner = ic->watch();
    const auto revision = context.revision;
    const bool clientCommits = ic->capabilityFlags().test(fcitx::CapabilityFlag::ClientUnfocusCommit);
    if (clientCommits) {
        const bool focused = ic->hasFocus();
        clearPreedit(ic, context);
        if (!owner.get() || context.revision != revision || (focused && !ic->hasFocus()))
            return;
    }
    if (!text.empty() && !bypass(ic, context))
        ic->commitString(unicode::toUtf8(text));
    if (!clientCommits && owner.get() && context.revision == revision)
        clearPreedit(ic, context);
}

void Engine::clearPreedit(fcitx::InputContext *ic, ContextState &contextState)
{
    if (!contextState.hasPreedit)
        return;
    ic->inputPanel().setClientPreedit(fcitx::Text());
    contextState.hasPreedit = false;
    ic->updatePreedit();
}

void Engine::endSession(fcitx::InputContext *ic, bool reload) noexcept
{
    auto owner = ic->watch();
    try {
        auto *contextState = state(ic);
        if (!contextState || (reload && !contextState->session))
            return;
        // A callback must not type into the retiring session or destroy
        // a replacement session when the old commit returns.
        ++contextState->revision;
        contextState->reloadPending = reload;
        auto session = std::move(contextState->session);
        if (!session || bypass(ic, *contextState))
            clearPreedit(ic, *contextState);
        else
            commit(ic, *contextState, session->finish().text);
        // A reset during clear invalidates the insertion but the same
        // field still needs the new settings. Activation, deactivation
        // and focus loss each supersede this request.
        if (reload && owner.get() && contextState->reloadPending)
            configureContext(ic, *contextState);
    } catch (...) {
        if (owner.get())
            discard(ic);
    }
}

void Engine::discard(fcitx::InputContext *ic) noexcept
{
    ContextState *contextState = nullptr;
    try {
        contextState = state(ic);
    } catch (...) {
        return;
    }
    if (!contextState)
        return;
    ++contextState->revision;
    if (contextState->session) {
        try {
            contextState->session->reset();
        } catch (...) {
        }
    }
    try {
        clearPreedit(ic, *contextState);
    } catch (...) {
        contextState->hasPreedit = false;
    }
}

void Engine::activate(const fcitx::InputMethodEntry &, fcitx::InputContextEvent &event)
{
    auto *ic = event.inputContext();
    try {
        auto *contextState = state(ic);
        if (!contextState)
            return;
        configureContext(ic, *contextState);
    } catch (...) {
        discard(ic);
        try {
            if (auto *contextState = state(ic))
                contextState->session.reset();
        } catch (...) {
        }
    }
}

void Engine::deactivate(const fcitx::InputMethodEntry &, fcitx::InputContextEvent &event)
{
    endSession(event.inputContext(), false);
}

void Engine::reset(const fcitx::InputMethodEntry &, fcitx::InputContextEvent &event)
{
    discard(event.inputContext());
}

void Engine::keyEvent(const fcitx::InputMethodEntry &, fcitx::KeyEvent &event)
{
    if (event.isRelease())
        return;

    auto *ic = event.inputContext();
    try {
        auto *contextState = state(ic);
        if (!contextState || !contextState->session)
            return;
        if (bypass(ic, *contextState) || contextState->mode == "off"
            || contextState->mode == "literal" || contextState->mode == "unsupported") {
            discard(ic);
            return;
        }

        const auto key = toCoreKey(event);
        if (key.ctrl && key.alt && !key.shift && !key.meta
            && !key.altGr && unicode::toLowerAscii(key.character) == U'l' && learnCurrentWord(ic)) {
            event.filterAndAccept();
            return;
        }
        const bool wasForced = contextState->session->vietnameseOverride();
        auto result = contextState->session->processKey(key);
        // A frontend can replay a forwarded key after later input. Deliver
        // resolved AltGr text in the same commit as any pending word.
        if (result.commit && !result.handled
            && key.kind == KeyKind::Character && key.altGr && !key.isChord()) {
            result.text.push_back(key.character);
            result.handled = true;
        }
        const bool changed = wasForced != contextState->session->vietnameseOverride();
        if (applyResult(ic, *contextState, result) && changed) {
            statusAction_->update(ic);
            ic->updateUserInterface(fcitx::UserInterfaceComponent::StatusArea);
        }

        if (result.handled)
            event.filterAndAccept();
    } catch (...) {
        discard(ic);
    }
}

class EngineFactory final : public fcitx::AddonFactory {
    fcitx::AddonInstance *create(fcitx::AddonManager *manager) override
    {
        return new Engine(manager->instance());
    }
};

} // namespace st::fcitx5

FCITX_ADDON_FACTORY(st::fcitx5::EngineFactory)
