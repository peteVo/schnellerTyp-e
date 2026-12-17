// SPDX-License-Identifier: MIT
#include "app/Settings.hpp"
#include "core/auto/AutomaticProfile.hpp"

#include <QDir>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QVariantMap>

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

void Settings::stageEnabled(bool enabled)
{
    sessionChanges_.insert(kEnabledKey, enabled);
}

void Settings::stageLanguageId(const QString& id)
{
    sessionChanges_.insert(kLanguageKey, id);
}

void Settings::stageCycleChord(const QString& chord)
{
    sessionChanges_.insert(kCycleChordKey, chord);
}

void Settings::stageEngineOption(const QString& engineId, const QString& key, const QString& value)
{
    sessionChanges_.insert(QStringLiteral("engines/") + engineId + QLatin1Char('/') + key, value);
}

bool Settings::saveSessionChanges()
{
    if (!saveValues(sessionChanges_))
        return false;
    sessionChanges_.clear();
    return true;
}

QString Settings::appearance() const
{
    const auto choice = settings_.value(kAppearanceKey, QStringLiteral("system")).toString();
    return validAppearance(choice) ? choice : QStringLiteral("system");
}

bool Settings::setAppearance(const QString& value)
{
    return validAppearance(value) && saveValues({{kAppearanceKey, value}});
}

bool Settings::saveValues(const QVariantMap& values)
{
    if (values.isEmpty())
        return true;

    // QSettings retains its first error. Use a fresh writer for each attempt
    // against the same primary store so a failed save can be retried.
    QSettings writer(settings_.format(), settings_.scope(), settings_.organizationName(), settings_.applicationName());
    writer.setFallbacksEnabled(false);
    writer.sync();
    QVariantMap previous;
    for (auto entry = values.cbegin(); entry != values.cend(); ++entry)
        previous.insert(entry.key(), writer.value(entry.key()));
    if (writer.status() != QSettings::NoError)
        return false;

    for (auto entry = values.cbegin(); entry != values.cend(); ++entry)
        writer.setValue(entry.key(), entry.value());
    writer.sync();
    const auto matches = [&values](const QSettings& store) {
        for (auto entry = values.cbegin(); entry != values.cend(); ++entry) {
            if (store.value(entry.key()) != entry.value())
                return false;
        }
        return true;
    };
    if (matches(writer)) {
        if (writer.status() == QSettings::NoError)
            return true;
        if (writer.status() == QSettings::AccessError) {
            // A temporary sharing violation can block atomic replacement.
            // Sync the pending changes once via a fresh status object. Never
            // restage values over another writer or bypass atomic saving.
            QSettings retry(settings_.format(), settings_.scope(), settings_.organizationName(), settings_.applicationName());
            retry.setFallbacksEnabled(false);
            retry.sync();
            if (matches(retry) && retry.status() == QSettings::NoError)
                return true;
        }
    }

    for (auto entry = previous.cbegin(); entry != previous.cend(); ++entry) {
        if (writer.value(entry.key()) != values.value(entry.key()))
            continue;
        if (entry.value().isValid())
            writer.setValue(entry.key(), entry.value());
        else
            writer.remove(entry.key());
    }
    writer.sync();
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
    const auto prefix = QStringLiteral("engines/") + engineId + QLatin1Char('/');
    QVariantMap values;
    for (const auto& [key, value] : options)
        values.insert(prefix + QString::fromStdString(key), QString::fromStdString(value));
    return saveValues(values);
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

std::optional<std::string> Settings::serializeApplicationModes(const EngineOptions& modes)
{
    if (modes.size() > 128)
        return std::nullopt;
    std::string serialized;
    for (const auto& [program, mode] : modes) {
        if (program.empty() || program.size() > MaxApplicationModeBytes || (!isNativeMode(mode) && mode != "literal"))
            return std::nullopt;
        const auto name = QString::fromStdString(program);
        if (name.size() > 256 || name.toStdString() != program)
            return std::nullopt;
        for (const auto c : name)
            if (c.isSpace() || c.category() == QChar::Other_Control || c == QLatin1Char('=') || c == QLatin1Char(';'))
                return std::nullopt;
        if (!serialized.empty())
            serialized += "; ";
        serialized += program + "=" + mode;
        if (serialized.size() > MaxApplicationModeBytes)
            return std::nullopt;
    }
    return serialized;
}

bool Settings::setApplicationModes(const EngineOptions& modes)
{
    if (!serializeApplicationModes(modes))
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
    return saveValues({{QStringLiteral("applications/windowsRules"), rules}});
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
