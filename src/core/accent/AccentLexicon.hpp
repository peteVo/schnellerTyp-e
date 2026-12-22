// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace st::accent {

enum class Language { French, Spanish };
inline constexpr std::size_t MaxWordLength = 32;

struct ComposeMatch {
    char32_t character = 0;
    std::size_t keys = 0;
};

// An incomplete or invalid sequence has zero matched keys. Its visible
// spelling belongs to the caller until a complete sequence is recognized.
[[nodiscard]] ComposeMatch compose(Language language, std::u32string_view keys,
                                   char32_t prefix = U'`') noexcept;

struct Candidates {
    std::string_view accented; // Lowercase NFC spelling in the immutable UTF-8 table.
    int rawScore = 0;
    int accentScore = 0;
    int runnerUp = 0;
    std::string_view runnerUpSpelling;
    bool contextOnly = false;

    [[nodiscard]] bool confident() const noexcept;
};

[[nodiscard]] Candidates lookup(Language language, std::u32string_view ascii,
                                bool includeContext = false) noexcept;
/// Evidence for existing accents only. Never substitutes or rewrites user text.
[[nodiscard]] int spellingScore(Language language, std::u32string_view lowercase);
[[nodiscard]] std::u32string matchCase(std::u32string_view ascii, std::string_view spelling);
[[nodiscard]] std::size_t foldedWidth(char32_t character) noexcept;
[[nodiscard]] bool isAccentLetter(char32_t character) noexcept;
[[nodiscard]] bool isFrenchElisionPrefix(std::u32string_view text) noexcept;
[[nodiscard]] std::size_t frenchElisionLength(std::u32string_view token) noexcept;
[[nodiscard]] bool isTechnicalAltGr(char32_t character) noexcept;

} // namespace st::accent
