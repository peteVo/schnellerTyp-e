// SPDX-License-Identifier: MIT
#pragma once

#include "core/LanguageRuleEngine.hpp"

#include <QString>
#include <optional>

namespace st {

inline constexpr qsizetype MaxTypingPreviewLength = 4096;

/// Only the current, bounded practice result and its own engine. Changing
/// the draft, profile or options starts a fresh replay.
class TypingPreview {
public:
    [[nodiscard]] QString replay(const QString& raw, EnginePtr engine);
    [[nodiscard]] bool supportsEdits() const;
    [[nodiscard]] std::optional<QString> edit(KeyKind command);

private:
    void apply(const EngineResult& result);
    [[nodiscard]] QString text() const;

    EnginePtr engine_;
    std::u32string visible_;
    bool truncated_ = false;
};

} // namespace st
