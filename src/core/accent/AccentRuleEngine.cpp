// SPDX-License-Identifier: MIT
#include "core/accent/AccentRuleEngine.hpp"

#include "core/Unicode.hpp"

#include <algorithm>
#include <iterator>

namespace st {
namespace {

bool boundary(char32_t character) noexcept
{
    return std::u32string_view(U"\"(){}[]<>«»“”„–—\u00a0\u202f").find(character)
        != std::u32string_view::npos;
}

bool spanishOpeningMark(accent::Language language, char32_t character) noexcept
{
    return language == accent::Language::Spanish && (character == U'¿' || character == U'¡');
}

std::size_t elisionLength(std::u32string_view token)
{
    const auto separator = token.find_first_of(U"'’");
    if (separator == std::u32string_view::npos)
        return 0;
    auto prefix = std::u32string(token.substr(0, separator));
    std::transform(prefix.begin(), prefix.end(), prefix.begin(), unicode::toLowerAscii);
    constexpr std::u32string_view prefixes[] = {
        U"c", U"d", U"j", U"l", U"m", U"n", U"s", U"t", U"qu", U"jusqu", U"lorsqu",
        U"puisqu", U"presqu"
    };
    return std::find(std::begin(prefixes), std::end(prefixes), prefix) == std::end(prefixes)
        ? 0 : separator + 1;
}

EngineResult endPreedit() noexcept
{
    EngineResult result;
    result.preedit = PreeditAction::Commit;
    return result;
}

} // namespace

std::string AccentRuleEngine::id() const
{
    return language_ == accent::Language::French ? "fr" : "es";
}

std::string AccentRuleEngine::displayName() const
{
    return language_ == accent::Language::French ? "French" : "Spanish";
}

std::string AccentRuleEngine::badge() const
{
    return language_ == accent::Language::French ? "FR" : "ES";
}

void AccentRuleEngine::reset() noexcept
{
    raw_.clear();
    emitted_.clear();
    literal_ = false;
    overflow_ = false;
}

void AccentRuleEngine::applyOptions(const EngineOptions& options)
{
    if (const auto field = options.find("composePrefix"); field != options.end())
        prefix_ = field->second == "~" ? U'~' : U'`';
    if (const auto field = options.find("restoreAccents"); field != options.end())
        restore_ = field->second != "false" && field->second != "0";
    reset();
}

EngineOptions AccentRuleEngine::options() const
{
    return {{"composePrefix", std::string(1, static_cast<char>(prefix_))},
            {"restoreAccents", restore_ ? "true" : "false"}};
}

AccentRuleEngine::Rendered AccentRuleEngine::render(bool allowRestoration) const
{
    Rendered result;
    result.text.reserve(raw_.size());
    const std::u32string_view raw(raw_);
    bool explicitCompose = false;
    std::size_t openingMarkKeys = 0;
    for (std::size_t index = 0; index < raw.size();) {
        const auto match = literal_ ? accent::ComposeMatch{}
                                   : accent::compose(language_, raw.substr(index), prefix_);
        const auto character = match.keys ? match.character : raw[index];
        index += match.keys ? match.keys : 1;
        if (result.text.empty() && spanishOpeningMark(language_, character))
            openingMarkKeys = index;
        else
            explicitCompose |= match.keys != 0;
        result.rawEnds[result.text.size()] = index;
        result.text.push_back(character);
    }
    if (!allowRestoration || !restore_ || literal_ || explicitCompose)
        return result;

    // A final period or colon can be punctuation in prose. Keep the token
    // pending so subsequent path or domain characters can restore its raw form.
    const auto token = raw.substr(openingMarkKeys);
    const auto last = token.find_last_not_of(U".,:;!?");
    if (last == std::u32string_view::npos)
        return result;
    const auto start = language_ == accent::Language::French ? elisionLength(token) : 0;
    const auto ascii = token.substr(start, last + 1 - start);
    const auto candidates = accent::lookup(language_, ascii);
    if (!candidates.confident())
        return result;
    auto word = accent::matchCase(ascii, candidates.accented);
    if (word.empty())
        return result;
    const auto visibleStart = start + (openingMarkKeys > 0 ? 1 : 0);
    result.text.replace(visibleStart, ascii.size(), word);
    std::size_t rawEnd = start + openingMarkKeys;
    for (std::size_t index = visibleStart; index < result.text.size(); ++index) {
        rawEnd += accent::foldedWidth(result.text[index]);
        result.rawEnds[index] = rawEnd;
    }
    return result;
}

EngineResult AccentRuleEngine::replace(std::u32string next, const KeyEvent& key)
{
    auto passthrough = emitted_;
    if (key.kind == KeyKind::Character)
        passthrough += key.character;
    if (key.kind == KeyKind::Backspace && !passthrough.empty())
        passthrough.pop_back();
    EngineResult result;
    if (next != passthrough) {
        const auto common = unicode::commonPrefix(emitted_, next);
        result = EngineResult::edit(static_cast<int>(emitted_.size() - common), next.substr(common));
    }
    emitted_ = std::move(next);
    return result;
}

EngineResult AccentRuleEngine::processKey(const KeyEvent& input)
{
    const auto key = compositionKey(input);
    if (key.kind == KeyKind::Modifier)
        return {};
    const bool escape = key.kind == KeyKind::Escape && !key.isChord() && !key.shift && !key.altGr;
    if (key.kind == KeyKind::UndoComposition || escape) {
        if (raw_.empty() || literal_ || (!escape && raw_ == emitted_)) {
            reset();
            return {};
        }
        literal_ = true;
        const auto result = replace(raw_, key);
        return result.handled ? result : EngineResult::swallow();
    }
    if (key.altGr) {
        EngineResult result;
        const bool technical = key.kind == KeyKind::Character
            && std::u32string_view(U"@\\/_:=+%#&.").find(key.character) != std::u32string_view::npos;
        if (technical && !raw_.empty()) {
            // Native preedit can restore the raw token before the app receives
            // the real AltGr key. The hook leaves this chord to the app.
            result = replace(render(false).text, KeyEvent::of(KeyKind::Other));
            result.handled = false;
        }
        reset();
        overflow_ = technical;
        result.preedit = PreeditAction::FinishAndForward;
        return result;
    }
    if (key.isChord() || (key.kind != KeyKind::Character && key.kind != KeyKind::Backspace)) {
        reset();
        return endPreedit();
    }
    if (key.kind == KeyKind::Backspace) {
        if (raw_.empty())
            return {};
        const auto rendered = render();
        const auto size = rendered.text.size();
        raw_.resize(size > 1 ? rendered.rawEnds[size - 2] : 0);
        if (raw_.empty())
            literal_ = false;
        return replace(render().text, key);
    }
    // An opening delimiter after a bare identifier is also used in calls,
    // subscripts and generic types. Let that token roll back to its raw text.
    const bool attachedDelimiter = !raw_.empty() && unicode::isAsciiAlpha(raw_.back())
        && std::u32string_view(U"([{<").find(key.character) != std::u32string_view::npos;
    if (boundary(key.character) && !attachedDelimiter) {
        reset();
        return endPreedit();
    }
    if (raw_.size() == MaxKeys) {
        reset();
        overflow_ = true;
    }
    if (overflow_)
        return endPreedit();
    raw_ += key.character;
    auto result = replace(render().text, key);
    if (key.character > 127 && key.character != U'’' && !accent::isAccentLetter(key.character)
        && !spanishOpeningMark(language_, key.character)) {
        // External text may contain a grapheme the client deletes as a unit.
        // Release the buffer before any subsequent Backspace can turn into
        // multiple synthetic deletes against that grapheme.
        reset();
        overflow_ = true;
        result.preedit = PreeditAction::Commit;
    }
    return result;
}

} // namespace st
