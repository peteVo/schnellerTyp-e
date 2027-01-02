// SPDX-License-Identifier: MIT
#pragma once

#include "core/auto/AutomaticProfile.hpp"
#include "core/german/GermanRuleEngine.hpp"
#include "core/vietnamese/VietnameseRuleEngine.hpp"

#include <set>
#include <vector>

namespace st {

/// Offline word-level selection. Complete Vietnamese candidates take priority
/// over English; established German context and explicit literal overrides are
/// preserved. Only the current word may be revised; a separator commits it.
class AutoRuleEngine final : public LanguageRuleEngine {
public:
    enum class Languages { VietnameseEnglishGerman, VietnameseEnglish };

    explicit AutoRuleEngine(Languages languages = Languages::VietnameseEnglishGerman);
    explicit AutoRuleEngine(const AutomaticProfile& profile);
    [[nodiscard]] std::string id() const override { return std::string(profile_.id); }
    [[nodiscard]] std::string displayName() const override { return std::string(profile_.label); }
    [[nodiscard]] std::string badge() const override { return std::string(profile_.badge); }
    [[nodiscard]] static bool isAutomatic(std::string_view id) { return automaticProfile(id) != nullptr; }

    void reset() noexcept override;
    EngineResult processKey(const KeyEvent& event) override;
    void applyOptions(const EngineOptions& options) override;
    [[nodiscard]] EngineOptions options() const override { return options_; }
    void setGermanExceptions(GermanRuleEngine::ExceptionTable exceptions);
    /// Replace visible text during native caret editing; prior raw keys remain undoable.
    EngineResult editWord(std::u32string text, std::size_t cursor, std::size_t previousCursor);
    [[nodiscard]] std::u32string literalWord() const;
    [[nodiscard]] const std::u32string& currentText() const noexcept { return emitted_; }
    [[nodiscard]] bool vietnameseOverride() const noexcept { return forcedVietnamese_; }

private:
    struct Candidate {
        std::u32string text;
        AutoLanguage language = AutoLanguage::Literal;
        int score = 0;
    };

    Candidate choose(bool final);
    Candidate chooseVietnameseFirst(std::u32string_view word, bool final);
    Candidate chooseEuropean(bool final);
    enum class Cue {
        None, SentenceStart, FrenchSubject, FrenchAuxiliary, FrenchPassive, FrenchContextPassive,
        FrenchDeterminer, FrenchPluralPassive, SharedArticle, SpanishDeterminer, SpanishModifier, SpanishReflexive,
        DisabledFrench, DisabledSpanish, DisabledGerman, DisabledFrenchOrSpanish, GermanAdjective,
        FrenchPhrase, SpanishPhrase, GermanPhrase, GermanConnector,
        DistinctiveFrench, DistinctiveSpanish, FrenchOrSpanishContext,
        FrenchContraction, SpanishContraction, FrenchObject, FrenchArticle, FrenchModifiedParticiple
    };
    enum class FunctionCue {
        None, FrenchPar, FrenchPreposition, FrenchCopula, FrenchPassiveLink, FrenchPluralArticle,
        FrenchSubject, FrenchClitic, FrenchFinite, FrenchArticleLink, FrenchFeminine, FrenchTout, FrenchAdverb,
        FrenchExpression, FrenchHave, GermanNounContext,
        SpanishCopula, SpanishCount, SpanishCountOrDegree, SpanishCardinal, SpanishSharedArticle,
        SpanishDegree, SpanishAdjective, SpanishSingularArticle, SpanishPluralArticle, SpanishSubject, SpanishNounSubject,
        SpanishConsonantSubject, SpanishNegatedSubject,
        SpanishNeuter, SpanishRelative, SpanishArticleRelative, SpanishRelativeClitic, SpanishLocation, SpanishContraction,
        SpanishFeminineArticle, SpanishInitialFeminine, SpanishInitialMasculine, SharedEn, SpanishLocativeArticle,
        SpanishSingularPossessive, SpanishInitialPossessive, SpanishPluralPossessive,
        DisabledWord, DisabledFrenchLink, DisabledSpanishLink, DisabledFrenchArticle, DisabledSpanishArticle
    };
    [[nodiscard]] FunctionCue nextFunctionCue(const Candidate& candidate) const;
    [[nodiscard]] bool spanishMasculineArticle() const;
    [[nodiscard]] bool spanishSubject() const;
    enum class Gender { Unknown, Masculine, Feminine };
    enum class SupportVerb { None, Faire, Lieu };
    [[nodiscard]] SupportVerb frenchSupportVerb(const Candidate& candidate) const;
    [[nodiscard]] Gender nextFrenchSubject(const Candidate& candidate, FunctionCue next) const;
    [[nodiscard]] FunctionCue frenchFunctionCue(const Candidate& candidate) const;
    [[nodiscard]] FunctionCue spanishFunctionCue(const Candidate& candidate) const;
    [[nodiscard]] Cue nextCue(const Candidate& candidate) const;
    [[nodiscard]] bool keepDisabledSpelling(std::u32string_view word, const Candidate& proposed) const;
    Candidate germanCandidate(std::u32string_view word, bool final);
    EngineResult processEuropeanCharacter(const KeyEvent& event);
    EngineResult finishWord(const KeyEvent& event);
    EngineResult replace(std::u32string text, char32_t natural = 0);
    void clearWord() noexcept;
    void remember(std::size_t cursor);
    struct Snapshot {
        std::u32string raw;
        std::u32string emitted;
        std::size_t cursor;
        bool literal, forcedVietnamese, vietnameseActive, learnable;
    };

    const AutomaticProfile profile_;
    VietnameseRuleEngine vietnamese_;
    GermanRuleEngine german_;
    EngineOptions options_;
    std::set<std::u32string> literalWords_;
    std::u32string raw_;
    std::u32string emitted_;
    AutoLanguage context_ = AutoLanguage::Literal;
    Cue cue_ = Cue::SentenceStart;
    FunctionCue functionCue_ = FunctionCue::None;
    Gender frenchSubject_ = Gender::Unknown;
    SupportVerb supportVerb_ = SupportVerb::None;
    bool literalArgument_ = false;
    bool literal_ = false;
    bool overflow_ = false;
    bool forcedVietnamese_ = false;
    bool vietnameseActive_ = false;
    bool learnable_ = true;
    char32_t literalClosing_ = 0;
    std::size_t literalDepth_ = 0;
    std::vector<Snapshot> history_;
};

} // namespace st
