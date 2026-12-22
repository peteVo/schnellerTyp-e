// SPDX-License-Identifier: MIT
#include "hook/HookService.hpp"

#include "core/Unicode.hpp"

#include <uiohook.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <stdexcept>
#include <system_error>
#include <thread>

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
#include <windows.h>
#include "hook/WindowsInputTag.hpp"
#include "hook/platform/WindowsInputBatch.hpp"
#endif

namespace st {
namespace {

/// libuiohook's dispatch callback is a C function pointer, and in 1.2 it does
/// not carry a user pointer at all. Exactly one service owns the hook at a
/// time, so a file-static pointer is the simplest correct bridge.
std::atomic<HookService*> gActiveService{nullptr};

/// How long after an injection the hook keeps ignoring key events. Long enough
/// for the platform to deliver the events we just generated, short enough that
/// it cannot swallow a keystroke from anyone typing at a human speed
/// (240 words per minute is still one keystroke every 50 ms).
constexpr auto kSelfEventGrace = std::chrono::milliseconds(15);

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
HHOOK gMetadataHook = nullptr;

// Keyboard processing owns a local result. libuiohook's shared event object is
// unsuitable for reentrant Windows callbacks; it remains the mouse/lifecycle host.
LRESULT CALLBACK metadataHook(int code, WPARAM message, LPARAM data)
{
    if (code == HC_ACTION)
        if (auto* service = gActiveService.load())
            if (service->dispatchWindowsKey(message, static_cast<std::uintptr_t>(data)))
                return 1;
    return CallNextHookEx(nullptr, code, message, data);
}

#endif

#if defined(SCHNELLERTYPE_UIOHOOK_DISPATCH_USERDATA)
void dispatchProc(uiohook_event* const event, void* /*userData*/)
{
    HookService::dispatchTrampoline(event);
}
#else
void dispatchProc(uiohook_event* const event)
{
    HookService::dispatchTrampoline(event);
}
#endif

[[nodiscard]] const char* describeStatus(int code)
{
    switch (code) {
    case UIOHOOK_SUCCESS:             return "";
    case UIOHOOK_ERROR_OUT_OF_MEMORY: return "Out of memory while installing the hook.";
    case UIOHOOK_ERROR_X_OPEN_DISPLAY: return "Cannot open the X display.";
    case UIOHOOK_ERROR_X_RECORD_NOT_FOUND:
        return "The XRecord extension is missing. Enable it on the X server.";
    case UIOHOOK_ERROR_X_RECORD_ALLOC_RANGE:
    case UIOHOOK_ERROR_X_RECORD_CREATE_CONTEXT:
    case UIOHOOK_ERROR_X_RECORD_ENABLE_CONTEXT:
    case UIOHOOK_ERROR_X_RECORD_GET_CONTEXT:
        return "XRecord could not be initialised.";
    case UIOHOOK_ERROR_SET_WINDOWS_HOOK_EX:
        return "SetWindowsHookEx failed. Another program may already own a "
               "low-level keyboard hook.";
    case UIOHOOK_ERROR_AXAPI_DISABLED:
        return "Accessibility access is disabled. Enable schnellerTyp-e in "
               "System Settings > Privacy & Security > Accessibility.";
    case UIOHOOK_ERROR_CREATE_EVENT_PORT:
    case UIOHOOK_ERROR_CREATE_RUN_LOOP_SOURCE:
    case UIOHOOK_ERROR_GET_RUNLOOP:
    case UIOHOOK_ERROR_CREATE_OBSERVER:
        return "The macOS event tap could not be created.";
    default:
        return "The keyboard hook failed to start.";
    }
}

void subtractPending(std::atomic_int& pending, int count)
{
    int current = pending.load(std::memory_order_acquire);
    while (count > 0 && !pending.compare_exchange_weak(
               current, current > count ? current - count : 0,
               std::memory_order_acq_rel, std::memory_order_acquire)) {}
}

} // namespace

// ---------------------------------------------------------------------------

HookService::HookService() : injector_(TextInjector::create())
{
    std::scoped_lock lock(statusMutex_);
    status_.injectorBackend = injector_ ? injector_->backendName() : "none";
    status_.canSuppress     = platform::canSuppressEvents();
    status_.permission      = platform::checkPermissions();
}

HookService::~HookService() { stop(); }

bool HookService::dispatchWindowsKey(std::uintptr_t message, std::uintptr_t data)
{
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    if (stopRequested_.load() || !running_.load())
        return false;
    const auto& native = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(data);
    const bool pressed = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
    // Tagged replacement events go straight to the client. Never look up
    // their focus or feed them back into the engine or shortcut tracker.
    if (native.dwExtraInfo == kWindowsInputTag) {
        if (pressed)
            subtractPending(syntheticPending_, 1);
        return false;
    }
    const bool released = message == WM_KEYUP || message == WM_SYSKEYUP;
    if (!pressed && !released)
        return false;
    const auto vk = native.vkCode;
    // Lock state belongs to the keyboard, including while paused or outside
    // an eligible editor. Observe only its edges before the bypass checks.
    if (vk == VK_CAPITAL)
        mapper_.updateCapsLock(pressed);
    auto down = [&](int code) {
        return native.vkCode == static_cast<DWORD>(code) ? pressed
                                                       : (GetAsyncKeyState(code) & 0x8000) != 0;
    };
    const bool shift = down(VK_LSHIFT) || down(VK_RSHIFT);
    const bool control = down(VK_LCONTROL) || down(VK_RCONTROL);
    const bool rightAlt = down(VK_RMENU);
    const bool alt = down(VK_LMENU) || rightAlt;
    const bool meta = down(VK_LWIN) || down(VK_RWIN);
    std::uint16_t mask = 0;
    if (shift) mask |= MASK_SHIFT_L;
    if (control) mask |= MASK_CTRL_L;
    if (alt) mask |= (rightAlt ? MASK_ALT_R : MASK_ALT_L);
    if (meta) mask |= MASK_META_L;
    std::uint16_t modifier = 0;
    switch (vk) {
    case VK_LSHIFT: case VK_RSHIFT: modifier = VC_SHIFT_L; break;
    case VK_LCONTROL: case VK_RCONTROL: modifier = VC_CONTROL_L; break;
    case VK_LMENU: modifier = VC_ALT_L; break;
    case VK_RMENU: modifier = VC_ALT_R; break;
    case VK_LWIN: case VK_RWIN: modifier = VC_META_L; break;
    }
    if (released && !modifier)
        return false;

    const auto target = windows::foregroundFocus();
    const bool processAllowed = target == captureTarget_ ? mayCaptureProcess_
        : acceptsWindowsTarget(target) && windows::mayDeliverToProcess(target.process);
    if (!selectWindowsTarget(target, processAllowed, processAllowed && windows::mayEditControl(target.control)))
        return false;
    // A release must still belong to the same eligible focused control.
    if (released) {
        trackChordRelease(modifier);
        return false;
    }
    shortcut_.press(chord_.load(), modifier, mask);
    // Image lookup and layout translation can overlap a pause or rule reload.
    // Keep this press tied to the configuration in which it was observed.
    const auto generation = editGeneration_.load(std::memory_order_acquire);
    if (!enabled_.load())
        return false;
    if (usesWindowsRules_.load() && target != imageTarget_) {
        imageTarget_ = target;
        try {
            targetImage_ = windows::processImageName(target.process);
        } catch (...) {
            targetImage_.clear();
        }
    }
    KeyEvent key;
    key.ctrl = control;
    key.alt = alt;
    key.shift = shift;
    key.meta = meta;
    key.altGr = rightAlt;
    key.rawCode = static_cast<std::uint16_t>(vk);
    if (modifier || vk == VK_CAPITAL || vk == VK_NUMLOCK || vk == VK_SCROLL) {
        key.kind = KeyKind::Modifier;
    } else {
        switch (vk) {
        case VK_BACK: key.kind = KeyKind::Backspace; break;
        case VK_RETURN: key.kind = KeyKind::Enter; break;
        case VK_TAB: key.kind = KeyKind::Tab; break;
        case VK_ESCAPE: key.kind = KeyKind::Escape; break;
        case VK_SPACE: key.kind = KeyKind::Space; key.character = U' '; break;
        case VK_LEFT: case VK_RIGHT: case VK_UP: case VK_DOWN: case VK_HOME:
        case VK_END: case VK_PRIOR: case VK_NEXT: case VK_DELETE: case VK_INSERT:
            key.kind = KeyKind::Navigation; break;
        default: {
            if (control && alt && !key.altGr && vk >= 'A' && vk <= 'Z') {
                key.kind = KeyKind::Character;
                key.character = static_cast<char32_t>(vk + ('a' - 'A'));
                break;
            }
            if (const auto override = mapper_.overrideFor(static_cast<std::uint16_t>(native.scanCode))) {
                const bool upper = shift ^ (mapper_.capsLock() && unicode::isAsciiAlpha(override->plain));
                key.kind = KeyKind::Character;
                key.character = upper ? override->shift : override->plain;
                break;
            }
            BYTE state[256]{};
            GetKeyboardState(state);
            state[VK_SHIFT] = shift ? 0x80 : 0;
            state[VK_CONTROL] = control ? 0x80 : 0;
            state[VK_MENU] = alt ? 0x80 : 0;
            state[VK_CAPITAL] = mapper_.capsLock() ? 1 : 0;
            state[vk & 0xff] |= 0x80;
            WCHAR text[4]{};
            const int count = ToUnicodeEx(vk, native.scanCode, state, text, 4, 4,
                                          GetKeyboardLayout(target.thread));
            translateWindowsText(key, text, count);
            break;
        }
        }
    }

    const auto image = target == imageTarget_ ? std::wstring_view(targetImage_) : std::wstring_view{};
    return processWindowsKey(key, generation, image, static_cast<std::uint16_t>(native.scanCode),
                             (native.flags & LLKHF_EXTENDED) != 0);
#else
    (void)message;
    (void)data;
    return false;
#endif
}

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
void HookService::translateWindowsText(KeyEvent& key, const wchar_t* text, int count) noexcept
{
    // ToUnicodeEx counts UTF-16 units. Only model a single complete
    // scalar so a supplementary character can queue behind a pending edit.
    if (count == 1 && text[0] >= 0x20 && (text[0] < 0xd800 || text[0] > 0xdfff)) {
        key.character = text[0];
    } else if (count == 2 && text[0] >= 0xd800 && text[0] <= 0xdbff
               && text[1] >= 0xdc00 && text[1] <= 0xdfff) {
        key.character = 0x10000 + ((text[0] - 0xd800) << 10) + (text[1] - 0xdc00);
    } else {
        return;
    }
    key.kind = KeyKind::Character;
}

bool HookService::selectWindowsTarget(windows::FocusTarget target, bool processAllowed, bool controlAllowed)
{
    // Restrict scratch capture before chord tracking or delayed pass-through.
    // An engine returning "unhandled" can still queue a key behind an edit.
    if (onlyTarget_ && !acceptsWindowsTarget(target)) {
        running_.store(false);
        enabled_.store(false);
        resetEngineState();
        cancelChord();
        publish(State::Failed, "The scratch field lost focus.");
        return false;
    }
    const bool allowed = target && processAllowed && controlAllowed;
    if (target != captureTarget_ || (previousControlAllowed_ && !allowed)) {
        resetEngineState();
        cancelChord();
    }
    captureTarget_ = target;
    mayCaptureProcess_ = target && processAllowed;
    previousControlAllowed_ = allowed;
    return allowed;
}

bool HookService::processWindowsKey(const KeyEvent& key, std::uint64_t generation, std::wstring_view image,
                                    std::uint16_t scanCode, bool extended)
{
    const auto commandKind = compositionKey(key).kind;
    const bool compositionCommand = commandKind == KeyKind::ForceVietnamese
                                    || commandKind == KeyKind::UndoComposition;
    EngineResult result;
    try {
        std::scoped_lock lock(engineMutex_);
        // Check before changing word state, even for passthrough keys. A
        // canceled shortcut must not discard a newer generation's edits.
        if (!enabled_.load() || !running_.load() || stopRequested_.load()
            || generation != editGeneration_.load(std::memory_order_acquire))
            return false;
        if (key.isChord() && key.kind != KeyKind::Modifier && !compositionCommand) {
            if (!discardQueuedEdits(generation))
                return false;
            ++generation;
        }
        auto* engine = engineForWindowsImage(windowsRules_, image, engine_.get());
        if (!engine)
            return false;
        result = engine->processKey(key);
    } catch (...) {
        running_.store(false);
        enabled_.store(false);
        resetEngineState();
        publish(State::Failed, "Typing assistance could not process a key.");
        return false;
    }
    if (result.handled) {
        if (!result.isNoop()) {
            Edit edit{result.backspaces, std::move(result.text)};
            edit.waitForModifiers = compositionCommand;
            return enqueue(std::move(edit), generation);
        }
        return generation == editGeneration_.load(std::memory_order_acquire);
    }
    if (!key.isChord() && syntheticPending_.load(std::memory_order_acquire) > 0) {
        if (key.kind == KeyKind::Character || key.kind == KeyKind::Space) {
            return enqueue(Edit{0, std::u32string(1, key.character)}, generation);
        }
        if (key.kind == KeyKind::Backspace) {
            return enqueue(Edit{1, {}}, generation);
        }
        if (key.kind == KeyKind::Enter || key.kind == KeyKind::Tab || key.kind == KeyKind::Navigation) {
            Edit edit;
            edit.virtualKey = key.rawCode;
            edit.scanCode = scanCode;
            edit.extended = extended;
            edit.shift = key.shift;
            return enqueue(std::move(edit), generation);
        }
    }
    return false;
}
#endif

// ---------------------------------------------------------------------------

void HookService::setStatusCallback(StatusCallback callback)
{
    std::scoped_lock lock(statusMutex_);
    statusCallback_ = std::move(callback);
}

HookService::Status HookService::status() const
{
    std::scoped_lock lock(statusMutex_);
    return status_;
}

void HookService::publish(State state, std::string message)
{
    Status         copy;
    StatusCallback callback;
    {
        std::scoped_lock lock(statusMutex_);
        status_.state           = state;
        status_.message         = std::move(message);
        status_.injectorBackend = injector_ ? injector_->backendName() : "none";
        status_.canSuppress     = platform::canSuppressEvents();
        status_.permission      = platform::checkPermissions();
        copy                    = status_;
        callback                = statusCallback_;
    }
    if (callback)
        callback(std::move(copy));
}

void HookService::setEnabled(bool enabled)
{
    std::scoped_lock lock(engineMutex_);
    enabled_.store(enabled);
    discardQueuedEdits();
    resetEnginesLocked();
}

void HookService::setEngine(EnginePtr engine)
{
    if (engine)
        engine->reset();
    std::scoped_lock lock(engineMutex_);
    discardQueuedEdits();
    engine_.swap(engine);
}

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
LanguageRuleEngine* HookService::engineForWindowsImage(const std::vector<WindowsRule>& rules,
                                                        std::wstring_view image, LanguageRuleEngine* fallback)
{
    if (rules.empty())
        return fallback;
    if (image.empty())
        return nullptr;
    const WindowsRule* match = nullptr;
    for (const auto& rule : rules) {
        if (!windows::sameImageName(rule.image, image))
            continue;
        if (match)
            return nullptr; // A malformed duplicate cannot choose a policy.
        match = &rule;
    }
    return match ? match->engine.get() : fallback;
}

void HookService::setWindowsEngines(EnginePtr defaultEngine, std::vector<WindowsRule> rules)
{
    std::scoped_lock lock(engineMutex_);
    usesWindowsRules_.store(!rules.empty());
    discardQueuedEdits();
    engine_.swap(defaultEngine);
    windowsRules_.swap(rules);
}
#endif

void HookService::resetEngineState(std::optional<std::uint64_t> expectedGeneration)
{
    std::scoped_lock lock(engineMutex_);
    if (discardQueuedEdits(expectedGeneration))
        resetEnginesLocked();
}

void HookService::resetEnginesLocked()
{
    if (engine_)
        engine_->reset();
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    for (const auto& rule : windowsRules_)
        if (rule.engine)
            rule.engine->reset();
#endif
}

// ---------------------------------------------------------------------------

bool HookService::start()
{
    const auto state = status().state;
    if (state == State::Starting || (state == State::Running && running_.load()))
        return true;
    if (hookThread_.joinable() || injectorThread_.joinable())
        stop();

    const platform::PermissionInfo permission = platform::checkPermissions();
    if (permission.state == platform::PermissionState::Denied) {
        publish(State::Failed, permission.detail);
        return false;
    }

    HookService* expected = nullptr;
    if (!gActiveService.compare_exchange_strong(expected, this)) {
        publish(State::Failed, "Another hook service is already running in this process.");
        return false;
    }

    stopRequested_.store(false);
    publish(State::Starting, "Installing the keyboard hook…");

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    captureTarget_ = {};
    imageTarget_ = {};
    targetImage_.clear();
    previousControlAllowed_ = false;
    mayCaptureProcess_ = false;
#endif
    injectorQuit_.store(false);
    try {
        injectorThread_ = std::thread([this] { injectorLoop(); });
        hookThread_ = std::thread([this] { hookLoop(); });
    } catch (const std::system_error&) {
        stop();
        publish(State::Failed, "Could not start the keyboard hook threads.");
        return false;
    }
    return true;
}

void HookService::stop()
{
    stopRequested_.store(true);
    injectorQuit_.store(true);
    discardQueuedEdits();
    queueCv_.notify_all();
    if (hookThread_.joinable()) {
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
        if (const auto thread = hookThreadId_.load(); thread != 0)
            PostThreadMessageW(thread, WM_QUIT, 0, 0);
#else
        hook_stop();
#endif
        hookThread_.join();
        cancelChord();
    }
    if (injectorThread_.joinable())
        injectorThread_.join();
    HookService* expected = this;
    gActiveService.compare_exchange_strong(expected, nullptr);
    syntheticPending_.store(0);
    running_.store(false);
}

void HookService::hookLoop()
{
#if defined(SCHNELLERTYPE_UIOHOOK_DISPATCH_USERDATA)
    hook_set_dispatch_proc(&dispatchProc, this);
#else
    hook_set_dispatch_proc(&dispatchProc);
#endif

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    // Create the queue before exposing the thread ID so stop can post WM_QUIT
    // even while libuiohook is still installing its native callbacks.
    MSG message{};
    PeekMessageW(&message, nullptr, 0, 0, PM_NOREMOVE);
    hookThreadId_.store(GetCurrentThreadId());
#endif
    const int code = stopRequested_.load() ? UIOHOOK_SUCCESS : hook_run();

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    if (gMetadataHook) {
        UnhookWindowsHookEx(gMetadataHook);
        gMetadataHook = nullptr;
    }
    hookThreadId_.store(0);
#endif

    running_.store(false);
    if (stopRequested_.load() || (code == UIOHOOK_SUCCESS && status().state != State::Failed))
        publish(State::Stopped, "Keyboard hook stopped.");
    else if (code != UIOHOOK_SUCCESS)
        publish(State::Failed, describeStatus(code));
}

// ---------------------------------------------------------------------------

void HookService::dispatchTrampoline(void* uiohookEvent)
{
    if (HookService* service = gActiveService.load(); service != nullptr)
        service->handleEvent(uiohookEvent);
}

void HookService::handleEvent(void* rawEvent)
{
    auto* event = static_cast<uiohook_event*>(rawEvent);

    switch (event->type) {
    case EVENT_HOOK_ENABLED:
        if (stopRequested_.load())
            return;
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
        gMetadataHook = SetWindowsHookExW(WH_KEYBOARD_LL, metadataHook, GetModuleHandleW(nullptr), 0);
        if (!gMetadataHook) {
            enabled_.store(false);
            publish(State::Failed, "Windows could not initialise safe keyboard capture.");
            PostQuitMessage(0);
            return;
        }
        mapper_.setCapsLock((GetKeyState(VK_CAPITAL) & 1) != 0, (GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0);
#endif
        running_.store(true);
        publish(State::Running, "Keyboard hook active.");
        return;

    case EVENT_HOOK_DISABLED:
        running_.store(false);
        return;

    case EVENT_MOUSE_PRESSED:
    case EVENT_MOUSE_WHEEL:
        // The caret probably moved, so the word buffer no longer describes
        // what is on screen. A click also ends any chord in progress: a
        // Ctrl+Shift+click is a selection gesture, not a language switch.
        cancelChord();
        resetEngineState();
        return;

    case EVENT_KEY_PRESSED:
#if !defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
        handleKeyPressed(rawEvent);
#endif
        return;

    case EVENT_KEY_RELEASED:
        // Releases are otherwise of no interest: the engines are driven by
        // presses, and the injectors never synthesise a modifier, so nothing
        // here can be an event of our own.
#if !defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
        if (event->data.keyboard.keycode == VC_CAPS_LOCK)
            mapper_.updateCapsLock(false);
        trackChordRelease(static_cast<std::uint16_t>(event->data.keyboard.keycode));
#endif
        return;

    default:
        return;
    }
}

void HookService::handleKeyPressed(void* rawEvent)
{
    auto* event = static_cast<uiohook_event*>(rawEvent);

    // Drop the key events we generated ourselves.
#if !defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    if (syntheticPending_.load(std::memory_order_acquire) > 0) {
        syntheticPending_.fetch_sub(1, std::memory_order_acq_rel);
        return;
    }
#endif

    const std::uint64_t generation = editGeneration_.load(std::memory_order_acquire);

    // Before the master switch, not after: switching the IME back on is one of
    // the things the chord exists to do, and it cannot do that from a branch
    // that only runs while it is already on.
    shortcut_.press(chord_.load(), static_cast<std::uint16_t>(event->data.keyboard.keycode),
                    static_cast<std::uint16_t>(event->mask));

    if (event->data.keyboard.keycode == VC_CAPS_LOCK)
        mapper_.updateCapsLock(true);

    if (!running_.load() || !enabled_.load())
        return;

    const KeyEvent key = mapper_.fromPressed(event->data.keyboard.keycode,
                                             static_cast<std::uint16_t>(event->mask));

    EngineResult result;
    {
        std::scoped_lock lock(engineMutex_);
        if (!engine_ || !enabled_.load() || generation != editGeneration_.load(std::memory_order_acquire))
            return;
        result = engine_->processKey(key);
    }

    if (!result.handled) {
        return;
    }

    if (platform::canSuppressEvents()) {
        // Legacy macOS: consume the keystroke, then perform the edit. Note
        // that a "swallow" result (an escape key) has no edit at all, which is
        // exactly what the flag below achieves on its own.
        if (result.isNoop() || enqueue(Edit{result.backspaces, std::move(result.text)}, generation))
            event->reserved |= 0x01;
    } else {
        // X11: XRecord observes, it cannot consume, so the character the user
        // typed has already reached the application. Erase it along with
        // whatever else this edit replaces.
        if (result.isNoop())
            enqueue(Edit{1, {}}, generation);  // swallow-equivalent: rub out the stray char
        else
            enqueue(Edit{result.backspaces + 1, std::move(result.text)}, generation);
    }
}

// --- modifier-only shortcut ------------------------------------------------
//
// Only count presses observed since the last cancellation. Reconcile them
// with the post-press mask so an unobserved release cannot leave a bit set.

namespace {

enum ModifierBit : unsigned {
    ModCtrl  = 1u << 0,
    ModShift = 1u << 1,
    ModAlt   = 1u << 2,
};

[[nodiscard]] unsigned modifiersFromMask(std::uint16_t mask)
{
    // The _L/_R constants, spelled out and parenthesised. uiohook's combined
    // MASK_CTRL is `MASK_CTRL_L | MASK_CTRL_R` with no parentheses of its own,
    // so `mask & MASK_CTRL` parses as `(mask & MASK_CTRL_L) | MASK_CTRL_R` and
    // is never zero — the chord would have fired on any single modifier.
    // KeyMapper::fromPressed() already avoids the macro for the same reason.
    unsigned bits = 0;
    if ((mask & (MASK_CTRL_L | MASK_CTRL_R)) != 0)
        bits |= ModCtrl;
    if ((mask & (MASK_SHIFT_L | MASK_SHIFT_R)) != 0)
        bits |= ModShift;
    if ((mask & (MASK_ALT_L | MASK_ALT_R)) != 0)
        bits |= ModAlt;
    return bits;
}

/// The modifiers a chord requires, or 0 for Chord::None.
[[nodiscard]] unsigned modifiersFor(HookService::Chord chord)
{
    switch (chord) {
    case HookService::Chord::CtrlShift: return ModCtrl | ModShift;
    case HookService::Chord::CtrlAlt:   return ModCtrl | ModAlt;
    case HookService::Chord::AltShift:  return ModAlt | ModShift;
    case HookService::Chord::None:      break;
    }
    return 0;
}

/// The modifier a key *is*, or 0 when it is an ordinary key.
[[nodiscard]] unsigned modifierForKeycode(std::uint16_t keycode)
{
    switch (keycode) {
    case VC_CONTROL_L:
    case VC_CONTROL_R: return ModCtrl;
    case VC_SHIFT_L:
    case VC_SHIFT_R:   return ModShift;
    case VC_ALT_L:
    case VC_ALT_R:     return ModAlt;
    default:           return 0;
    }
}

} // namespace

void HookService::ShortcutTracker::press(Chord chord, std::uint16_t keycode, std::uint16_t mask)
{
    const unsigned wanted = modifiersFor(chord);
    const unsigned key = modifierForKeycode(keycode);
    const unsigned active = modifiersFromMask(mask);
    // Right Alt may arrive with a synthetic Ctrl on AltGr layouts. Never
    // interpret that pair, extra modifiers or ordinary typing as a shortcut.
    if (!(wanted & key) || (active & ~wanted) || (mask & (MASK_META_L | MASK_META_R | MASK_ALT_R))) {
        cancel();
        return;
    }
    held_ = (held_ | key) & active;
}

bool HookService::ShortcutTracker::release(Chord chord, std::uint16_t keycode)
{
    if (!(held_ & modifierForKeycode(keycode)))
        return false;
    const bool fire = held_ == modifiersFor(chord);
    cancel();
    return fire;
}

void HookService::trackChordRelease(std::uint16_t keycode)
{
    if (shortcut_.release(chord_.load(), keycode) && shortcutCallback_)
        shortcutCallback_();
}

HookService::Chord HookService::chordFromString(std::string_view text)
{
    if (text == "ctrl+shift")
        return Chord::CtrlShift;
    if (text == "ctrl+alt")
        return Chord::CtrlAlt;
    if (text == "alt+shift")
        return Chord::AltShift;
    return Chord::None;
}

const char* HookService::chordToString(Chord chord)
{
    switch (chord) {
    case Chord::CtrlShift: return "ctrl+shift";
    case Chord::CtrlAlt:   return "ctrl+alt";
    case Chord::AltShift:  return "alt+shift";
    case Chord::None:      break;
    }
    return "none";
}

const char* HookService::chordDisplayName(Chord chord)
{
    switch (chord) {
#if defined(SCHNELLERTYPE_PLATFORM_MACOS)
    case Chord::CtrlShift: return "Control + Shift";
    case Chord::CtrlAlt:   return "Control + Option";
    case Chord::AltShift:  return "Option + Shift";
#else
    case Chord::CtrlShift: return "Ctrl + Shift";
    case Chord::CtrlAlt:   return "Ctrl + Alt";
    case Chord::AltShift:  return "Alt + Shift";
#endif
    case Chord::None:      break;
    }
    return "None";
}

void HookService::setShortcutCallback(ShortcutCallback callback)
{
    shortcutCallback_ = std::move(callback);
}

// ---------------------------------------------------------------------------

bool HookService::enqueue(Edit edit, std::uint64_t generation)
{
    // Charge the counter before the events exist, so the hook can never see one
    // of them while the counter is still zero. Only presses are counted: the
    // hook only inspects EVENT_KEY_PRESSED.
    const int presses = TextInjector::keyEventCount(edit.backspaces, edit.text) / 2 + (edit.virtualKey ? 1 : 0);
    edit.generation = generation;
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    edit.target = captureTarget_;
#endif
    {
        std::scoped_lock lock(queueMutex_);
        if (!enabled_.load() || !running_.load() || injectorQuit_.load()
            || generation != editGeneration_.load(std::memory_order_acquire))
            return false;
        syntheticPending_.fetch_add(presses, std::memory_order_acq_rel);
        queue_.push_back(std::move(edit));
    }
    queueCv_.notify_one();
    return true;
}

bool HookService::discardQueuedEdits(std::optional<std::uint64_t> expectedGeneration)
{
    std::scoped_lock lock(queueMutex_);
    if (expectedGeneration && editGeneration_.load(std::memory_order_acquire) != *expectedGeneration)
        return false;
    editGeneration_.fetch_add(1, std::memory_order_acq_rel);
    int canceledPresses = 0;
    for (const Edit& edit : queue_)
        canceledPresses += TextInjector::keyEventCount(edit.backspaces, edit.text) / 2 + (edit.virtualKey ? 1 : 0);
    queue_.clear();
    if (canceledPresses > 0)
        subtractPending(syntheticPending_, canceledPresses);
    return true;
}

void HookService::injectorLoop()
{
    for (;;) {
        Edit edit;
        bool more = false;
        {
            std::unique_lock lock(queueMutex_);
            queueCv_.wait(lock, [this] { return injectorQuit_.load() || !queue_.empty(); });
            if (injectorQuit_.load() && queue_.empty())
                return;
            edit = std::move(queue_.front());
            queue_.pop_front();
            more = !queue_.empty();
        }

        const int presses = TextInjector::keyEventCount(edit.backspaces, edit.text) / 2 + (edit.virtualKey ? 1 : 0);
        if (edit.generation != editGeneration_.load(std::memory_order_acquire)) {
            if (presses > 0)
                subtractPending(syntheticPending_, presses);
            continue;
        }
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
        const auto modifiersHeld = [] {
            return (GetAsyncKeyState(VK_CONTROL) & 0x8000) || (GetAsyncKeyState(VK_MENU) & 0x8000)
                || (GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000);
        };
        // Explicit composition commands arrive while their modifiers are down.
        // Keep ordinary pending edits subject to the shortcut cancellation below.
        if (edit.waitForModifiers) {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
            while (modifiersHeld() && !injectorQuit_.load()
                   && edit.generation == editGeneration_.load(std::memory_order_acquire)
                   && std::chrono::steady_clock::now() < deadline)
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            if (injectorQuit_.load()
                || edit.generation != editGeneration_.load(std::memory_order_acquire)) {
                if (presses > 0)
                    subtractPending(syntheticPending_, presses);
                continue;
            }
        }
        const auto cancelEdit = [&] {
            resetEngineState(edit.generation);
            subtractPending(syntheticPending_, presses);
        };
        const auto target = windows::foregroundFocus();
        if (!acceptsWindowsTarget(target) || target != edit.target || !windows::mayEditControl(target.control)
            || !windows::mayDeliverToProcess(target.process)) {
            cancelEdit();
            continue;
        }
        if (edit.generation != editGeneration_.load(std::memory_order_acquire)) {
            subtractPending(syntheticPending_, presses);
            continue;
        }
        if (modifiersHeld()) {
            // A delayed Backspace must not become Ctrl+Backspace when the user
            // begins a shortcut while replacement text is still queued.
            cancelEdit();
            continue;
        }
#endif
        try {
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
            if (edit.virtualKey) {
                const windows::QueuedKey key{edit.virtualKey, edit.scanCode, edit.extended, edit.shift};
                if (!windows::sendQueuedKey(key, (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0, SendInput)) {
                    cancelEdit();
                    continue;
                }
            } else
#endif
            if (injector_)
                injector_->applyEdit(edit.backspaces, edit.text);
        } catch (const std::exception& error) {
            // Changing the enabled preference cannot recover a failed
            // delivery thread. Only a fresh hook start may resume capture.
            running_.store(false);
            enabled_.store(false);
            resetEngineState();
            syntheticPending_.store(0);
            publish(State::Failed, error.what());
            continue;
        }

        if (more)
            continue;  // a burst is still draining; the counter covers it

        // Safety valve. The counter is exact as long as every injected press
        // comes back through the hook, which it does on all three platforms —
        // but an event lost anywhere would otherwise leave the counter
        // permanently too high and silently eat one real keystroke after every
        // edit from then on. Once the queue is empty and the platform has had
        // time to deliver, any residue is drift, so clear it.
#if !defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
        std::this_thread::sleep_for(kSelfEventGrace);
        syntheticPending_.store(0, std::memory_order_release);
#endif
    }
}

} // namespace st
