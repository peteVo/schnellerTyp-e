// SPDX-License-Identifier: MIT
//
// The background half of the application.
//
// Threading model — three threads with short locks for layout lookup, engine
// state and the delivery queue:
//
//   GUI thread       Qt event loop. Owns AppController. Never blocks on the
//                    hook: every call below is either atomic or takes a mutex
//                    held for a few instructions.
//   hook thread      Runs libuiohook's hook_run(), hosting our direct Win32
//                    keyboard callback on Windows. Every keystroke is
//                    classified, fed to the rule engine and — when the platform
//                    allows it — suppressed, all inside the OS hook callback.
//                    On Windows that callback has a hard time budget, so it
//                    does no I/O and no allocation beyond the engine's own.
//   injector thread  Drains a FIFO of edits and performs the actual SendInput /
//                    CGEventPost / XTestFakeKeyEvent calls. Kept off the hook
//                    thread because injecting from inside a low-level Windows
//                    hook can deadlock against the same hook.
//
// Because the injector is a single consumer of a FIFO fed by a single producer,
// the order of edits is preserved, which is all the engines require.
//
// Ignoring our own keystrokes: before queueing an edit the service adds the
// number of key events it is about to generate to `syntheticPending_`. The hook
// callback decrements that counter. Windows recognizes edits by dwExtraInfo;
// the legacy macOS/X11 backends use the count with a bounded grace period.

#pragma once

#include "core/LanguageRuleEngine.hpp"
#include "hook/KeyMapper.hpp"
#include "hook/PlatformSupport.hpp"
#include "hook/TextInjector.hpp"
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
#include "hook/platform/WindowsFocus.hpp"
#endif

#include <atomic>
#include <cstdint>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>
#include <string_view>
#include <thread>

namespace st {

class HookService {
public:
    enum class State { Stopped, Starting, Running, Failed };

    struct Status {
        State                     state = State::Stopped;
        std::string               message;
        std::string               injectorBackend;
        bool                      canSuppress = false;
        platform::PermissionInfo  permission;
    };

    /// Called from the hook thread whenever the status changes. The Qt layer
    /// must marshal it onto the GUI thread (AppController does).
    using StatusCallback = std::function<void(Status)>;

    /// A modifier-only shortcut, in the style Unikey uses: hold the modifiers,
    /// release them without having pressed anything else, and it fires.
    ///
    /// Firing on release rather than press is what makes this safe to live
    /// alongside ordinary shortcuts. Ctrl+Shift+T is still Ctrl+Shift+T: the
    /// "T" cancels the chord on its way through, so only a deliberate
    /// press-and-let-go of the bare modifiers triggers anything.
    enum class Chord {
        None,
        CtrlShift,
        CtrlAlt,
        AltShift,
    };

    /// Hook-thread state, replayable without registering a keyboard hook.
    class ShortcutTracker {
    public:
        void press(Chord chord, std::uint16_t keycode, std::uint16_t mask);
        [[nodiscard]] bool release(Chord chord, std::uint16_t keycode);
        void cancel() noexcept { held_ = 0; }

    private:
        unsigned held_ = 0;
    };

    /// Called from the hook thread when the chord fires. Marshal it onto the
    /// GUI thread, exactly like StatusCallback.
    using ShortcutCallback = std::function<void()>;

    HookService();
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    /// Constrain a scratch session before starting either worker thread.
    explicit HookService(windows::FocusTarget onlyTarget) : HookService() { onlyTarget_ = onlyTarget; }
    [[nodiscard]] bool acceptsWindowsTarget(windows::FocusTarget target) const noexcept
    {
        return target && (!onlyTarget_ || target == *onlyTarget_);
    }
#endif
    ~HookService();

    HookService(const HookService&)            = delete;
    HookService& operator=(const HookService&) = delete;

    /// Starts the hook thread. Returns false when permissions are missing; the
    /// status callback carries the reason.
    bool start();
    void stop();

    [[nodiscard]] bool   isRunning() const noexcept { return running_.load(); }
    [[nodiscard]] Status status() const;

    /// Master switch. When disabled the hook stays installed (so re-enabling is
    /// instant and needs no permission round-trip) but every event is passed
    /// straight through.
    void               setEnabled(bool enabled);
    [[nodiscard]] bool isEnabled() const noexcept { return enabled_.load(); }

    /// Swap the active rule engine. Safe to call at any time; the previous
    /// engine's word state is dropped.
    void setEngine(EnginePtr engine);
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    struct WindowsRule {
        std::wstring image;
        EnginePtr engine;
    };
    void setWindowsEngines(EnginePtr defaultEngine, std::vector<WindowsRule> rules);
    static LanguageRuleEngine* engineForWindowsImage(const std::vector<WindowsRule>& rules,
                                                      std::wstring_view image, LanguageRuleEngine* fallback);
#endif

    void setStatusCallback(StatusCallback callback);

    /// The chord fires regardless of the master switch: turning the IME back
    /// on is one of the things it is for.
    void                 setShortcutCallback(ShortcutCallback callback);
    void                 setChord(Chord chord) { chord_.store(chord); }
    [[nodiscard]] Chord  chord() const noexcept { return chord_.load(); }

    /// Parse/print the chord for QSettings and QML. Unknown text is None.
    [[nodiscard]] static Chord       chordFromString(std::string_view text);
    [[nodiscard]] static const char* chordToString(Chord chord);
    [[nodiscard]] static const char* chordDisplayName(Chord chord);

    /// Entry point for libuiohook's C dispatch callback. Not part of the public
    /// API in spirit — it is public only so the C shim can reach it.
    static void dispatchTrampoline(void* uiohookEvent);

    /// Internal Windows hook bridge. True suppresses the physical event.
    bool dispatchWindowsKey(std::uintptr_t message, std::uintptr_t data);

    /// Access to the key mapper for layout overrides.
    KeyMapper&       keyMapper() noexcept { return mapper_; }
    const KeyMapper& keyMapper() const noexcept { return mapper_; }

private:
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    friend struct WindowsDeliveryReplay;
    static void translateWindowsText(KeyEvent& key, const wchar_t* text, int count) noexcept;
    bool selectWindowsTarget(windows::FocusTarget target, bool processAllowed, bool controlAllowed);
    bool processWindowsKey(const KeyEvent& key, std::uint64_t generation, std::wstring_view image,
                           std::uint16_t scanCode, bool extended);
#endif

    struct Edit {
        int            backspaces = 0;
        std::u32string text;
        std::uint16_t virtualKey = 0;
        std::uint64_t  generation = 0;
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
        windows::FocusTarget target{};
        bool waitForModifiers = false;
        std::uint16_t scanCode = 0;
        bool extended = false;
        bool shift = false;
#endif
    };

    void handleEvent(void* event);
    void handleKeyPressed(void* event);
    // Drop queued edits and their word state together. An injector cancel
    // must not erase a newer composition started by the hook thread.
    void resetEngineState(std::optional<std::uint64_t> expectedGeneration = std::nullopt);
    void resetEnginesLocked();

    /// Chord tracking is owned by the hook thread while it runs.
    void trackChordRelease(std::uint16_t keycode);
    void cancelChord() noexcept { shortcut_.cancel(); }

    bool enqueue(Edit edit, std::uint64_t generation);
    bool discardQueuedEdits(std::optional<std::uint64_t> expectedGeneration = std::nullopt);
    void injectorLoop();
    void hookLoop();
    void publish(State state, std::string message);

    KeyMapper                     mapper_;
    std::unique_ptr<TextInjector> injector_;

    // Configuration transitions invalidate the queue under the engine lock.
    // When both are needed, always take engineMutex_ before queueMutex_.
    mutable std::mutex engineMutex_;
    EnginePtr          engine_;

    std::atomic_bool enabled_{false};
    std::atomic_bool running_{false};
    std::atomic_bool stopRequested_{false};

    // --- modifier-only shortcut ---------------------------------------------
    std::atomic<Chord> chord_{Chord::None};
    ShortcutCallback   shortcutCallback_;
    ShortcutTracker    shortcut_;

    // --- "is this event one of mine?" ---------------------------------------
    //
    // `syntheticPending_` is the exact number of key presses the queued edits
    // will generate, decremented as they come back through the hook.
    //
    // It is exact — the injectors generate exactly the events the count
    // predicts — but "exact" is a property of code that can regress, and a
    // counter left one too high would silently eat one real keystroke after
    // every edit from then on. So the injector thread also clears it once the
    // queue has drained and the platform has had time to deliver, which turns
    // any drift into at most one lost keystroke instead of a permanent fault.
    //
    // Note what is deliberately *not* done here: blanket-ignoring every event
    // while an injection is in flight. That looks safer and is much worse —
    // during Vietnamese typing nearly every keystroke produces an edit, so the
    // ignore window would swallow a large fraction of real input and the
    // engine's idea of the screen would drift apart from the screen itself.
    std::atomic_int syntheticPending_{0};
    std::atomic_uint64_t editGeneration_{0};
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    std::optional<windows::FocusTarget> onlyTarget_;
    windows::FocusTarget captureTarget_;
    windows::FocusTarget imageTarget_;
    std::wstring targetImage_;
    std::vector<WindowsRule> windowsRules_;  // guarded by engineMutex_
    std::atomic_bool usesWindowsRules_{false};
    bool mayCaptureProcess_ = false;
    bool previousControlAllowed_ = false;
    std::atomic_uint32_t hookThreadId_{0};
#endif

    std::thread      hookThread_;
    std::thread      injectorThread_;
    std::atomic_bool injectorQuit_{false};

    std::mutex              queueMutex_;
    std::condition_variable queueCv_;
    std::deque<Edit>        queue_;

    mutable std::mutex statusMutex_;
    Status             status_;
    StatusCallback     statusCallback_;
};

} // namespace st
