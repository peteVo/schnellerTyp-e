// SPDX-License-Identifier: MIT
#pragma once

#include <windows.h>

#include <string_view>

namespace st::windows {

using SendInputFunction = UINT (WINAPI*)(UINT, LPINPUT, int);

/// Submit one tagged replacement batch. An incomplete submission is an error
/// and cannot be safely retried after part of the edit may have been delivered.
void sendReplacement(int backspaces, std::u32string_view text, SendInputFunction send);

/// Preserve the hardware distinction between keypad and dedicated keys.
void sendQueuedKey(WORD vk, WORD scan, bool extended, SendInputFunction send);

} // namespace st::windows
