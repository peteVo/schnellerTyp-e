// SPDX-License-Identifier: MIT
#pragma once

#include "core/CompositionSession.hpp"
#include "Fcitx5Config.hpp"

#include <fcitx/event.h>
#include <fcitx/action.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace st::fcitx5 {

class ContextState final : public fcitx::InputContextProperty {
public:
    std::unique_ptr<CompositionSession> session;
    // A client callback can synchronously reset, deactivate or type again.
    std::uint64_t revision = 0;
    // Capability changes can nest while the client is clearing preedit.
    unsigned pendingBypass = 0;
    // Reset cancels an edit, while a focus change also cancels a restart.
    bool reloadPending = false;
    bool hasPreedit = false;
    std::string mode;
};

class Engine final : public fcitx::InputMethodEngineV2 {
public:
    explicit Engine(fcitx::Instance *instance);
    ~Engine() override;
    std::string statusText(fcitx::InputContext *ic) const;
    std::string subMode(const fcitx::InputMethodEntry&, fcitx::InputContext& ic) override;
    std::string subModeLabelImpl(const fcitx::InputMethodEntry&, fcitx::InputContext& ic) override;
    bool learnCurrentWord(fcitx::InputContext *ic);
    bool wordCommand(fcitx::InputContext *ic, KeyKind command);
    const fcitx::Configuration *getConfig() const override;
    const fcitx::Configuration *getSubConfig(const std::string& path) const override;
    void setConfig(const fcitx::RawConfig &config) override;

    void keyEvent(const fcitx::InputMethodEntry &entry, fcitx::KeyEvent &event) override;
    void activate(const fcitx::InputMethodEntry &entry, fcitx::InputContextEvent &event) override;
    void deactivate(const fcitx::InputMethodEntry &entry, fcitx::InputContextEvent &event) override;
    void reset(const fcitx::InputMethodEntry &entry, fcitx::InputContextEvent &event) override;

private:
    void configureContext(fcitx::InputContext *ic, ContextState& contextState);
    void refreshContexts();
    ContextState *state(fcitx::InputContext *ic) const;
    void showPreedit(fcitx::InputContext *ic, ContextState &state,
                     const std::u32string &text, std::size_t cursor);
    bool applyResult(fcitx::InputContext *ic, ContextState &state, const CompositionSession::Result& result);
    void commit(fcitx::InputContext *ic, ContextState &state, std::u32string_view text);
    void clearPreedit(fcitx::InputContext *ic, ContextState &state);
    void endSession(fcitx::InputContext *ic, bool reload) noexcept;
    void discard(fcitx::InputContext *ic) noexcept;

    fcitx::Instance *instance_;
    mutable Config config_;
    mutable ApplicationInfo applicationInfo_;
    std::unique_ptr<fcitx::Action> statusAction_;
    fcitx::SimpleAction learnAction_;
    fcitx::SimpleAction pauseAction_;
    fcitx::SimpleAction setupAction_;
    fcitx::SimpleAction vietnameseAction_, undoAction_;
    fcitx::ScopedConnection learnConnection_;
    fcitx::ScopedConnection pauseConnection_;
    fcitx::ScopedConnection setupConnection_;
    fcitx::ScopedConnection vietnameseConnection_, undoConnection_;
    fcitx::SimpleInputContextPropertyFactory<ContextState> stateFactory_;
    std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>> focusOutHandler_;
    std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>> capabilityHandler_;
    std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>> capabilityChangedHandler_;
};

} // namespace st::fcitx5
