// SPDX-License-Identifier: MIT
#pragma once

#include "core/LanguageRuleEngine.hpp"

#include <QString>

namespace st {

inline constexpr qsizetype MaxTypingPreviewLength = 4096;

/// Replay raw keys through a fresh engine without sending events to a client.
[[nodiscard]] QString previewTyping(const QString& raw, EnginePtr engine);

} // namespace st
