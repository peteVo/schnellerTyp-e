// SPDX-License-Identifier: MIT
#include "hook/platform/WindowsFocus.hpp"
#include "hook/platform/WindowsInputBatch.hpp"
#include "hook/HookService.hpp"
#include "hook/WindowsInputTag.hpp"
#include "core/RuleEngineRegistry.hpp"
#include "windows_probe_input.hpp"
#include "windows_probe_samples.hpp"

#include <uiohook.h>

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {

std::vector<INPUT> events;
int calls = 0;
bool partial = false;

UINT WINAPI scratchSender(UINT count, LPINPUT input, int size)
{
    ++calls;
    if (size != sizeof(INPUT))
        return 0;
    events.assign(input, input + count);
    return partial ? count - 1 : count;
}

} // namespace

namespace st {

// Drive the production target transitions, engines and FIFO on one thread.
// No hook, injector thread, OS focus query or keyboard input is involved.
struct WindowsDeliveryReplay {
    static KeyEvent translated(wchar_t c)
    {
        KeyEvent key;
        switch (c) {
        case L' ': key.kind = KeyKind::Space; key.character = U' '; break;
        case L'\b': key.kind = KeyKind::Backspace; break;
        case L'\n': key.kind = KeyKind::Enter; key.rawCode = VK_RETURN; break;
        case probe::kEndKey: key.kind = KeyKind::Navigation; key.rawCode = VK_END; break;
        case 0x1b: key.kind = KeyKind::Escape; break;
        case 0x16:
        case 0x1a:
            key = KeyEvent::character_(c == 0x16 ? U'v' : U'z');
            key.ctrl = key.alt = true;
            break;
        default: key = KeyEvent::character_(c, c >= L'A' && c <= L'Z'); break;
        }
        return key;
    }

    // Apply the FIFO to a string, never to the desktop. Every probe
    // character fits in one UTF-16 unit. End leaves the caret at the end.
    static bool replay(HookService& service, const probe::Sample& sample, bool delayed)
    {
        service.resetEngineState();
        std::u32string visible;
        const auto drain = [&] {
            std::size_t presses = 0;
            for (const auto& edit : service.queue_) {
                if (edit.target != service.captureTarget_ || edit.generation != service.editGeneration_.load()
                    || edit.backspaces < 0 || static_cast<std::size_t>(edit.backspaces) > visible.size())
                    return false;
                visible.resize(visible.size() - static_cast<std::size_t>(edit.backspaces));
                visible += edit.text;
                if (edit.virtualKey == VK_RETURN)
                    visible += U"\r\n";
                else if (edit.virtualKey && (edit.virtualKey != VK_END || !edit.extended))
                    return false;
                presses += static_cast<std::size_t>(edit.backspaces) + edit.text.size() + (edit.virtualKey != 0);
            }
            if (presses != static_cast<std::size_t>(service.syntheticPending_.load()))
                return false;
            service.queue_.clear();
            KBDLLHOOKSTRUCT tagged{};
            tagged.dwExtraInfo = kWindowsInputTag;
            for (std::size_t i = 0; i < presses; ++i)
                if (service.dispatchWindowsKey(WM_KEYDOWN, reinterpret_cast<std::uintptr_t>(&tagged)))
                    return false;
            return service.syntheticPending_.load() == 0;
        };
        for (const auto c : sample.raw) {
            const auto key = translated(c);
            const auto generation = service.editGeneration_.load();
            if (!service.processWindowsKey(key, generation, L"scratch.exe", 0, c == probe::kEndKey)) {
                if (key.kind == KeyKind::Backspace && !visible.empty())
                    visible.pop_back();
                else if (key.kind == KeyKind::Enter)
                    visible += U"\r\n";
                else if (!key.isChord() && (key.kind == KeyKind::Character || key.kind == KeyKind::Space))
                    visible += key.character;
            }
            if (!delayed && !drain())
                return false;
        }
        return drain() && std::equal(visible.begin(), visible.end(), sample.expected.begin(), sample.expected.end());
    }

    static void profiles(RuleEngineRegistry& registry, const auto& check)
    {
        HookService service;
        service.setEnabled(true);
        service.running_.store(true);
        check("fixed synthetic target", service.selectWindowsTarget({1, 2, 3, 4}, true, true));
        unsigned count = 0;
        for (const auto& mode : probe::kModes) {
            auto engine = registry.create(mode.engineId);
            check("registered probe engine", engine != nullptr);
            if (!engine)
                continue;
            if (mode.vni)
                engine->applyOptions({{"method", "vni"}});
            service.setWindowsEngines(std::move(engine), {});
            const auto verify = [&](const probe::Sample& sample) {
                for (bool delayed : {false, true}) {
                    if (!replay(service, sample, delayed)) {
                        std::printf("Probe scenario %u (%s)\n", count + 1, delayed ? "queued" : "immediate");
                        check("synthetic delivery of interactive probe sample", false);
                    }
                }
                ++count;
            };
            for (const auto& sample : probe::samplesFor(mode))
                verify(sample);
            if (mode.flag.empty()) {
                const auto [raw, expected] = probe::stressLine();
                verify({L"Mixed stress", raw, expected, 0});
            }
        }
        std::printf("%u synthetic scenarios in immediate and queued delivery\n", count);
        check("all probe scenarios replayed", std::size(probe::kModes) >= 12 && count >= 151);
        service.stop();
    }

    static void run(RuleEngineRegistry& registry, const auto& check)
    {
        HookService service;
        const windows::FocusTarget editor{1, 2, 3, 4};
        const windows::FocusTarget other{5, 6, 7, 8};
        const auto configure = [&] {
            std::vector<HookService::WindowsRule> rules;
            rules.push_back({L"editor.exe", registry.create("vi")});
            rules.push_back({L"literal.exe", nullptr});
            service.setWindowsEngines(registry.create("de"), std::move(rules));
        };
        configure();
        service.setEnabled(true);
        service.running_.store(true);
        const auto generation = [&] { return service.editGeneration_.load(); };
        const auto idle = [&] { return service.queue_.empty() && service.syntheticPending_.load() == 0; };
        const auto press = [&](KeyEvent key, std::uint64_t token) {
            return service.processWindowsKey(key, token, L"EDITOR.exe", 0, false);
        };
        const auto a = KeyEvent::character_(U'a');
        const auto typeA = [&] { return press(a, generation()); };
        check("eligible scratch editor", service.selectWindowsTarget(editor, true, true));

        // Hold one translated key across a configuration change. The first
        // fresh 'a' must not backspace over a character from the old session.
        const auto beforePause = generation();
        service.setEnabled(false);
        check("pause rejects late queue submissions", !service.enqueue({1, U"x"}, generation()) && idle());
        service.setEnabled(true);
        check("pause and resume cannot seed a new word with a late key",
              !press(a, beforePause) && !typeA() && idle());
        const auto beforeReload = generation();
        configure();
        check("a replaced rule cannot receive a stale key", !press(a, beforeReload) && !typeA() && idle());

        configure();
        const auto oldShortcut = generation();
        configure();
        check("the current rule can still compose after a reload", !typeA() && typeA()
              && service.queue_.size() == 1 && service.queue_.front().target == editor
              && service.queue_.front().backspaces == 1 && service.queue_.front().text == U"â"
              && service.syntheticPending_.load() == 2);
        auto shortcut = a;
        shortcut.ctrl = true;
        check("late Ctrl+A cannot cancel a newer replacement",
              !press(shortcut, oldShortcut) && service.queue_.size() == 1 && service.syntheticPending_.load() == 2);
        service.resetEngineState(oldShortcut);
        check("late delivery cancellation preserves a new composition",
              service.queue_.size() == 1 && service.syntheticPending_.load() == 2);
        check("a current Ctrl+A retires pending edits", !press(shortcut, generation()) && idle());
        check("rapid backspaces follow the replacement", !typeA() && typeA()
              && press(KeyEvent::of(KeyKind::Backspace), generation())
              && press(KeyEvent::of(KeyKind::Backspace), generation())
              && service.queue_.size() == 3 && service.queue_.back().backspaces == 1
              && service.syntheticPending_.load() == 4);
        check("switching targets retires the whole burst",
              service.selectWindowsTarget(other, true, true) && idle());
        check("a literal override accepts no edits",
              !service.processWindowsKey(a, generation(), L"literal.exe", 0, false)
              && !service.processWindowsKey(a, generation(), L"literal.exe", 0, false) && idle());
        check("returning to an editor starts fresh",
              service.selectWindowsTarget(editor, true, true) && !typeA() && typeA());
        // Simulate dequeuing a replacement and receiving both tagged key
        // pairs back through the same entry point as the Windows callback.
        if (!service.queue_.empty())
            service.queue_.pop_front();
        KBDLLHOOKSTRUCT tagged{};
        tagged.dwExtraInfo = kWindowsInputTag;
        const auto taggedPair = [&](DWORD vk) {
            tagged.vkCode = vk;
            const auto data = reinterpret_cast<std::uintptr_t>(&tagged);
            return !service.dispatchWindowsKey(WM_KEYDOWN, data) && !service.dispatchWindowsKey(WM_KEYUP, data);
        };
        check("tagged backspace counts only the press",
              taggedPair(VK_BACK) && service.syntheticPending_.load() == 1);
        check("tagged Unicode drains the count without starting a second edit",
              taggedPair(VK_PACKET) && idle() && service.captureTarget_ == editor);
        check("extra tagged events cannot underflow the counter", taggedPair(VK_PACKET) && idle());
        check("next physical press continues the original word", typeA() && !idle());
        check("password transition cancels the queued replacement",
              !service.selectWindowsTarget(editor, true, false) && idle());
        check("unprotected control cannot continue a prior composition",
              service.selectWindowsTarget(editor, true, true) && !typeA() && typeA());
        check("inaccessible process cannot inherit queued edits",
              !service.selectWindowsTarget(other, false, true) && idle());
        check("missing focus cannot accept input", !service.selectWindowsTarget({}, true, true) && idle());
        const auto fromLayout = [](const wchar_t* text, int count) {
            KeyEvent key;
            HookService::translateWindowsText(key, text, count);
            return key;
        };
        const auto emoji = fromLayout(L"😀", 2);
        check("one layout scalar can span two units", emoji.kind == KeyKind::Character && emoji.character == U'😀');
        check("dead keys, controls, lone surrogates and multiple scalars stay with Windows",
              fromLayout(L"^", -1).kind == KeyKind::Other && fromLayout(L"", 0).kind == KeyKind::Other
              && fromLayout(L"\t", 1).kind == KeyKind::Other && fromLayout(L"😀", 1).kind == KeyKind::Other
              && fromLayout(L"\xdc00", 1).kind == KeyKind::Other && fromLayout(L"\xd800z", 2).kind == KeyKind::Other
              && fromLayout(L"ab", 2).kind == KeyKind::Other);
        check("supplementary character follows the replacement in the same target",
              service.selectWindowsTarget(editor, true, true) && !typeA() && typeA()
              && press(emoji, generation()) && service.queue_.size() == 2
              && service.queue_.back().text == U"😀" && service.queue_.back().backspaces == 0
              && service.syntheticPending_.load() == 4);
        service.queue_.clear();
        check("both surrogate packets drain before the next physical key",
              taggedPair(VK_BACK) && taggedPair(VK_PACKET) && taggedPair(VK_PACKET)
              && service.syntheticPending_.load() == 1 && taggedPair(VK_PACKET) && idle() && !typeA());
        // The mark closes an invalid Telex syllable. Restore raw "aae"
        // with its mark, then leave cluster deletion to the editor.
        check("decomposed text and one Backspace remain in order",
              typeA() && press(fromLayout(L"e", 1), generation()) && press(fromLayout(L"\u0301", 1), generation())
              && press(KeyEvent::of(KeyKind::Backspace), generation()) && service.queue_.size() == 4
              && service.queue_[1].text == U"e" && service.queue_[2].backspaces == 2
              && service.queue_[2].text == U"aae\u0301"
              && service.queue_.back().backspaces == 1 && service.queue_.back().text.empty()
              && service.syntheticPending_.load() == 10);
        check("canceling a mixed burst retires every UTF-16 unit",
              press(emoji, generation()) && service.syntheticPending_.load() == 12
              && service.selectWindowsTarget(other, true, true) && idle());
        service.resetEngineState();
        check("same-window change of control retires the pending edit",
              service.selectWindowsTarget(editor, true, true) && !typeA() && typeA()
              && service.selectWindowsTarget({1, 9, 3, 4}, true, true) && idle() && !typeA());
        service.stop();
        check("stop leaves no running service or pending presses", !service.isRunning() && idle());
    }
};

} // namespace st

int main()
{
    int failures = 0;
    const auto check = [&failures](const char* description, bool passed) {
        if (!passed) {
            std::printf("FAIL: %s\n", description);
            ++failures;
        }
    };

    using Chord = st::HookService::Chord;
    st::HookService::ShortcutTracker shortcut;
    shortcut.press(Chord::CtrlShift, VC_CONTROL_R, MASK_CTRL_R);
    shortcut.press(Chord::CtrlShift, VC_SHIFT_L, MASK_CTRL_R | MASK_SHIFT_L);
    check("bare Ctrl+Shift fires once on first release",
          shortcut.release(Chord::CtrlShift, VC_SHIFT_L) && !shortcut.release(Chord::CtrlShift, VC_CONTROL_R));
    shortcut.press(Chord::CtrlAlt, VC_ALT_L, MASK_ALT_L);
    shortcut.press(Chord::CtrlAlt, VC_CONTROL_L, MASK_ALT_L | MASK_CTRL_L);
    check("left Alt and Ctrl work in reverse order", shortcut.release(Chord::CtrlAlt, VC_ALT_L));
    shortcut.press(Chord::CtrlAlt, VC_CONTROL_L, MASK_CTRL_L);
    shortcut.press(Chord::CtrlAlt, VC_ALT_R, MASK_CTRL_L | MASK_ALT_R);
    check("AltGr with synthetic Ctrl never cycles profiles",
          !shortcut.release(Chord::CtrlAlt, VC_ALT_R) && !shortcut.release(Chord::CtrlAlt, VC_CONTROL_L));
    shortcut.press(Chord::AltShift, VC_ALT_L, MASK_ALT_L);
    shortcut.press(Chord::AltShift, VC_SHIFT_R, MASK_ALT_L | MASK_SHIFT_R);
    shortcut.press(Chord::AltShift, VC_CONTROL_R, MASK_ALT_L | MASK_SHIFT_R | MASK_CTRL_R);
    check("extra modifiers cancel an armed chord", !shortcut.release(Chord::AltShift, VC_SHIFT_R));
    shortcut.press(Chord::CtrlShift, VC_CONTROL_L, MASK_CTRL_L);
    shortcut.press(Chord::CtrlShift, VC_SHIFT_L, MASK_CTRL_L | MASK_SHIFT_L);
    shortcut.press(Chord::CtrlShift, VC_T, MASK_CTRL_L | MASK_SHIFT_L);
    check("application shortcuts do not change the language", !shortcut.release(Chord::CtrlShift, VC_CONTROL_L));
    shortcut.press(Chord::CtrlShift, VC_CONTROL_L, MASK_CTRL_L);
    shortcut.cancel();
    shortcut.press(Chord::CtrlShift, VC_SHIFT_L, MASK_CTRL_L | MASK_SHIFT_L);
    check("presses cannot span a focus change", !shortcut.release(Chord::CtrlShift, VC_SHIFT_L));
    shortcut.press(Chord::CtrlAlt, VC_CONTROL_L, MASK_CTRL_L);
    shortcut.press(Chord::CtrlAlt, VC_ALT_L, MASK_CTRL_L | MASK_ALT_L);
    shortcut.cancel();
    check("changing target before release cancels the shortcut", !shortcut.release(Chord::CtrlAlt, VC_CONTROL_L));
    shortcut.press(Chord::AltShift, VC_SHIFT_L, MASK_SHIFT_L);
    shortcut.press(Chord::AltShift, VC_ALT_L, MASK_SHIFT_L | MASK_ALT_L);
    check("Alt+Shift can be armed after cancellation", shortcut.release(Chord::AltShift, VC_ALT_L));

    st::KeyMapper mapper;
    const auto y = st::KeyMapper::keycodeFromName("VC_Y");
    const auto readLayout = [&] {
        for (int i = 0; i < 10000; ++i) {
            const auto value = mapper.fromPressed(y, 0).character;
            if (value != U'y' && value != U'z')
                return false;
        }
        return true;
    };
    std::thread reload([&] {
        for (int i = 0; i < 1000; ++i) {
            mapper.replaceOverrides({{y, {U'z', U'Z'}}});
            mapper.replaceOverrides({});
        }
    });
    const bool validLayout = readLayout();
    reload.join();
    check("concurrent layout swaps return complete mappings", validLayout && !mapper.overrideFor(y));

    mapper.setCapsLock(false);
    mapper.updateCapsLock(true);
    for (int i = 0; i < 21; ++i)
        mapper.updateCapsLock(true);
    mapper.updateCapsLock(false);
    check("Caps Lock repeats toggle once even without an intervening character",
          mapper.fromPressed(y, 0).character == U'Y' && mapper.fromPressed(y, MASK_SHIFT_L).character == U'y');
    mapper.replaceOverrides({{y, {U'z', U'Z'}}});
    check("lock persists when the active keyboard mapping changes", mapper.fromPressed(y, 0).character == U'Z');
    mapper.setCapsLock(true, true);
    mapper.updateCapsLock(true);
    check("starting with a held lock key does not toggle twice", mapper.capsLock());
    mapper.updateCapsLock(false);
    mapper.updateCapsLock(true);
    mapper.updateCapsLock(false);
    check("the next complete press turns the lock off", mapper.fromPressed(y, 0).character == U'z');

    st::HookService stopped;
    stopped.setEnabled(true);
    KBDLLHOOKSTRUCT lockKey{};
    lockKey.vkCode = VK_CAPITAL;
    check("changing preferences alone cannot process keyboard input on a stopped service",
          !stopped.isRunning() && !stopped.dispatchWindowsKey(WM_KEYDOWN, reinterpret_cast<std::uintptr_t>(&lockKey))
          && !stopped.keyMapper().capsLock());

    // Hidden controls only. This test never acquires focus, starts a hook
    // or calls the real SendInput.
    const HWND parent = CreateWindowExW(0, L"STATIC", L"", WS_POPUP,
        0, 0, 100, 100, nullptr, nullptr, nullptr, nullptr);
    const HWND normal = parent ? CreateWindowExW(0, L"EDIT", L"", WS_CHILD,
        0, 0, 100, 20, parent, nullptr, nullptr, nullptr) : nullptr;
    const HWND sensitive = parent ? CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_PASSWORD,
        0, 20, 100, 20, parent, nullptr, nullptr, nullptr) : nullptr;
    check("hidden edit controls created", normal && sensitive);
    check("ordinary Win32 edit metadata is accepted",
          st::windows::mayEditControl(reinterpret_cast<std::uintptr_t>(normal)));
    check("password-style control is excluded",
          !st::windows::mayEditControl(reinterpret_cast<std::uintptr_t>(sensitive)));
    if (normal) {
        SetWindowLongPtrW(normal, GWL_STYLE, GetWindowLongPtrW(normal, GWL_STYLE) | ES_PASSWORD);
        check("password style change is detected without a focus change",
              !st::windows::mayEditControl(reinterpret_cast<std::uintptr_t>(normal)));
    }
    check("missing control and own process cannot be used",
          !st::windows::mayEditControl(0) && !st::windows::mayDeliverToProcess(GetCurrentProcessId())
          && !st::windows::mayDeliverToProcess(0));
    check("standard integrity can deliver to the same or lower integrity",
          st::windows::mayDeliverAtIntegrity(SECURITY_MANDATORY_MEDIUM_RID, SECURITY_MANDATORY_MEDIUM_RID)
          && st::windows::mayDeliverAtIntegrity(SECURITY_MANDATORY_MEDIUM_RID, SECURITY_MANDATORY_LOW_RID));
    check("higher integrity targets and elevated capture are excluded",
          !st::windows::mayDeliverAtIntegrity(SECURITY_MANDATORY_MEDIUM_RID, SECURITY_MANDATORY_HIGH_RID)
          && !st::windows::mayDeliverAtIntegrity(SECURITY_MANDATORY_HIGH_RID, SECURITY_MANDATORY_MEDIUM_RID));
    const st::windows::FocusTarget first{1, 2, 3, 4};
    const st::HookService restricted(first);
    check("probe binds only the original window, field, process and thread",
          restricted.acceptsWindowsTarget(first) && !restricted.acceptsWindowsTarget({})
          && !restricted.acceptsWindowsTarget({9, 2, 3, 4}) && !restricted.acceptsWindowsTarget({1, 9, 3, 4})
          && !restricted.acceptsWindowsTarget({1, 2, 9, 4}) && !restricted.acceptsWindowsTarget({1, 2, 3, 9}));
    const st::HookService unknown(st::windows::FocusTarget{});
    check("missing scratch target cannot broaden capture",
          !unknown.acceptsWindowsTarget(first) && !unknown.acceptsWindowsTarget({}));
    check("ordinary hook still permits different valid targets for eligibility checks",
          stopped.acceptsWindowsTarget(first) && stopped.acceptsWindowsTarget({5, 6, 7, 8})
          && !stopped.acceptsWindowsTarget({}));
    check("same-window edits still require the same control and process",
          first != st::windows::FocusTarget{1, 5, 3, 4} && first != st::windows::FocusTarget{1, 2, 6, 4}
          && !st::windows::FocusTarget{1, 0, 3, 4});
    if (parent)
        DestroyWindow(parent);

    check("Windows image comparisons are case-insensitive but exact",
          st::windows::sameImageName(L"Éditeur.exe", L"éditeur.EXE")
          && !st::windows::sameImageName(L"éditeur.exe", L"éditeur-copy.exe"));
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    st::WindowsDeliveryReplay::run(registry, check);
    st::WindowsDeliveryReplay::profiles(registry, check);
    auto fallback = registry.create("auto");
    std::vector<st::HookService::WindowsRule> rules;
    rules.push_back({L"editor.exe", registry.create("es")});
    rules.push_back({L"private.exe", nullptr});
    check("matched app mode overrides the default",
          st::HookService::engineForWindowsImage(rules, L"EDITOR.EXE", fallback.get()) == rules.front().engine.get());
    check("literal rule and inaccessible image bypass edits",
          !st::HookService::engineForWindowsImage(rules, L"private.exe", fallback.get())
          && !st::HookService::engineForWindowsImage(rules, L"", fallback.get()));
    check("known unmatched executable uses the default",
          st::HookService::engineForWindowsImage(rules, L"editor-copy.exe", fallback.get()) == fallback.get());
    rules.push_back({L"Editor.exe", registry.create("fr")});
    check("malformed duplicate rules bypass edits",
          !st::HookService::engineForWindowsImage(rules, L"editor.exe", fallback.get()));

    st::windows::sendReplacement(1, U"😀é", scratchSender);
    check("backspace and complete replacement use one batch", calls == 1 && events.size() == 8);
    if (events.size() == 8) {
        check("backspace pair precedes Unicode", events[0].ki.wVk == VK_BACK
              && !(events[0].ki.dwFlags & KEYEVENTF_KEYUP) && (events[1].ki.dwFlags & KEYEVENTF_KEYUP)
              && events[2].ki.wScan == 0xd83d && events[4].ki.wScan == 0xde00
              && events[6].ki.wScan == 0x00e9);
        check("full down/up sequence is tagged and has the expected Unicode flags",
              std::all_of(events.begin(), events.end(), [](const INPUT& event) {
                  return event.type == INPUT_KEYBOARD && event.ki.dwExtraInfo == st::kWindowsInputTag;
              })
              && (events[2].ki.dwFlags & KEYEVENTF_UNICODE) && (events[3].ki.dwFlags & KEYEVENTF_KEYUP)
              && (events[5].ki.dwFlags & KEYEVENTF_KEYUP) && (events[7].ki.dwFlags & KEYEVENTF_KEYUP));
    }
    st::windows::sendReplacement(0, {}, scratchSender);
    check("an empty edit does not send inputs", calls == 1);
    partial = true;
    bool rejected = false;
    try {
        st::windows::sendReplacement(1, U"x", scratchSender);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check("partial delivery is rejected without retry", rejected && calls == 2);
    partial = false;
    const auto queuedPair = [](WORD vk, WORD scan, bool extended, bool shift = false) {
        const int before = calls;
        if (!st::windows::sendQueuedKey({vk, scan, extended, shift}, shift, scratchSender))
            return false;
        const DWORD flags = extended ? KEYEVENTF_EXTENDEDKEY : 0u;
        return calls == before + 1 && events.size() == 2
            && std::all_of(events.begin(), events.end(), [=](const INPUT& event) {
                return event.type == INPUT_KEYBOARD && event.ki.dwExtraInfo == st::kWindowsInputTag
                    && event.ki.wVk == vk && event.ki.wScan == scan;
            })
            && events[0].ki.dwFlags == flags && events[1].ki.dwFlags == (flags | KEYEVENTF_KEYUP);
    };
    check("queued Enter retains the keypad distinction",
          queuedPair(VK_RETURN, 0x1c, false) && queuedPair(VK_RETURN, 0x1c, true));
    check("queued navigation retains the dedicated key distinction",
          queuedPair(VK_END, 0x4f, true) && queuedPair(VK_END, 0x4f, false));
    check("queued Tab remains unextended", queuedPair(VK_TAB, 0x0f, false));
    check("held Shift preserves backward focus and selection",
          queuedPair(VK_TAB, 0x0f, false, true) && queuedPair(VK_LEFT, 0x4b, true, true));
    const auto canceled = [](WORD vk, WORD scan, bool extended, bool shift) {
        const int before = calls;
        return !st::windows::sendQueuedKey({vk, scan, extended, shift}, !shift, scratchSender)
            && calls == before;
    };
    check("pressing Shift cannot turn queued Delete into Cut", canceled(VK_DELETE, 0x53, true, false));
    check("pressing Shift cannot turn queued Insert into Paste", canceled(VK_INSERT, 0x52, true, false));
    check("releasing Shift cancels a queued backward focus or selection command",
          canceled(VK_TAB, 0x0f, false, true) && canceled(VK_LEFT, 0x4b, true, true));
    const int beforePartial = calls;
    partial = true;
    rejected = false;
    try {
        (void)st::windows::sendQueuedKey({VK_LEFT, 0x4b, true, false}, false, scratchSender);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check("partial navigation delivery fails without retry", rejected && calls == beforePartial + 1);

    // The opt-in probe uses this same batch builder with a real focus check.
    // Simulate each possible partial Ctrl+Alt+V delivery without a global hook.
    const auto probeChord = [](UINT accepted, int focusChecksAllowed) {
        int checks = 0;
        std::vector<std::vector<INPUT>> batches;
        auto focus = [&] { return ++checks <= focusChecksAllowed; };
        auto sender = [&](UINT count, INPUT* input, int) {
            batches.emplace_back(input, input + count);
            return batches.size() == 1 ? accepted : count;
        };
        const auto result = probe::sendKey('V', 0, probe::Modifiers::CtrlAlt, focus, sender);
        if (focusChecksAllowed == 0)
            return result == probe::Result::FocusLost && batches.empty();
        const WORD keys[] = {VK_LCONTROL, VK_LMENU, 'V', 'V', VK_LMENU, VK_LCONTROL};
        if (batches.empty() || batches.front().size() != 6)
            return false;
        for (UINT i = 0; i < 6; ++i) {
            const auto& event = batches.front()[i];
            if (event.type != INPUT_KEYBOARD || event.ki.wVk != keys[i]
                || event.ki.dwFlags != (i < 3 ? 0u : KEYEVENTF_KEYUP))
                return false;
        }
        if (accepted == 6 || accepted == 0)
            return batches.size() == 1
                && result == (accepted ? probe::Result::Success : probe::Result::SendFailed);
        if (focusChecksAllowed == 1)
            return result == probe::Result::FocusLost && batches.size() == 1;
        const UINT held = accepted <= 3 ? accepted : 6 - accepted;
        if (result != probe::Result::SendFailed || batches.size() != 2 || batches.back().size() != held)
            return false;
        for (UINT i = 0; i < held; ++i) {
            const auto& event = batches.back()[i];
            if (event.ki.wVk != keys[held - i - 1] || event.ki.dwFlags != KEYEVENTF_KEYUP)
                return false;
        }
        return true;
    };
    check("probe checks focus before sending", probeChord(6, 0));
    check("probe batches a complete chord", probeChord(6, 1));
    check("probe never retries a rejected chord", probeChord(0, 1));
    for (UINT sent = 1; sent < 6; ++sent) {
        check("probe sends nothing after focus loss", probeChord(sent, 1));
        check("probe releases only its own unmatched presses", probeChord(sent, 2));
    }
    partial = false;
    const auto focused = [] { return true; };
    check("probe preserves Shift on both sides of a letter",
          probe::sendKey('A', 0, probe::Modifiers::Shift, focused, scratchSender) == probe::Result::Success
          && events.size() == 4 && events[0].ki.wVk == VK_SHIFT && events[1].ki.wVk == 'A'
          && events[2].ki.wVk == 'A' && events[2].ki.dwFlags == KEYEVENTF_KEYUP
          && events[3].ki.wVk == VK_SHIFT && events[3].ki.dwFlags == KEYEVENTF_KEYUP);
    check("probe preserves extended End on both edges",
          probe::sendKey(VK_END, KEYEVENTF_EXTENDEDKEY, probe::Modifiers::None, focused, scratchSender)
              == probe::Result::Success
          && events.size() == 2 && events[0].ki.dwFlags == KEYEVENTF_EXTENDEDKEY
          && events[1].ki.dwFlags == (KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP));
    std::printf("Windows delivery checks: %d failures\n", failures);
    return failures ? 1 : 0;
}
