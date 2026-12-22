// SPDX-License-Identifier: MIT
#pragma once

#include "core/LanguageRuleEngine.hpp"
#include "core/auto/AutomaticProfile.hpp"
#include <optional>
#include <fcitx-config/configuration.h>
#include <fcitx-config/enum.h>

namespace st::fcitx5 {

enum class Mode {
    Automatic, AutomaticViEn, AutomaticDeEn, AutomaticFrEn, AutomaticEsEn, AutomaticEuropean,
    German, Vietnamese, French, Spanish, KeepSaved
};
FCITX_CONFIG_ENUM_NAME(Mode, VietnameseEnglishGerman.label.data(), VietnameseEnglish.label.data(),
                      GermanEnglish.label.data(), FrenchEnglish.label.data(), SpanishEnglish.label.data(),
                      European.label.data(), "German", "Vietnamese", "French", "Spanish", "Unsupported");

struct ModeAnnotation : fcitx::NoAnnotation {
    void dumpDescription(fcitx::RawConfig& config) const
    {
        for (int index = 0; index <= static_cast<int>(Mode::KeepSaved); ++index) {
            const auto value = static_cast<Mode>(index);
            config.setValueByPath("EnumI18n/" + std::to_string(index),
                                  value == Mode::KeepSaved ? "Keep current saved mode" : ModeToString(value));
        }
    }
};

[[nodiscard]] Mode modeFromId(std::string_view id);
[[nodiscard]] std::string_view modeBadge(Mode mode);
[[nodiscard]] bool isAccentMode(Mode mode);

std::optional<EngineOptions> parseApplicationModes(const std::string& text);
struct ApplicationModesConstrain {
    using Type = std::string;
    bool check(const std::string& text) const { return parseApplicationModes(text).has_value(); }
    void dumpDescription(fcitx::RawConfig&) const {}
};
FCITX_CONFIG_ENUM(Method, Telex, VNI);
FCITX_CONFIG_ENUM(ComposePrefix, Backtick, Tilde);

FCITX_CONFIGURATION_CLASS(ApplicationInfo,
    fcitx::Option<std::string> program{this, "Program", "Application ID", ""};
);

FCITX_CONFIGURATION_CLASS(Config,
    fcitx::Option<bool> enabled{this, "Enabled", "Enable typing assistance", true};
    fcitx::Option<Mode, fcitx::NoConstrain<Mode>, fcitx::DefaultMarshaller<Mode>, ModeAnnotation>
        mode{this, "Mode", "Automatic profile or standalone language", Mode::Automatic};
    fcitx::Option<Method> method{this, "Method", "Vietnamese input method", Method::Telex};
    fcitx::Option<bool> modernTone{this, "ModernTone", "Modern Vietnamese tone placement", false};
    fcitx::Option<bool> spellCheck{this, "SpellCheck", "Vietnamese spelling check", true};
    fcitx::Option<bool> autoRestore{this, "AutoRestore", "Restore invalid Vietnamese words", true};
    fcitx::Option<bool> umlauts{this, "Umlauts", "German umlauts (ae, oe, ue)", true};
    fcitx::Option<bool> sharpS{this, "SharpS", "German sharp S (ss)", true};
    fcitx::Option<bool> capitalSharpS{this, "CapitalSharpS", "Use capital sharp S", false};
    fcitx::Option<bool> doubleKeyRevert{this, "DoubleKeyRevert", "German double-key undo", true};
    fcitx::Option<bool> useExceptions{this, "UseExceptions", "Use German spelling exceptions", true};
    fcitx::Option<std::string> literalWords{this, "LiteralWords", "Keep these words literal (one per line or comma-separated)", ""};
    fcitx::Option<bool> frenchRestore{this, "FrenchRestoreAccents", "Restore accents in standalone French", true};
    fcitx::Option<ComposePrefix> frenchPrefix{this, "FrenchComposePrefix", "Standalone French compose prefix", ComposePrefix::Backtick};
    fcitx::Option<bool> spanishRestore{this, "SpanishRestoreAccents", "Restore accents in standalone Spanish", true};
    fcitx::Option<ComposePrefix> spanishPrefix{this, "SpanishComposePrefix", "Standalone Spanish compose prefix", ComposePrefix::Backtick};

    fcitx::Option<std::string, ApplicationModesConstrain> applicationModes{
        this, "ApplicationModes",
        "Exact program=mode ID pairs separated by semicolons (see the typing guide for mode IDs)", ""};

    void readSettings();
    void writeSettings(const std::optional<EngineOptions>& updatedApplications) const;
);

} // namespace st::fcitx5
