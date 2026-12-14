// SPDX-License-Identifier: MIT
#include "app/Settings.hpp"
#include "core/auto/AutomaticProfile.hpp"

#include <QDir>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QVariantMap>

#include <algorithm>

namespace st {
namespace {

QString isolatedDirectory;

// The group is called "app", not "general": QSettings reserves the section name
// "General" (case-insensitively) for keys that have no group, and writing a
// group of that name produces a second [%General] section in the INI file which
// then shadows the first. That cost an afternoon once.
const auto kEnabledKey   = QStringLiteral("app/enabled");
const auto kLanguageKey  = QStringLiteral("app/language");
const auto kStartHookKey = QStringLiteral("app/startHookOnLaunch");
const auto kCycleChordKey = QStringLiteral("app/cycleChord");
const auto kAppearanceKey = QStringLiteral("presentation/appearance");

bool validAppearance(const QString& choice)
{
    return choice == QStringLiteral("system") || choice == QStringLiteral("system-colors")
        || choice == QStringLiteral("retro-light") || choice == QStringLiteral("retro-dark");
}

} // namespace

Settings::Settings()
    : settings_(QSettings::defaultFormat(), QSettings::UserScope,
                QStringLiteral("schnellerTyp-e"), QStringLiteral("schnellerTyp-e"))
{
}

bool Settings::enabled() const
{
    return settings_.value(kEnabledKey, true).toBool();
}

void Settings::setEnabled(bool enabled)
{
    settings_.setValue(kEnabledKey, enabled);
}

QString Settings::languageId() const
{
    return settings_.value(kLanguageKey, QStringLiteral("auto")).toString();
}

void Settings::setLanguageId(const QString& id)
{
    settings_.setValue(kLanguageKey, id);
}

bool Settings::startHookOnLaunch() const
{
    return settings_.value(kStartHookKey, true).toBool();
}

void Settings::setStartHookOnLaunch(bool value)
{
    settings_.setValue(kStartHookKey, value);
}

QString Settings::cycleChord() const
{
    return settings_.value(kCycleChordKey, QStringLiteral("ctrl+shift")).toString();
}

void Settings::setCycleChord(const QString& chord)
{
    settings_.setValue(kCycleChordKey, chord);
}

QString Settings::appearance() const
{
    const auto choice = settings_.value(kAppearanceKey, QStringLiteral("system")).toString();
    return validAppearance(choice) ? choice : QStringLiteral("system");
}

bool Settings::setAppearance(const QString& value)
{
    return validAppearance(value) && saveValue(kAppearanceKey, value);
}

bool Settings::saveValue(const QString& key, const QVariant& value)
{
    const auto previous = settings_.value(key);
    settings_.setValue(key, value);
    settings_.sync();
    if (settings_.status() == QSettings::NoError && settings_.value(key) == value)
        return true;
    if (previous.isValid())
        settings_.setValue(key, previous);
    else
        settings_.remove(key);
    settings_.sync();
    return false;
}

QRect Settings::windowBounds() const
{
    return settings_.value(QStringLiteral("presentation/windowBounds")).toRect();
}

QString Settings::windowPage() const
{
    return settings_.value(QStringLiteral("presentation/windowPage")).toString();
}

void Settings::setWindowLayout(const QRect& bounds, const QString& page)
{
    if (bounds.isValid())
        settings_.setValue(QStringLiteral("presentation/windowBounds"), bounds);
    settings_.setValue(QStringLiteral("presentation/windowPage"), page);
}

EngineOptions Settings::engineOptions(const QString& engineId) const
{
    EngineOptions options;
    auto&         mutableSettings = const_cast<QSettings&>(settings_);
    mutableSettings.beginGroup(QStringLiteral("engines/") + engineId);
    const QStringList keys = mutableSettings.childKeys();
    for (const QString& key : keys)
        options[key.toStdString()] = mutableSettings.value(key).toString().toStdString();
    mutableSettings.endGroup();
    return options;
}

void Settings::setEngineOptions(const QString& engineId, const EngineOptions& options)
{
    settings_.beginGroup(QStringLiteral("engines/") + engineId);
    for (const auto& [key, value] : options)
        settings_.setValue(QString::fromStdString(key), QString::fromStdString(value));
    settings_.endGroup();
}

bool Settings::saveEngineOptions(const QString& engineId, const EngineOptions& options)
{
    const auto previous = engineOptions(engineId);
    setEngineOptions(engineId, options);
    settings_.sync();
    if (settings_.status() == QSettings::NoError) {
        const auto saved = engineOptions(engineId);
        if (std::all_of(options.begin(), options.end(), [&](const auto& option) {
                const auto it = saved.find(option.first);
                return it != saved.end() && it->second == option.second;
            }))
            return true;
    }

    settings_.beginGroup(QStringLiteral("engines/") + engineId);
    for (const auto& option : options) {
        const auto name = QString::fromStdString(option.first);
        if (const auto it = previous.find(option.first); it != previous.end())
            settings_.setValue(name, QString::fromStdString(it->second));
        else
            settings_.remove(name);
    }
    settings_.endGroup();
    settings_.sync();
    return false;
}

EngineOptions Settings::applicationModes() const
{
    EngineOptions result;
    const auto values = settings_.value(QStringLiteral("applications/modes")).toMap();
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        result[it.key().toStdString()] = it.value().toString().toStdString();
    return result;
}

bool Settings::isNativeMode(std::string_view mode)
{
    return automaticProfile(mode) || mode == "de" || mode == "vi"
        || mode == "fr" || mode == "es";
}

bool Settings::validateApplicationModes(const EngineOptions& modes)
{
    if (modes.size() > 128)
        return false;
    for (const auto& [program, mode] : modes) {
        const auto name = QString::fromStdString(program);
        if (name.isEmpty() || name.size() > 256 || name.contains(QRegularExpression(QStringLiteral("[\\s=;]")))
            || (!isNativeMode(mode) && mode != "literal"))
            return false;
    }
    return true;
}

bool Settings::setApplicationModes(const EngineOptions& modes)
{
    if (!validateApplicationModes(modes))
        return false;
    QVariantMap values;
    for (const auto& [name, mode] : modes)
        values.insert(QString::fromStdString(name), QString::fromStdString(mode));
    settings_.setValue(QStringLiteral("applications/modes"), values);
    return true;
}

QVariantMap Settings::windowsApplicationRules() const
{
    return settings_.value(QStringLiteral("applications/windowsRules")).toMap();
}

bool Settings::saveWindowsApplicationRules(const QVariantMap& rules)
{
    return saveValue(QStringLiteral("applications/windowsRules"), rules);
}

QString Settings::nativeLanguageId(const std::string& program) const
{
    const auto modes = applicationModes();
    if (const auto it = modes.find(program); !program.empty() && it != modes.end())
        return QString::fromStdString(it->second);
    return languageId();
}

bool Settings::addLiteralWord(const QString& word)
{
    if (word.isEmpty() || word.size() > 256)
        return false;
    for (const auto c : word)
        if (!c.isLetter())
            return false;
    auto options = engineOptions(QStringLiteral("auto"));
    const auto value = QString::fromStdString(options["literalWords"]);
    const auto words = value.split(QRegularExpression(QStringLiteral("[\\s,]+")), Qt::SkipEmptyParts);
    if (!words.contains(word, Qt::CaseInsensitive)) {
        options["literalWords"] = (value.isEmpty() ? word : value + QLatin1Char('\n') + word).toStdString();
        setEngineOptions(QStringLiteral("auto"), options);
    }
    sync();
    return settings_.status() == QSettings::NoError;
}

QString Settings::configDirectory()
{
    if (!isolatedDirectory.isEmpty())
        return isolatedDirectory;
    const QString path =
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(path);
    return path;
}

bool Settings::useIsolatedDirectory(const QString& directory)
{
    const QDir dir(directory);
    if (!dir.isAbsolute() || !dir.exists() || !dir.isEmpty())
        return false;
    isolatedDirectory = dir.absolutePath();
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, isolatedDirectory);
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, isolatedDirectory);
    return true;
}

void Settings::sync() { settings_.sync(); }

} // namespace st
