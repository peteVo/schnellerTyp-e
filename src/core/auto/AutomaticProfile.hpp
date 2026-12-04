// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <string_view>

namespace st {

enum class AutoLanguage : unsigned {
    Literal = 0,
    English = 1 << 0,
    Vietnamese = 1 << 1,
    German = 1 << 2,
    French = 1 << 3,
    Spanish = 1 << 4,
};

constexpr AutoLanguage operator|(AutoLanguage left, AutoLanguage right) noexcept
{
    return static_cast<AutoLanguage>(static_cast<unsigned>(left) | static_cast<unsigned>(right));
}

enum class AutoPolicy { VietnameseFirst, European, VietnameseFirstWithEuropeanFallback };

struct AutomaticProfile {
    std::string_view id;
    std::string_view label;
    std::string_view badge;
    AutoLanguage languages;
    AutoPolicy policy;
    bool experimental = false;

    [[nodiscard]] constexpr bool includes(AutoLanguage language) const noexcept
    {
        return (static_cast<unsigned>(languages) & static_cast<unsigned>(language)) != 0;
    }

    [[nodiscard]] constexpr bool usesEuropeanTokens() const noexcept
    {
        return policy != AutoPolicy::VietnameseFirst;
    }
};

inline constexpr AutomaticProfile VietnameseEnglishGerman{
    "auto", "Automatic", "AUTO",
    AutoLanguage::Vietnamese | AutoLanguage::English | AutoLanguage::German, AutoPolicy::VietnameseFirst};
inline constexpr AutomaticProfile VietnameseEnglish{
    "auto-vi-en", "Automatic (Vietnamese + English)", "VI+EN",
    AutoLanguage::Vietnamese | AutoLanguage::English, AutoPolicy::VietnameseFirst};
inline constexpr AutomaticProfile GermanEnglish{
    "auto-de-en", "Automatic (English + German)", "DE+EN",
    AutoLanguage::German | AutoLanguage::English, AutoPolicy::European};
inline constexpr AutomaticProfile FrenchEnglish{
    "auto-fr-en", "Automatic (English + French)", "FR+EN",
    AutoLanguage::French | AutoLanguage::English, AutoPolicy::European};
inline constexpr AutomaticProfile SpanishEnglish{
    "auto-es-en", "Automatic (English + Spanish)", "ES+EN",
    AutoLanguage::Spanish | AutoLanguage::English, AutoPolicy::European};
inline constexpr AutomaticProfile European{
    "auto-european", "Automatic (European)", "EU",
    AutoLanguage::English | AutoLanguage::German | AutoLanguage::French | AutoLanguage::Spanish,
    AutoPolicy::European};
inline constexpr AutomaticProfile Multilingual{
    "auto-multilingual", "Automatic (all five, experimental)", "MULTI",
    AutoLanguage::Vietnamese | European.languages, AutoPolicy::VietnameseFirstWithEuropeanFallback, true};

inline constexpr std::array AutomaticProfiles{VietnameseEnglishGerman, VietnameseEnglish,
    GermanEnglish, FrenchEnglish, SpanishEnglish, European, Multilingual};

[[nodiscard]] constexpr const AutomaticProfile* automaticProfile(std::string_view id) noexcept
{
    for (const auto& profile : AutomaticProfiles)
        if (profile.id == id)
            return &profile;
    return nullptr;
}

} // namespace st
