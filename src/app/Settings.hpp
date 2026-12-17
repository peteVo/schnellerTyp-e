// SPDX-License-Identifier: MIT
//
// Thin, typed wrapper over QSettings. Engine options round-trip through the
// same string map the core uses, so a new engine option needs no change here.

#pragma once

#include "core/LanguageRuleEngine.hpp"

#include <QSettings>
#include <QRect>
#include <QString>
#include <QStringList>
#include <optional>

namespace st {

class Settings {
public:
    Settings();

    [[nodiscard]] bool isNewProfile() const { return settings_.allKeys().isEmpty(); }
    [[nodiscard]] bool enabled() const;
    void               setEnabled(bool enabled);

    [[nodiscard]] QString languageId() const;
    void                  setLanguageId(const QString& id);

    [[nodiscard]] bool startHookOnLaunch() const;
    void               setStartHookOnLaunch(bool value);

    /// The modifier-only shortcut that cycles language, as one of the strings
    /// HookService::chordToString() produces.
    [[nodiscard]] QString cycleChord() const;

    /// Only preferences applied immediately to the running desktop session.
    /// Keep failed edits for explicit retry without rewriting other settings.
    void stageEnabled(bool enabled);
    void stageLanguageId(const QString& id);
    void stageCycleChord(const QString& chord);
    void stageEngineOption(const QString& engineId, const QString& key, const QString& value);
    [[nodiscard]] bool saveSessionChanges();

    /// Presentation only; never stored in an engine's settings group.
    [[nodiscard]] QString appearance() const;
    bool                  setAppearance(const QString& value);
    [[nodiscard]] QRect windowBounds() const;
    [[nodiscard]] QString windowPage() const;
    void setWindowLayout(const QRect& bounds, const QString& page);

    /// Per-engine option maps, stored under "engines/<id>/<key>".
    [[nodiscard]] EngineOptions engineOptions(const QString& engineId) const;
    void setEngineOptions(const QString& engineId, const EngineOptions& options);
    bool saveEngineOptions(const QString& engineId, const EngineOptions& options);

    /// Exact client program IDs map to built-in modes or literal input.
    [[nodiscard]] EngineOptions applicationModes() const;
    static bool isNativeMode(std::string_view mode);
    static constexpr std::size_t MaxApplicationModeBytes = 65536;
    [[nodiscard]] static std::optional<std::string> serializeApplicationModes(const EngineOptions& modes);
    bool setApplicationModes(const EngineOptions& modes);
    [[nodiscard]] QVariantMap windowsApplicationRules() const;
    bool saveWindowsApplicationRules(const QVariantMap& rules);
    [[nodiscard]] QString nativeLanguageId(const std::string& program = {}) const;
    bool addLiteralWord(const QString& word);

    /// Directory holding custom rule files, layout overrides and the German
    /// exception list. Created on first use.
    [[nodiscard]] static QString configDirectory();

    /// Process-local test profile. Call before constructing any Settings.
    /// The caller owns a fresh temporary directory for the entire app lifetime.
    static bool useIsolatedDirectory(const QString& directory);

    void sync();

private:
    bool saveValues(const QVariantMap& values);
    QSettings settings_;
    QVariantMap sessionChanges_;
};

} // namespace st
