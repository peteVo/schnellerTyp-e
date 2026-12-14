// SPDX-License-Identifier: MIT
#include "app/TypingPreview.hpp"

#include "core/Unicode.hpp"

#include <QList>

#include <algorithm>

namespace st {

QString previewTyping(const QString& raw, EnginePtr engine)
{
    const qsizetype limit = std::min(raw.size(), MaxTypingPreviewLength);
    const bool splitsPair = limit > 0 && limit < raw.size()
        && raw.at(limit - 1).isHighSurrogate() && raw.at(limit).isLowSurrogate();
    const QString input = raw.left(splitsPair ? limit - 1 : limit);
    if (!engine)
        return input;

    std::u32string visible;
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

        const EngineResult result = engine->processKey(event);
        if (result.handled) {
            const auto count = std::min<std::size_t>(
                visible.size(), static_cast<std::size_t>(std::max(0, result.backspaces)));
            visible.resize(visible.size() - count);
            visible += result.text;
        } else if (event.kind == KeyKind::Backspace) {
            if (!visible.empty())
                visible.pop_back();
        } else if (event.kind == KeyKind::Enter) {
            visible.push_back(U'\n');
        } else if (event.kind == KeyKind::Tab) {
            visible.push_back(U'\t');
        } else {
            visible.push_back(character);
        }
    }

    const std::string output = unicode::toUtf8(visible);
    return QString::fromUtf8(output.data(), static_cast<qsizetype>(output.size()));
}

} // namespace st
