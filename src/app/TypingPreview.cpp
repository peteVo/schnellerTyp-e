// SPDX-License-Identifier: MIT
#include "app/TypingPreview.hpp"

#include "core/Unicode.hpp"
#include "core/auto/AutomaticProfile.hpp"

#include <QList>

#include <algorithm>
#include <utility>

namespace st {

QString TypingPreview::replay(const QString& raw, EnginePtr engine)
{
    engine_ = std::move(engine);
    visible_.clear();
    truncated_ = raw.size() > MaxTypingPreviewLength;
    const qsizetype limit = std::min(raw.size(), MaxTypingPreviewLength);
    const bool splitsPair = limit > 0 && limit < raw.size()
        && raw.at(limit - 1).isHighSurrogate() && raw.at(limit).isLowSurrogate();
    const QString input = raw.left(splitsPair ? limit - 1 : limit);
    if (!engine_)
        return input;

    for (const uint value : input.toUcs4()) {
        const char32_t character = static_cast<char32_t>(value);
        KeyEvent event;
        switch (character) {
        case U'\b': event = KeyEvent::of(KeyKind::Backspace); break;
        case U' ': event = KeyEvent::of(KeyKind::Space); event.character = U' '; break;
        case U'\n':
        case U'\r': event = KeyEvent::of(KeyKind::Enter); break;
        case U'\t': event = KeyEvent::of(KeyKind::Tab); break;
        default: event = KeyEvent::character_(character); break;
        }

        const EngineResult result = engine_->processKey(event);
        if (result.handled) {
            apply(result);
        } else if (event.kind == KeyKind::Backspace) {
            if (!visible_.empty())
                visible_.pop_back();
        } else if (event.kind == KeyKind::Enter) {
            visible_.push_back(U'\n');
        } else if (event.kind == KeyKind::Tab) {
            visible_.push_back(U'\t');
        } else {
            visible_.push_back(character);
        }
    }
    return text();
}

bool TypingPreview::supportsEdits() const
{
    if (!engine_)
        return false;
    const auto id = engine_->id();
    return id == "fr" || id == "es" || automaticProfile(id);
}

std::optional<QString> TypingPreview::edit(KeyKind command)
{
    if (truncated_ || !supportsEdits()
        || (command != KeyKind::Escape && command != KeyKind::UndoComposition))
        return std::nullopt;
    const auto result = engine_->processKey(KeyEvent::of(command));
    if (!result.handled || result.isNoop())
        return std::nullopt;
    apply(result);
    return text();
}

void TypingPreview::apply(const EngineResult& result)
{
    const auto count = std::min<std::size_t>(
        visible_.size(), static_cast<std::size_t>(std::max(0, result.backspaces)));
    visible_.resize(visible_.size() - count);
    visible_ += result.text;
}

QString TypingPreview::text() const
{
    const std::string output = unicode::toUtf8(visible_);
    return QString::fromUtf8(output.data(), static_cast<qsizetype>(output.size()));
}

} // namespace st
