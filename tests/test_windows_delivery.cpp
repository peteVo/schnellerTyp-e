// SPDX-License-Identifier: MIT
#include "hook/platform/WindowsFocus.hpp"
#include "hook/platform/WindowsInputBatch.hpp"
#include "hook/HookService.hpp"
#include "hook/WindowsInputTag.hpp"
#include "core/RuleEngineRegistry.hpp"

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
    const auto queuedPair = [](WORD vk, WORD scan, bool extended) {
        const int before = calls;
        st::windows::sendQueuedKey(vk, scan, extended, scratchSender);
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
    const int beforePartial = calls;
    partial = true;
    rejected = false;
    try {
        st::windows::sendQueuedKey(VK_LEFT, 0x4b, true, scratchSender);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check("partial navigation delivery fails without retry", rejected && calls == beforePartial + 1);
    std::printf("Windows delivery checks: %d failures\n", failures);
    return failures ? 1 : 0;
}
