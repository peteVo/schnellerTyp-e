// SPDX-License-Identifier: MIT
#include "core/accent/AccentLexicon.hpp"

#include "core/Unicode.hpp"

#include <algorithm>
#include <array>
#include <span>

namespace st::accent {
namespace {

struct Accent {
    char32_t mnemonic;
    char32_t base;
    char32_t lower;
    char32_t upper;
};

constexpr std::array french{
    Accent{U'\'', U'e', U'é', U'É'},
    Accent{U'g', U'e', U'è', U'È'}, Accent{U'g', U'a', U'à', U'À'},
    Accent{U'g', U'u', U'ù', U'Ù'},
    Accent{U'^', U'a', U'â', U'Â'}, Accent{U'^', U'e', U'ê', U'Ê'},
    Accent{U'^', U'i', U'î', U'Î'}, Accent{U'^', U'o', U'ô', U'Ô'},
    Accent{U'^', U'u', U'û', U'Û'},
    Accent{U':', U'a', U'ä', U'Ä'}, Accent{U':', U'e', U'ë', U'Ë'},
    Accent{U':', U'i', U'ï', U'Ï'}, Accent{U':', U'o', U'ö', U'Ö'},
    Accent{U':', U'u', U'ü', U'Ü'}, Accent{U':', U'y', U'ÿ', U'Ÿ'},
    Accent{U',', U'c', U'ç', U'Ç'},
    Accent{U'&', U'o', U'œ', U'Œ'}, Accent{U'&', U'a', U'æ', U'Æ'},
};

constexpr std::array spanish{
    Accent{U'\'', U'a', U'á', U'Á'}, Accent{U'\'', U'e', U'é', U'É'},
    Accent{U'\'', U'i', U'í', U'Í'}, Accent{U'\'', U'o', U'ó', U'Ó'},
    Accent{U'\'', U'u', U'ú', U'Ú'}, Accent{U':', U'u', U'ü', U'Ü'},
    Accent{U'~', U'n', U'ñ', U'Ñ'},
};

struct AccentEntry {
    std::string_view key;
    std::string_view spelling; // Empty for the exact unaccented spelling.
    int score;
};

using namespace std::string_view_literals;
#include "core/accent/FrequencyData.inc"

std::span<const Accent> inventory(Language language) noexcept
{
    if (language == Language::French)
        return french;
    return spanish;
}

std::span<const AccentEntry> dictionary(Language language) noexcept
{
    if (language == Language::French)
        return kFrenchWords;
    return kSpanishWords;
}

const Accent* byAccent(char32_t lower) noexcept
{
    for (const auto language : {Language::French, Language::Spanish})
        for (const auto& entry : inventory(language))
            if (entry.lower == lower)
                return &entry;
    return nullptr;
}

} // namespace

ComposeMatch compose(Language language, std::u32string_view keys, char32_t prefix) noexcept
{
    if (keys.size() < 2 || keys[0] != prefix)
        return {};
    if (keys[1] == prefix)
        return {prefix, 2};
    if (language == Language::Spanish) {
        if (keys[1] == U'?') return {U'¿', 2};
        if (keys[1] == U'!') return {U'¡', 2};
    }
    if (keys.size() < 3)
        return {};
    auto mnemonic = unicode::toLowerAscii(keys[1]);
    if (language == Language::Spanish && prefix == U'~' && mnemonic == U'n')
        mnemonic = U'~'; // Reserve doubled prefixes for literal input.
    const auto base = unicode::toLowerAscii(keys[2]);
    for (const auto& entry : inventory(language))
        if (entry.mnemonic == mnemonic && entry.base == base)
            return {unicode::isAsciiUpper(keys[2]) ? entry.upper : entry.lower, 3};
    return {};
}

bool Candidates::confident() const noexcept
{
    // The absolute floor and margin keep sparse forms and close homographs
    // literal. Frequencies are Zipf scores multiplied by 100.
    return accentScore >= 325 && accentScore - std::max(rawScore, runnerUp) >= 85;
}

Candidates lookup(Language language, std::u32string_view ascii, bool includeContext) noexcept
{
    if (ascii.empty() || ascii.size() > MaxWordLength)
        return {};
    std::array<char, MaxWordLength> buffer{};
    for (std::size_t index = 0; index < ascii.size(); ++index) {
        if (!unicode::isAsciiAlpha(ascii[index]))
            return {};
        buffer[index] = static_cast<char>(unicode::toLowerAscii(ascii[index]));
    }
    const std::string_view key(buffer.data(), ascii.size());
    auto words = dictionary(language);
    auto entry = std::ranges::lower_bound(words, key, {}, &AccentEntry::key);
    Candidates result;
    if (includeContext && (entry == words.end() || entry->key != key)) {
        words = language == Language::French ? std::span<const AccentEntry>(kFrenchContextWords)
                                             : std::span<const AccentEntry>(kSpanishContextWords);
        entry = std::ranges::lower_bound(words, key, {}, &AccentEntry::key);
        result.contextOnly = entry != words.end() && entry->key == key;
    }
    if (entry == words.end() || entry->key != key)
        return result;
    if (entry->spelling.empty()) {
        result.rawScore = entry->score;
        ++entry;
    }
    if (entry != words.end() && entry->key == key) {
        result.accented = entry->spelling;
        result.accentScore = entry->score;
        ++entry;
        if (entry != words.end() && entry->key == key) {
            result.runnerUp = entry->score;
            result.runnerUpSpelling = entry->spelling;
        }
    }
    return result;
}

std::size_t foldedWidth(char32_t character) noexcept
{
    return character == U'œ' || character == U'Œ' || character == U'æ' || character == U'Æ' ? 2 : 1;
}

int spellingScore(Language language, std::u32string_view lowercase)
{
    if (lowercase.empty() || lowercase.size() > MaxWordLength)
        return 0;
    std::u32string folded;
    for (const auto c : lowercase) {
        if (unicode::isAsciiAlpha(c)) {
            folded.push_back(c);
        } else if (const auto* mark = byAccent(c)) {
            folded.push_back(mark->base);
            if (foldedWidth(c) == 2)
                folded.push_back(U'e');
        } else {
            return 0;
        }
    }
    const auto forms = lookup(language, folded);
    const auto spelling = unicode::toUtf8(lowercase);
    if (forms.accented == spelling)
        return forms.accentScore;
    return forms.runnerUpSpelling == spelling ? forms.runnerUp : 0;
}

bool isAccentLetter(char32_t character) noexcept
{
    for (const auto language : {Language::French, Language::Spanish})
        for (const auto& entry : inventory(language))
            if (entry.lower == character || entry.upper == character)
                return true;
    return false;
}

bool isFrenchElisionPrefix(std::u32string_view text) noexcept
{
    constexpr std::array<std::u32string_view, 13> prefixes{
        U"c", U"d", U"j", U"l", U"m", U"n", U"s", U"t", U"qu", U"jusqu", U"lorsqu", U"puisqu", U"presqu",
    };
    return std::any_of(prefixes.begin(), prefixes.end(), [text](auto prefix) {
        return std::equal(text.begin(), text.end(), prefix.begin(), prefix.end(), [](char32_t key, char32_t expected) {
            return unicode::toLowerAscii(key) == expected;
        });
    });
}

std::size_t frenchElisionLength(std::u32string_view token) noexcept
{
    const auto separator = token.find_first_of(U"'’");
    return separator != std::u32string_view::npos && isFrenchElisionPrefix(token.substr(0, separator))
        ? separator + 1 : 0;
}

bool isTechnicalAltGr(char32_t character) noexcept
{
    return std::u32string_view(U"@\\/_:=+%#&.[]{}`").find(character) != std::u32string_view::npos;
}

std::u32string matchCase(std::u32string_view ascii, std::string_view spelling)
{
    if (spelling.empty())
        return {};
    std::u32string result;
    std::size_t index = 0;
    for (const auto character : unicode::fromUtf8(spelling)) {
        const auto width = foldedWidth(character);
        if (index + width > ascii.size())
            return {};
        const auto raw = ascii[index];
        const auto* accent = byAccent(character);
        const auto base = accent ? accent->base : character;
        if (unicode::toLowerAscii(raw) != base)
            return {};
        if (width == 2 && (unicode::toLowerAscii(ascii[index + 1]) != U'e'
                           || (!unicode::isAsciiUpper(raw) && unicode::isAsciiUpper(ascii[index + 1]))))
            return {};
        result.push_back(unicode::isAsciiUpper(raw)
                             ? (accent ? accent->upper : unicode::toUpperAscii(character))
                             : character);
        index += width;
    }
    return index == ascii.size() ? result : std::u32string{};
}

} // namespace st::accent
