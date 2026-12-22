// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace st::windows {

struct FocusTarget {
    std::uintptr_t foreground = 0;
    std::uintptr_t control = 0;
    std::uint32_t process = 0;
    std::uint32_t thread = 0;

    [[nodiscard]] explicit operator bool() const { return foreground && control && process && thread; }
    friend bool operator==(const FocusTarget&, const FocusTarget&) = default;
};

// All queries use public window metadata only and never read field contents.
[[nodiscard]] FocusTarget foregroundFocus();
[[nodiscard]] bool mayEditControl(std::uintptr_t control);
[[nodiscard]] bool mayDeliverToProcess(std::uint32_t process);
[[nodiscard]] bool mayDeliverAtIntegrity(std::uint32_t sender, std::uint32_t target);
[[nodiscard]] std::wstring processImageName(std::uint32_t process);
[[nodiscard]] bool sameImageName(std::wstring_view left, std::wstring_view right);

} // namespace st::windows
