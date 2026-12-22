// SPDX-License-Identifier: MIT
#include "Fcitx5Config.hpp"
#include "app/Settings.hpp"
#include <QStringList>
#include <QRegularExpression>

#include <array>

namespace st::fcitx5 {
namespace {

struct ModeInfo {
    std::string_view id;
    std::string_view badge;
};

// The order matches the native configuration's Mode enum.
constexpr std::array modes{
    ModeInfo{VietnameseEnglishGerman.id, VietnameseEnglishGerman.badge},
    ModeInfo{VietnameseEnglish.id, VietnameseEnglish.badge},
    ModeInfo{GermanEnglish.id, GermanEnglish.badge},
    ModeInfo{FrenchEnglish.id, FrenchEnglish.badge},
    ModeInfo{SpanishEnglish.id, SpanishEnglish.badge},
    ModeInfo{European.id, European.badge},
    ModeInfo{"de", "DE"}, ModeInfo{"vi", "VI"}, ModeInfo{"fr", "FR"}, ModeInfo{"es", "ES"}, ModeInfo{"", "!"},
};
static_assert(modes.size() == static_cast<std::size_t>(Mode::KeepSaved) + 1);

const char *boolean(bool value) { return value ? "true" : "false"; }
bool option(const EngineOptions &options, const char *key, bool fallback)
{
    const auto it = options.find(key);
    return it == options.end() ? fallback : it->second == "true" || it->second == "1";
}

ComposePrefix composePrefix(const EngineOptions &options)
{
    const auto it = options.find("composePrefix");
    return it != options.end() && it->second == "~" ? ComposePrefix::Tilde : ComposePrefix::Backtick;
}

EngineOptions accentOptions(bool restore, ComposePrefix prefix)
{
    return {{"restoreAccents", boolean(restore)},
            {"composePrefix", prefix == ComposePrefix::Tilde ? "~" : "`"}};
}

}

Mode modeFromId(std::string_view id)
{
    for (std::size_t i = 0; i < modes.size(); ++i)
        if (modes[i].id == id)
            return static_cast<Mode>(i);
    return Mode::KeepSaved;
}

std::string_view modeBadge(Mode mode)
{
    return modes[static_cast<std::size_t>(mode)].badge;
}

bool isAccentMode(Mode mode)
{
    return mode == Mode::French || mode == Mode::Spanish;
}

std::optional<EngineOptions> parseApplicationModes(const std::string& text)
{
    if (text.size() > Settings::MaxApplicationModeBytes)
        return std::nullopt;
    const auto decoded = QString::fromStdString(text);
    if (decoded.toStdString() != text)
        return std::nullopt;
    EngineOptions result;
    for (const auto& line : decoded.split(QRegularExpression(QStringLiteral("[;\n]")), Qt::SkipEmptyParts)) {
        if (line.trimmed().isEmpty())
            continue;
        const auto parts = line.split(QLatin1Char('='));
        if (parts.size() != 2 || !result.emplace(parts[0].trimmed().toStdString(), parts[1].trimmed().toStdString()).second)
            return std::nullopt;
    }
    if (!Settings::serializeApplicationModes(result))
        return std::nullopt;
    return result;
}

void Config::readSettings()
{
    Settings settings;
    enabled.setValue(settings.enabled());
    mode.setValue(modeFromId(settings.languageId().toStdString()));
    applicationModes.setValue(Settings::serializeApplicationModes(settings.applicationModes()).value_or(""));
    const auto vi = settings.engineOptions(QStringLiteral("vi"));
    const auto de = settings.engineOptions(QStringLiteral("de"));
    const auto automatic = settings.engineOptions(QStringLiteral("auto"));
    const auto methodIt = vi.find("method");
    method.setValue(methodIt != vi.end() && methodIt->second == "vni" ? Method::VNI : Method::Telex);
    modernTone.setValue(option(vi, "modernTone", false));
    spellCheck.setValue(option(vi, "spellCheck", true));
    autoRestore.setValue(option(vi, "autoRestore", true));
    umlauts.setValue(option(de, "umlauts", true));
    sharpS.setValue(option(de, "sharpS", true));
    capitalSharpS.setValue(option(de, "capitalSharpS", false));
    doubleKeyRevert.setValue(option(de, "doubleKeyRevert", true));
    useExceptions.setValue(option(de, "useExceptions", true));
    const auto fr = settings.engineOptions(QStringLiteral("fr"));
    const auto es = settings.engineOptions(QStringLiteral("es"));
    frenchRestore.setValue(option(fr, "restoreAccents", true));
    frenchPrefix.setValue(composePrefix(fr));
    spanishRestore.setValue(option(es, "restoreAccents", true));
    spanishPrefix.setValue(composePrefix(es));
    const auto literals = automatic.find("literalWords");
    literalWords.setValue(literals == automatic.end() ? "" : literals->second);
}

void Config::writeSettings(const std::optional<EngineOptions>& updatedApplications) const
{
    Settings settings;
    settings.setEnabled(*enabled);
    // Keep the actual saved ID for profiles omitted from the chooser. The
    // sentinel still marshals as "Unsupported" for existing config clients.
    if (*mode != Mode::KeepSaved) {
        const auto id = modes[static_cast<std::size_t>(*mode)].id;
        settings.setLanguageId(QString::fromLatin1(id.data(), static_cast<qsizetype>(id.size())));
    }
    // An unrepresentable saved map cannot be reconstructed from the
    // chooser's empty value. Never rewrite it as part of a preference edit.
    if (updatedApplications)
        settings.setApplicationModes(*updatedApplications);
    settings.setEngineOptions(QStringLiteral("vi"), {
        {"method", *method == Method::VNI ? "vni" : "telex"},
        {"modernTone", boolean(*modernTone)}, {"spellCheck", boolean(*spellCheck)},
        {"autoRestore", boolean(*autoRestore)}});
    settings.setEngineOptions(QStringLiteral("de"), {
        {"umlauts", boolean(*umlauts)}, {"sharpS", boolean(*sharpS)},
        {"capitalSharpS", boolean(*capitalSharpS)}, {"doubleKeyRevert", boolean(*doubleKeyRevert)},
        {"useExceptions", boolean(*useExceptions)}});
    settings.setEngineOptions(QStringLiteral("auto"), {{"literalWords", *literalWords}});
    settings.setEngineOptions(QStringLiteral("fr"), accentOptions(*frenchRestore, *frenchPrefix));
    settings.setEngineOptions(QStringLiteral("es"), accentOptions(*spanishRestore, *spanishPrefix));
    settings.sync();
}
} // namespace st::fcitx5
