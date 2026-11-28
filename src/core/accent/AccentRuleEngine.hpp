// SPDX-License-Identifier: MIT
#pragma once

#include "core/LanguageRuleEngine.hpp"
#include "core/accent/AccentLexicon.hpp"

#include <array>

namespace st {

class AccentRuleEngine final : public LanguageRuleEngine {
public:
    explicit AccentRuleEngine(accent::Language language) : language_(language) {}

    [[nodiscard]] std::string id() const override;
    [[nodiscard]] std::string displayName() const override;
    [[nodiscard]] std::string badge() const override;
    void reset() noexcept override;
    [[nodiscard]] EngineResult processKey(const KeyEvent& input) override;
    void applyOptions(const EngineOptions& options) override;
    [[nodiscard]] EngineOptions options() const override;

private:
    static constexpr std::size_t MaxKeys = 2 * accent::MaxWordLength;

    struct Rendered {
        std::u32string text;
        std::array<std::size_t, MaxKeys> rawEnds{};
    };

    [[nodiscard]] Rendered render(bool allowRestoration = true) const;
    [[nodiscard]] EngineResult replace(std::u32string next, const KeyEvent& key);

    accent::Language language_;
    char32_t prefix_ = U'`';
    bool restore_ = true;
    bool literal_ = false;
    bool overflow_ = false;
    std::u32string raw_;
    std::u32string emitted_;
};

} // namespace st
