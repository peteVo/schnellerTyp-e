// SPDX-License-Identifier: MIT
//
// Windows injection backend.
//
// KEYEVENTF_UNICODE lets SendInput deliver an arbitrary UTF-16 unit without any
// keyboard-layout involvement, which is exactly what an IME needs: no layout
// has "ế" or "ß" on a key. Surrogate pairs are sent as two consecutive units,
// which is what the API expects.
//
// Caveats documented in BUILD.md:
//   * delivery is restricted to targets at the same or lower integrity.
//   * some games and remote-desktop clients read raw input (WM_INPUT / DirectX)
//     and ignore synthesised events entirely.

#include "hook/TextInjector.hpp"
#include "hook/WindowsInputTag.hpp"

#include "core/Unicode.hpp"
#include "hook/platform/WindowsInputBatch.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <vector>
#include <stdexcept>

namespace st {
namespace {

class WindowsInjector final : public TextInjector {
public:
    [[nodiscard]] bool        available() const override { return true; }
    [[nodiscard]] std::string backendName() const override { return "SendInput"; }

    void sendBackspaces(int count) override
    {
        applyEdit(count, {});
    }

    void sendText(const std::u32string& text) override
    {
        applyEdit(0, text);
    }

    void applyEdit(int backspaces, const std::u32string& text) override
    {
        windows::sendReplacement(backspaces, text, SendInput);
    }
};

INPUT makeUnicode(char16_t unit, bool keyUp)
{
    INPUT in{};
    in.type           = INPUT_KEYBOARD;
    in.ki.wVk         = 0;
    in.ki.wScan       = static_cast<WORD>(unit);
    in.ki.dwFlags     = KEYEVENTF_UNICODE | (keyUp ? KEYEVENTF_KEYUP : 0u);
    in.ki.time        = 0;
    in.ki.dwExtraInfo = kWindowsInputTag;
    return in;
}

INPUT makeVirtualKey(WORD vk, WORD scan, bool keyUp)
{
    INPUT in{};
    in.type           = INPUT_KEYBOARD;
    in.ki.wVk         = vk;
    in.ki.wScan       = scan;
    in.ki.dwFlags     = keyUp ? KEYEVENTF_KEYUP : 0u;
    in.ki.time        = 0;
    in.ki.dwExtraInfo = kWindowsInputTag;
    return in;
}

} // namespace

bool windows::sendQueuedKey(QueuedKey key, bool shiftDown, SendInputFunction send)
{
    // A delayed Delete or Insert can become Cut or Paste. Never synthesize
    // modifier transitions to compensate for the user's current Shift state.
    if (key.shift != shiftDown)
        return false;
    INPUT inputs[]{makeVirtualKey(key.vk, key.scan, false), makeVirtualKey(key.vk, key.scan, true)};
    if (key.extended)
        for (auto& input : inputs)
            input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    if (send(2, inputs, sizeof(INPUT)) != 2)
        throw std::runtime_error("Windows could not deliver a queued key. Capture failed.");
    return true;
}

void windows::sendReplacement(int backspaces, std::u32string_view text, SendInputFunction send)
{
    const auto utf16 = unicode::toUtf16(text);
    std::vector<INPUT> inputs;
    inputs.reserve((static_cast<std::size_t>(backspaces > 0 ? backspaces : 0) + utf16.size()) * 2);
    if (backspaces > 0) {
        const WORD scan = static_cast<WORD>(MapVirtualKeyW(VK_BACK, MAPVK_VK_TO_VSC));
        for (int i = 0; i < backspaces; ++i) {
            inputs.push_back(makeVirtualKey(VK_BACK, scan, false));
            inputs.push_back(makeVirtualKey(VK_BACK, scan, true));
        }
    }
    for (const char16_t unit : utf16) {
        inputs.push_back(makeUnicode(unit, false));
        inputs.push_back(makeUnicode(unit, true));
    }
    if (!inputs.empty() && send(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT)) != inputs.size())
        throw std::runtime_error("Windows did not finish delivering an edit. Capture failed.");
}

std::unique_ptr<TextInjector> createWindowsInjector()
{
    return std::make_unique<WindowsInjector>();
}

} // namespace st
