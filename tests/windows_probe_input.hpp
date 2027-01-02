// SPDX-License-Identifier: MIT
#pragma once

#include <windows.h>

namespace probe {

enum class Modifiers { None, Shift, CtrlAlt };
enum class Result { Success, FocusLost, CapsLockOn, ModifierHeld, UnsupportedKey, SendFailed };

// Each probe command is a single balanced batch. Never finish a chord in
// another application, even if the first submission was only partly accepted.
template<class HasFocus, class Sender>
Result sendKey(WORD key, DWORD flags, Modifiers modifiers, HasFocus hasFocus, Sender send)
{
    INPUT batch[6]{};
    UINT down = 0;
    const auto press = [&](WORD vk, DWORD keyFlags = 0) {
        INPUT& event = batch[down++];
        event.type = INPUT_KEYBOARD;
        event.ki.wVk = vk;
        event.ki.dwFlags = keyFlags;
    };
    if (modifiers == Modifiers::CtrlAlt) {
        press(VK_LCONTROL);
        press(VK_LMENU);
    } else if (modifiers == Modifiers::Shift) {
        press(VK_SHIFT);
    }
    press(key, flags);
    const UINT count = down * 2;
    for (UINT i = 0; i < down; ++i) {
        batch[count - 1 - i] = batch[i];
        batch[count - 1 - i].ki.dwFlags |= KEYEVENTF_KEYUP;
    }
    if (!hasFocus())
        return Result::FocusLost;
    const UINT sent = send(count, batch, sizeof(INPUT));
    if (sent == count)
        return Result::Success;
    if (sent > 0 && sent < count) {
        // Only release keys with a submitted down event and no matching up.
        const UINT held = sent <= down ? sent : count - sent;
        if (!hasFocus())
            return Result::FocusLost;
        send(held, batch + count - held, sizeof(INPUT));
    }
    return Result::SendFailed;
}

} // namespace probe
