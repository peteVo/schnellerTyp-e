// SPDX-License-Identifier: MIT
#include "app/AppController.hpp"

#include "app/Diagnostics.hpp"
#include "app/RuleSetLoader.hpp"
#include "app/RetroQtPalette.hpp"
#include "core/RuleEngineRegistry.hpp"
#include "core/auto/AutoRuleEngine.hpp"
#include "core/auto/AutomaticProfile.hpp"
#include "core/vietnamese/VietnameseRuleEngine.hpp"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QEvent>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScopedValueRollback>
#include <QScreen>
#include <QSet>
#include <QDebug>
#include <QMetaObject>
#include <QUrl>

#include <algorithm>
#include <QVariantMap>

#include <exception>
#include <utility>

namespace st {

AppController::AppController(bool allowCapture, QObject* parent)
    : QObject(parent), hook_(std::make_unique<HookService>())
{
    if (allowCapture) {
        requestAccess_ = platform::requestPermissions;
        startCapture_ = [this] { hook_->start(); };
    }
    germanExceptions_ = GermanRuleEngine::builtinExceptions();
    qApp->installEventFilter(this);
}

bool AppController::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange)
        emit appearanceChanged();
    return QObject::eventFilter(watched, event);
}

AppController::~AppController()
{
    if (hook_)
        hook_->stop();
}

// ---------------------------------------------------------------------------

void AppController::initialise()
{
    RuleEngineRegistry::instance().registerBuiltins();

    // Restore the persisted state *before* loading the custom rule files: the
    // reload falls back to Automatic when the selected language is missing, and
    // doing that against an empty languageId_ would overwrite the user's
    // stored choice on every launch.
    enabled_    = settings_.enabled();
    languageId_ = settings_.languageId();
    hook_->setChord(HookService::chordFromString(settings_.cycleChord().toStdString()));

    // Restore engine options.
    const EngineOptions vn = settings_.engineOptions(QStringLiteral("vi"));
    if (const auto it = vn.find("method"); it != vn.end() && it->second == "vni")
        vnOptions_.method = QStringLiteral("vni");
    auto boolOpt = [](const EngineOptions& map, const char* key, bool fallback) {
        const auto it = map.find(key);
        if (it == map.end())
            return fallback;
        if (it->second == "true" || it->second == "1")
            return true;
        if (it->second == "false" || it->second == "0")
            return false;
        return fallback;
    };
    vnOptions_.modernTone  = boolOpt(vn, "modernTone", vnOptions_.modernTone);
    vnOptions_.spellCheck  = boolOpt(vn, "spellCheck", vnOptions_.spellCheck);
    vnOptions_.autoRestore = boolOpt(vn, "autoRestore", vnOptions_.autoRestore);

    const EngineOptions de = settings_.engineOptions(QStringLiteral("de"));
    deOptions_.umlauts         = boolOpt(de, "umlauts", deOptions_.umlauts);
    deOptions_.sharpS          = boolOpt(de, "sharpS", deOptions_.sharpS);
    deOptions_.capitalSharpS   = boolOpt(de, "capitalSharpS", deOptions_.capitalSharpS);
    deOptions_.doubleKeyRevert = boolOpt(de, "doubleKeyRevert", deOptions_.doubleKeyRevert);
    deOptions_.useExceptions   = boolOpt(de, "useExceptions", deOptions_.useExceptions);

    const EngineOptions automatic = settings_.engineOptions(QStringLiteral("auto"));
    if (const auto it = automatic.find("literalWords"); it != automatic.end())
        literalWords_ = QString::fromStdString(it->second);

    const QString configDir = Settings::configDirectory();

    // Everything below reads user-editable files. A malformed one must not be
    // able to take the whole program down, so failures here degrade to the
    // built-in engines rather than propagating.
    try {
        diagnostics::milestone(QStringLiteral("ensuring config directory"));
        RuleSetLoader::ensureConfigDirectory(configDir);

        diagnostics::milestone(QStringLiteral("loading custom rules"));
        reloadCustomRules();
    } catch (const std::exception&) {
        diagnostics::milestone(QStringLiteral("custom rules failed to load, using built-in engines"));
        RuleEngineRegistry::instance().clearRuleSets();
        RuleEngineRegistry::instance().registerBuiltins();
        rebuildLanguageList();
        if (languageId_.isEmpty()
            || !RuleEngineRegistry::instance().contains(languageId_.toStdString()))
            setLanguageId(QStringLiteral("auto"));
    }

    // start() publishes on the GUI thread. Reflect that immediately to disable
    // retry. Worker notifications read the latest state on arrival, since an
    // old thread can publish Stopped while a new attempt is starting.
    hook_->setStatusCallback([this](HookService::Status) {
        QMetaObject::invokeMethod(this, [this] { onStatus(hook_->status()); }, Qt::AutoConnection);
    });

    // Same rule for the shortcut: it fires inside the OS keyboard callback, so
    // nothing Qt-shaped may happen there. Queue it and let the event loop do
    // the language switch, the settings write and the tray repaint.
    hook_->setShortcutCallback([this] {
        QMetaObject::invokeMethod(this, [this] { cycleLanguageOrOff(); },
                                  Qt::QueuedConnection);
    });

    diagnostics::milestone(QStringLiteral("creating the rule engine"));
    applyEngine();
    hook_->setEnabled(enabled_);

    status_ = hook_->status();
    emit statusChanged();

    if (captureAllowed() && settings_.startHookOnLaunch()) {
        diagnostics::milestone(QStringLiteral("starting the keyboard hook"));
        startCapture_();
        diagnostics::milestone(QStringLiteral("keyboard hook start requested"));
    } else {
        qInfo("keyboard hook not started (disabled for this run)");
    }

    emit enabledChanged();
    emit languageChanged();
    emit trayBadgeChanged();
    emit vnOptionsChanged();
    emit deOptionsChanged();
    emit autoOptionsChanged();
    emit accentOptionsChanged();
}

void AppController::onStatus(HookService::Status status)
{
    status_ = std::move(status);
    emit statusChanged();
    emit trayBadgeChanged();
}

// ---------------------------------------------------------------------------

void AppController::rebuildLanguageList()
{
    languages_.clear();
    for (const EngineDescriptor& descriptor : RuleEngineRegistry::instance().descriptors()) {
        QVariantMap entry;
        entry[QStringLiteral("id")]    = QString::fromStdString(descriptor.id);
        entry[QStringLiteral("name")]  = QString::fromStdString(descriptor.displayName);
        entry[QStringLiteral("badge")] = QString::fromStdString(descriptor.badge);
        const auto id = entry.value(QStringLiteral("id")).toString();
        entry[QStringLiteral("automatic")] = automaticProfile(descriptor.id) != nullptr;
        entry[QStringLiteral("description")] = describeMode(id);
        languages_.append(entry);
    }

    // This emit fans out to two places that are easy to confuse when something
    // goes wrong: the QML bindings on App.languages, and TrayController's menu
    // rebuild. Bracketing it says which side a fault is on without a debugger.
    diagnostics::milestone(QStringLiteral("    languages built (%1); emitting")
                               .arg(languages_.size()));
    emit languagesChanged();
    diagnostics::milestone(QStringLiteral("    languagesChanged delivered"));
}

void AppController::applyEngine()
{
    EnginePtr engine = createConfiguredEngine(languageId_);
    if (!engine)
        return;

#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    const auto configured = settings_.windowsApplicationRules();
    std::vector<HookService::WindowsRule> rules;
    if (configured.size() > 128) {
        hook_->setWindowsEngines(nullptr, {});
        return;
    }
    rules.reserve(static_cast<std::size_t>(configured.size()));
    for (auto it = configured.cbegin(); it != configured.cend(); ++it) {
        const auto mode = it.value().toString();
        auto override = mode == QStringLiteral("literal") ? nullptr : createConfiguredEngine(mode);
        rules.push_back({it.key().toStdWString(), std::move(override)});
    }
    hook_->setWindowsEngines(std::move(engine), std::move(rules));
#else
    hook_->setEngine(std::move(engine));
#endif
}

EnginePtr AppController::createConfiguredEngine(const QString& id) const
{
    EnginePtr engine = RuleEngineRegistry::instance().create(id.toStdString());
    if (!engine)
        return nullptr;

    if (auto* german = dynamic_cast<GermanRuleEngine*>(engine.get())) {
        GermanRuleEngine::Options options;
        options.umlauts         = deOptions_.umlauts;
        options.sharpS          = deOptions_.sharpS;
        options.capitalSharpS   = deOptions_.capitalSharpS;
        options.doubleKeyRevert = deOptions_.doubleKeyRevert;
        options.useExceptions   = deOptions_.useExceptions;
        german->setGermanOptions(options);
        german->setExceptions(germanExceptions_);
    } else if (auto* vietnamese = dynamic_cast<VietnameseRuleEngine*>(engine.get())) {
        VietnameseRuleEngine::Options options;
        options.method      = vnOptions_.method == QStringLiteral("vni") ? VnInputMethod::Vni
                                                                        : VnInputMethod::Telex;
        options.modernTone  = vnOptions_.modernTone;
        options.spellCheck  = vnOptions_.spellCheck;
        options.autoRestore = vnOptions_.autoRestore;
        vietnamese->setVnOptions(options);
    } else if (auto* automatic = dynamic_cast<AutoRuleEngine*>(engine.get())) {
        EngineOptions options;
        options["method"] = vnOptions_.method.toStdString();
        options["modernTone"] = vnOptions_.modernTone ? "true" : "false";
        options["spellCheck"] = vnOptions_.spellCheck ? "true" : "false";
        options["autoRestore"] = vnOptions_.autoRestore ? "true" : "false";
        options["umlauts"] = deOptions_.umlauts ? "true" : "false";
        options["sharpS"] = deOptions_.sharpS ? "true" : "false";
        options["capitalSharpS"] = deOptions_.capitalSharpS ? "true" : "false";
        options["doubleKeyRevert"] = deOptions_.doubleKeyRevert ? "true" : "false";
        options["useExceptions"] = deOptions_.useExceptions ? "true" : "false";
        options["literalWords"] = literalWords_.toStdString();
        automatic->applyOptions(options);
        automatic->setGermanExceptions(germanExceptions_);
    } else {
        engine->applyOptions(settings_.engineOptions(id));
    }
    return engine;
}

void AppController::saveSessionChanges()
{
    const bool unsaved = !settings_.saveSessionChanges();
    if (unsavedPreferences_ != unsaved) {
        unsavedPreferences_ = unsaved;
        emit unsavedPreferencesChanged();
    }
}

// ---------------------------------------------------------------------------

void AppController::setEnabled(bool enabled)
{
    if (enabled_ == enabled)
        return;
    enabled_ = enabled;
    hook_->setEnabled(enabled_);
    settings_.stageEnabled(enabled_);
    saveSessionChanges();
    emit enabledChanged();
    emit statusChanged();
    emit trayBadgeChanged();
}

void AppController::toggleEnabled() { setEnabled(!enabled_); }

void AppController::setLanguageId(const QString& id)
{
    if (languageId_ == id || !RuleEngineRegistry::instance().contains(id.toStdString()))
        return;
    languageId_ = id;
    applyEngine();
    settings_.stageLanguageId(id);
    saveSessionChanges();
    emit languageChanged();
    emit accentOptionsChanged();
    emit trayBadgeChanged();
}

void AppController::cycleLanguage()
{
    if (languages_.isEmpty())
        return;
    int index = -1;
    for (int i = 0; i < languages_.size(); ++i) {
        if (languages_.at(i).toMap().value(QStringLiteral("id")).toString() == languageId_) {
            index = i;
            break;
        }
    }
    const int next = (index + 1) % languages_.size();
    setLanguageId(languages_.at(next).toMap().value(QStringLiteral("id")).toString());
}

void AppController::cycleLanguageOrOff()
{
    if (languages_.isEmpty())
        return;

    // Off is the last stop, not a language: German → Vietnamese → … → Off →
    // German. Coming back on always lands on the first language rather than
    // whatever was selected when it went off, so the rotation reads the same
    // way every time round.
    if (!enabled_) {
        setLanguageId(languages_.first().toMap().value(QStringLiteral("id")).toString());
        setEnabled(true);
    } else {
        int index = -1;
        for (int i = 0; i < languages_.size(); ++i) {
            if (languages_.at(i).toMap().value(QStringLiteral("id")).toString() == languageId_) {
                index = i;
                break;
            }
        }

        const int next = index + 1;
        if (next >= languages_.size())
            setEnabled(false);
        else
            setLanguageId(languages_.at(next).toMap().value(QStringLiteral("id")).toString());
    }
}

QString AppController::cycleChord() const
{
    return QString::fromLatin1(HookService::chordToString(hook_->chord()));
}

void AppController::setCycleChord(const QString& chord)
{
    const HookService::Chord parsed = HookService::chordFromString(chord.toStdString());
    if (chord != QString::fromLatin1(HookService::chordToString(parsed)) || parsed == hook_->chord())
        return;
    hook_->setChord(parsed);
    settings_.stageCycleChord(chord);
    saveSessionChanges();
    emit cycleChordChanged();
}

QString AppController::cycleChordName() const
{
    return QString::fromLatin1(HookService::chordDisplayName(hook_->chord()));
}

void AppController::setAppearance(const QString& choice)
{
    saveAppearance(choice);
}

bool AppController::saveAppearance(const QString& choice)
{
    if (settings_.appearance() == choice)
        return true;
    if (!settings_.setAppearance(choice))
        return false;
    emit appearanceChanged();
    return true;
}

QVariantMap AppController::presentationPalette() const
{
    const QString choice = settings_.appearance();
    const QPalette system = QGuiApplication::palette();
    if (choice == QStringLiteral("system-colors")) {
        const auto color = [&system](QPalette::ColorRole role) { return system.color(role); };
        return {{QStringLiteral("canvas"), color(QPalette::Window)},
                {QStringLiteral("panel"), color(QPalette::Window)},
                {QStringLiteral("field"), color(QPalette::Base)},
                {QStringLiteral("output"), color(QPalette::Base)},
                {QStringLiteral("raised"), color(QPalette::Button)},
                {QStringLiteral("ink"), color(QPalette::WindowText)},
                {QStringLiteral("secondary"), color(QPalette::WindowText)},
                {QStringLiteral("muted"), color(QPalette::WindowText)},
                {QStringLiteral("select"), color(QPalette::Highlight)},
                {QStringLiteral("onSelect"), color(QPalette::HighlightedText)},
                {QStringLiteral("border"), color(QPalette::WindowText)},
                {QStringLiteral("highlight"), color(QPalette::Light)},
                {QStringLiteral("shadow"), color(QPalette::Dark)},
                {QStringLiteral("success"), color(QPalette::WindowText)},
                {QStringLiteral("warning"), color(QPalette::WindowText)},
                {QStringLiteral("error"), color(QPalette::WindowText)},
                {QStringLiteral("focus"), color(QPalette::Highlight)}};
    }
    const auto& p = retro::resolve(choice, system);
    return {{QStringLiteral("canvas"), QString::fromLatin1(p.canvas)},
            {QStringLiteral("panel"), QString::fromLatin1(p.panel)},
            {QStringLiteral("field"), QString::fromLatin1(p.field)},
            {QStringLiteral("output"), QString::fromLatin1(p.output)},
            {QStringLiteral("raised"), QString::fromLatin1(p.raised)},
            {QStringLiteral("ink"), QString::fromLatin1(p.ink)},
            {QStringLiteral("secondary"), QString::fromLatin1(p.secondary)},
            {QStringLiteral("muted"), QString::fromLatin1(p.muted)},
            {QStringLiteral("select"), QString::fromLatin1(p.select)},
            {QStringLiteral("onSelect"), QString::fromLatin1(p.onSelect)},
            {QStringLiteral("border"), QString::fromLatin1(p.border)},
            {QStringLiteral("highlight"), QString::fromLatin1(p.bevelHighlight)},
            {QStringLiteral("shadow"), QString::fromLatin1(p.bevelShadow)},
            {QStringLiteral("success"), QString::fromLatin1(p.success)},
            {QStringLiteral("warning"), QString::fromLatin1(p.warning)},
            {QStringLiteral("error"), QString::fromLatin1(p.error)},
            {QStringLiteral("focus"), QString::fromLatin1(p.focus)}};
}

QVariantList AppController::cycleChordOptions() const
{
    QVariantList options;
    for (const HookService::Chord chord :
         {HookService::Chord::CtrlShift, HookService::Chord::CtrlAlt,
          HookService::Chord::AltShift, HookService::Chord::None}) {
        QVariantMap entry;
        entry[QStringLiteral("value")] = QString::fromLatin1(HookService::chordToString(chord));
        entry[QStringLiteral("label")] =
            chord == HookService::Chord::None
                ? tr("No shortcut")
                : QString::fromLatin1(HookService::chordDisplayName(chord));
        options.append(entry);
    }
    return options;
}

QString AppController::languageName() const
{
    if (const auto* profile = automaticProfile(languageId_.toStdString()))
        return QString::fromUtf8(profile->label.data(), static_cast<qsizetype>(profile->label.size()));
    for (const QVariant& entry : languages_) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("id")).toString() == languageId_)
            return map.value(QStringLiteral("name")).toString();
    }
    return languageId_;
}

QString AppController::trayBadge() const
{
    if (!enabled_ || !hookRunning())
        return QStringLiteral("OFF");
    if (const auto* profile = automaticProfile(languageId_.toStdString()))
        return QString::fromUtf8(profile->badge.data(), static_cast<qsizetype>(profile->badge.size()));
    for (const QVariant& entry : languages_) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("id")).toString() == languageId_)
            return map.value(QStringLiteral("badge")).toString();
    }
    return QStringLiteral("--");
}

bool AppController::automaticMode() const
{
    return automaticProfile(languageId_.toStdString()) != nullptr;
}

bool AppController::usesVietnamese() const
{
    const auto* profile = automaticProfile(languageId_.toStdString());
    return languageId_ == QStringLiteral("vi") || (profile && profile->includes(AutoLanguage::Vietnamese));
}

bool AppController::usesGerman() const
{
    const auto* profile = automaticProfile(languageId_.toStdString());
    return languageId_ == QStringLiteral("de") || (profile && profile->includes(AutoLanguage::German));
}

// ---------------------------------------------------------------------------

QString AppController::hookState() const
{
    switch (status_.state) {
    case HookService::State::Running:  return QStringLiteral("running");
    case HookService::State::Starting: return QStringLiteral("starting");
    case HookService::State::Failed:   return QStringLiteral("failed");
    default:                           return QStringLiteral("stopped");
    }
}

QString AppController::captureStatus() const
{
    switch (status_.state) {
    case HookService::State::Starting: return tr("Starting");
    case HookService::State::Failed: return tr("Capture failed");
    case HookService::State::Running: return enabled_ ? tr("Capture active") : tr("Paused");
    case HookService::State::Stopped:
        if (captureAllowed() && status_.permission.state == platform::PermissionState::Denied)
            return tr("Capture unavailable");
        return enabled_ ? tr("Capture stopped") : tr("Paused");
    }
    return tr("Capture unavailable");
}

bool AppController::hookRunning() const
{
    return status_.state == HookService::State::Running;
}

QString AppController::permissionState() const
{
    switch (status_.permission.state) {
    case platform::PermissionState::Granted:     return QStringLiteral("granted");
    case platform::PermissionState::Denied:      return QStringLiteral("denied");
    case platform::PermissionState::NotRequired: return QStringLiteral("notRequired");
    default:                                     return QStringLiteral("unknown");
    }
}

bool AppController::permissionActionable() const
{
    return status_.permission.state == platform::PermissionState::Denied
           && !status_.permission.settingsUri.empty();
}

QString AppController::platformName() const
{
    return QString::fromStdString(platform::sessionTypeName());
}

QString AppController::buildRevision() const
{
    return QStringLiteral(SCHNELLERTYPE_SOURCE_REVISION);
}

bool AppController::applicationRulesSupported() const
{
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    return true;
#else
    return false;
#endif
}

QVariantList AppController::applicationRules() const
{
    QVariantList rows;
    if (applicationRulesSupported()) {
        const auto rules = settings_.windowsApplicationRules();
        for (auto it = rules.cbegin(); it != rules.cend(); ++it)
            rows.append(QVariantMap{{QStringLiteral("image"), it.key()}, {QStringLiteral("mode"), it.value()}});
    }
    return rows;
}

QString AppController::saveApplicationRules(const QVariantList& rows, const QVariantList& expected)
{
#if defined(SCHNELLERTYPE_PLATFORM_WINDOWS)
    if (rows.size() > 128)
        return tr("The rule list is limited to 128 applications.");
    settings_.sync();
    if (applicationRules() != expected) {
        applyEngine();
        return tr("Saved rules changed while you were editing. Discard changes to reload them.");
    }
    QVariantMap accepted;
    QList<std::wstring> images;
    const auto previous = settings_.windowsApplicationRules();
    static const QRegularExpression invalid(QStringLiteral(R"([\\/:*?"<>|\x00-\x1f])"));
    for (const auto& value : rows) {
        const auto row = value.toMap();
        const auto image = row.value(QStringLiteral("image")).toString().trimmed();
        const auto mode = row.value(QStringLiteral("mode")).toString();
        if (image.size() < 5 || image.size() > 256 || !image.endsWith(QStringLiteral(".exe"), Qt::CaseInsensitive)
            || image.contains(invalid))
            return tr("Enter an executable name ending in .exe, without a folder.");
        const auto wide = image.toStdWString();
        if (std::any_of(images.begin(), images.end(), [&](const auto& existing) {
                return windows::sameImageName(existing, wide);
            }))
            return tr("Each executable can have only one rule.");
        if (mode != QStringLiteral("literal")
            && !RuleEngineRegistry::instance().contains(mode.toStdString())
            && (!previous.contains(image) || previous.value(image).toString() != mode))
            return tr("Choose an available typing mode or pass-through.");
        images.append(wide);
        accepted.insert(image, mode);
    }
    if (!settings_.saveWindowsApplicationRules(accepted))
        return tr("Could not save application rules.");
    applyEngine();
    return {};
#else
    (void)rows;
    (void)expected;
    return tr("This desktop adapter does not support application rules.");
#endif
}

bool AppController::exportDiagnostics(const QUrl& path) const
{
    if (!path.isLocalFile() || path.toLocalFile().isEmpty())
        return false;
    // Keep this allowlist independent of debug logs, rules, and user settings.
    const QJsonObject report{
        {QStringLiteral("schema"), 1},
        {QStringLiteral("version"), QCoreApplication::applicationVersion()},
        {QStringLiteral("source"), buildRevision()},
        {QStringLiteral("platform"), platformName()},
        {QStringLiteral("adapter"), injectorBackend()},
        {QStringLiteral("capture"), hookState()},
        {QStringLiteral("captureAllowed"), captureAllowed()},
        {QStringLiteral("permission"), permissionState()},
    };
    const auto bytes = QJsonDocument(report).toJson();
    QSaveFile file(path.toLocalFile());
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

QVariantMap AppController::windowLayout() const
{
    QVariantMap layout{{QStringLiteral("page"), settings_.windowPage()}};
    const auto bounds = settings_.windowBounds();
    const auto* screen = QGuiApplication::screenAt(bounds.center());
    if (bounds.width() >= 640 && bounds.height() >= 560 && screen
        && screen->availableGeometry().contains(bounds)) {
        layout.insert(QStringLiteral("x"), bounds.x());
        layout.insert(QStringLiteral("y"), bounds.y());
        layout.insert(QStringLiteral("width"), bounds.width());
        layout.insert(QStringLiteral("height"), bounds.height());
    }
    return layout;
}

void AppController::saveWindowLayout(const QRect& bounds, const QString& page)
{
    settings_.setWindowLayout(bounds, page);
    settings_.sync();
}

// ---------------------------------------------------------------------------

void AppController::requestPermissions()
{
    if (!captureAllowed() || requestingAccess_ || hookRunning() || status_.state == HookService::State::Starting)
        return;
    // A platform permission dialog can process nested GUI events.
    QScopedValueRollback<bool> requesting(requestingAccess_, true);
    status_.permission = requestAccess_();
    emit statusChanged();
    if (status_.permission.state != platform::PermissionState::Denied) {
        hook_->setEnabled(enabled_);
        startCapture_();
    }
}

void AppController::openPermissionSettings()
{
    if (status_.permission.settingsUri.empty())
        return;
    QDesktopServices::openUrl(QUrl(QString::fromStdString(status_.permission.settingsUri)));
}

void AppController::openConfigDirectory()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(Settings::configDirectory()));
}

void AppController::reloadCustomRules()
{
    if (applicationRulesSupported())
        settings_.sync();
    const QString configDir = Settings::configDirectory();

    LoadReport report;
    diagnostics::milestone(QStringLiteral("  clearing rule sets"));
    RuleEngineRegistry::instance().clearRuleSets();
    RuleEngineRegistry::instance().registerBuiltins();

    diagnostics::milestone(QStringLiteral("  loading rules/*.json"));
    RuleSetLoader::loadRuleSets(configDir, report);

    diagnostics::milestone(QStringLiteral("  loading layouts/*.json"));
    RuleSetLoader::loadLayouts(configDir, hook_->keyMapper(), report);

    diagnostics::milestone(QStringLiteral("  loading german-exceptions.txt"));
    germanExceptions_ = RuleSetLoader::loadGermanExceptions(configDir, report);

    customRulesSummary_ =
        report.errors.isEmpty()
            ? tr("%1 rule set(s), %2 layout override(s), %3 extra exception word(s).")
                  .arg(report.ruleSets)
                  .arg(report.layouts)
                  .arg(report.exceptionWords)
            : report.errors.join(QStringLiteral("\n"));

    diagnostics::milestone(QStringLiteral("  rebuilding the language list"));
    rebuildLanguageList();

    diagnostics::milestone(QStringLiteral("  selecting the engine"));
    if (languageId_.isEmpty()
        || !RuleEngineRegistry::instance().contains(languageId_.toStdString()))
        setLanguageId(QStringLiteral("auto"));
    else
        applyEngine();

    diagnostics::milestone(QStringLiteral("  custom rules loaded"));
    emit customRulesChanged();
}

void AppController::showSettings() { emit settingsWindowRequested(); }

bool AppController::savingSession() const
{
#ifndef QT_NO_SESSIONMANAGER
    return qGuiApp->isSavingSession();
#else
    return false;
#endif
}

void AppController::quit()
{
    QCoreApplication::quit();
}

// ---------------------------------------------------------------------------

QString AppController::vnMethod() const { return vnOptions_.method; }

void AppController::setVnMethod(const QString& method)
{
    const QString normalised =
        method.compare(QStringLiteral("vni"), Qt::CaseInsensitive) == 0 ? QStringLiteral("vni")
                                                                       : QStringLiteral("telex");
    if (vnOptions_.method == normalised)
        return;
    vnOptions_.method = normalised;
    applyEngine();
    settings_.stageEngineOption(QStringLiteral("vi"), QStringLiteral("method"), normalised);
    saveSessionChanges();
    emit vnOptionsChanged();
    emit autoOptionsChanged();
}

void AppController::setLiteralWords(const QString& words)
{
    saveLiteralWordList(words);
}

void AppController::reloadLiteralWords()
{
    settings_.sync();
    const auto latest = QString::fromStdString(settings_.engineOptions(QStringLiteral("auto"))["literalWords"]);
    if (latest != literalWords_) {
        literalWords_ = latest;
        applyEngine();
        emit autoOptionsChanged();
    }
}

QString AppController::saveLiteralWordList(const QString& words, QString expected)
{
    constexpr int maxListSize = 32768;
    if (words.size() > maxListSize)
        return tr("The word list is too long.");
    QStringList checked;
    QSet<QString> seen;
    const auto entries = words.split(QRegularExpression(QStringLiteral("[, \\t\\r\\n]+")), Qt::SkipEmptyParts);
    for (const auto& word : entries) {
        if (word.size() > 256 || std::any_of(word.begin(), word.end(), [](QChar c) {
                return c.isSpace() || c.category() == QChar::Other_Control;
            }))
            return tr("Enter words of up to 256 characters without spaces or control characters.");
        const auto folded = word.toCaseFolded();
        if (!seen.contains(folded)) {
            checked.append(word);
            seen.insert(folded);
        }
    }
    const auto normal = checked.join(QLatin1Char('\n'));
    reloadLiteralWords();
    if (expected != literalWords_)
        return tr("Saved words changed while you were editing. Discard changes to reload them.");
    if (normal == literalWords_)
        return {};
    if (!settings_.saveEngineOptions(QStringLiteral("auto"), {{"literalWords", normal.toStdString()}}))
        return tr("Could not save your literal words.");
    literalWords_ = normal;
    applyEngine();
    emit autoOptionsChanged();
    return {};
}

#define ST_SIMPLE_SETTER(setter, id, options, field, signalName)                                  \
    void AppController::setter(bool value)                                                        \
    {                                                                                             \
        if (options.field == value)                                                               \
            return;                                                                               \
        options.field = value;                                                                    \
        applyEngine();                                                                            \
        settings_.stageEngineOption(QStringLiteral(id), QStringLiteral(#field),                   \
                                    value ? QStringLiteral("true") : QStringLiteral("false"));    \
        saveSessionChanges();                                                                     \
        emit signalName();                                                                        \
        emit autoOptionsChanged();                                                                \
    }

ST_SIMPLE_SETTER(setVnModernTone, "vi", vnOptions_, modernTone, vnOptionsChanged)
ST_SIMPLE_SETTER(setVnSpellCheck, "vi", vnOptions_, spellCheck, vnOptionsChanged)
ST_SIMPLE_SETTER(setVnAutoRestore, "vi", vnOptions_, autoRestore, vnOptionsChanged)
ST_SIMPLE_SETTER(setDeUmlauts, "de", deOptions_, umlauts, deOptionsChanged)
ST_SIMPLE_SETTER(setDeSharpS, "de", deOptions_, sharpS, deOptionsChanged)
ST_SIMPLE_SETTER(setDeCapitalSharpS, "de", deOptions_, capitalSharpS, deOptionsChanged)
ST_SIMPLE_SETTER(setDeDoubleKeyRevert, "de", deOptions_, doubleKeyRevert, deOptionsChanged)
ST_SIMPLE_SETTER(setDeUseExceptions, "de", deOptions_, useExceptions, deOptionsChanged)

#undef ST_SIMPLE_SETTER

bool AppController::accentMode() const
{
    return languageId_ == QStringLiteral("fr") || languageId_ == QStringLiteral("es");
}

QString AppController::accentComposePrefix() const
{
    return accentPrefixFor(languageId_);
}

QString AppController::accentPrefixFor(const QString& id) const
{
    if (id == QStringLiteral("fr") || id == QStringLiteral("es")) {
        const auto options = settings_.engineOptions(id);
        const auto prefix = options.find("composePrefix");
        if (prefix != options.end() && prefix->second == "~")
            return QStringLiteral("~");
    }
    return QStringLiteral("`");
}

bool AppController::restoreAccents() const
{
    return accentOptionsFor(languageId_).value(QStringLiteral("restore")).toBool();
}

QVariantMap AppController::accentOptionsFor(const QString& id) const
{
    const auto options = settings_.engineOptions(id);
    const auto restore = options.find("restoreAccents");
    const bool enabled = !((id == QStringLiteral("fr") || id == QStringLiteral("es"))
        && restore != options.end() && (restore->second == "false" || restore->second == "0"));
    return {{QStringLiteral("restore"), enabled}, {QStringLiteral("prefix"), accentPrefixFor(id)}};
}

bool AppController::saveAccentOptions(const QString& id, bool restore, const QString& prefix)
{
    if ((id != QStringLiteral("fr") && id != QStringLiteral("es"))
        || (prefix != QStringLiteral("~") && prefix != QStringLiteral("`")))
        return false;
    if (!settings_.saveEngineOptions(id, {{"restoreAccents", restore ? "true" : "false"},
                                         {"composePrefix", prefix.toStdString()}}))
        return false;
    if (id == languageId_)
        applyEngine();
    emit accentOptionsChanged();
    return true;
}

void AppController::setAccentComposePrefix(const QString& prefix)
{
    if ((prefix == QStringLiteral("`") || prefix == QStringLiteral("~"))
        && prefix != accentComposePrefix())
        setAccentOption("composePrefix", prefix.toStdString());
}

void AppController::setRestoreAccents(bool restore)
{
    if (restore != restoreAccents())
        setAccentOption("restoreAccents", restore ? "true" : "false");
}

void AppController::setAccentOption(const char* key, const std::string& value)
{
    if (!accentMode())
        return;
    if (!settings_.saveEngineOptions(languageId_, {{key, value}}))
        return;
    applyEngine();
    emit accentOptionsChanged();
}

QString AppController::previewTyping(const QString& raw)
{
    return previewTypingFor(languageId_, raw);
}

int AppController::previewLimit() const
{
    return static_cast<int>(MaxTypingPreviewLength);
}

QString AppController::previewTypingFor(const QString& id, const QString& raw)
{
    TypingPreview preview;
    return replay(preview, id, raw);
}

QString AppController::replayPractice(const QString& id, const QString& raw)
{
    return replay(practice_, id, raw);
}

QString AppController::replay(TypingPreview& preview, const QString& id, const QString& raw)
{
    try {
        return preview.replay(raw, createConfiguredEngine(id));
    } catch (...) {
        qWarning("Typing preview could not apply the selected mode.");
    }
    return preview.replay(raw, nullptr);
}

QVariant AppController::editPractice(bool literal)
{
    const auto edited = practice_.edit(literal ? KeyKind::Escape : KeyKind::UndoComposition);
    return edited ? QVariant(*edited) : QVariant();
}

QString AppController::practiceSample(const QString& id) const
{
    if (id == QStringLiteral("fr"))
        return tr("Bonjour, comment ca va? Je suis etudiant. O%1gu?").arg(accentPrefixFor(id));
    if (id == QStringLiteral("es"))
        return tr("%1?Manana? Buenos dias. Hablo espanol.").arg(accentPrefixFor(id));
    if (id == QStringLiteral("de"))
        return tr("Ich moechte Kaffee. Die Strasse ist offen.");
    if (id == QStringLiteral("auto-de-en"))
        return tr("Ich moechte coffee. Die Strasse ist offen.");
    if (id == QStringLiteral("auto-fr-en"))
        return tr("Bonjour, comment ca va? I met l'etudiant yesterday.");
    if (id == QStringLiteral("auto-es-en"))
        return tr("Buenos dias! I will send the report manana.");
    if (id == QStringLiteral("auto-european"))
        return tr("Ich moechte coffee. Bonjour, comment ca va? Hasta manana.");
    if (id == QStringLiteral("auto-multilingual"))
        return vnOptions_.method == QStringLiteral("vni")
            ? tr("He6n1 coffee. Ich moechte Strasse. Bonjour, l'etudiant arrive. Hasta manana.")
            : tr("heens coffee. Ich moechte Strasse. Bonjour, l'etudiant arrive. Hasta manana.");
    if (id == QStringLiteral("vi") || id == QStringLiteral("auto") || id == QStringLiteral("auto-vi-en"))
        return vnOptions_.method == QStringLiteral("vni")
            ? QStringLiteral("Ho6m nay to6i 9e6n1 New York")
            : QStringLiteral("hoom nay tooi ddeens New York");
    return {};
}

QString AppController::describeMode(const QString& id) const
{
    if (id == QStringLiteral("vi"))
        return tr("Vietnamese with Telex or VNI.");
    if (id == QStringLiteral("de"))
        return tr("Compose German umlauts and sharp S from ae, oe, ue and ss.");
    if (id == QStringLiteral("fr"))
        return tr("Restore French accents and enter explicit compose sequences.");
    if (id == QStringLiteral("es"))
        return tr("Restore Spanish accents and enter explicit compose sequences.");
    if (id == QStringLiteral("auto"))
        return tr("Vietnamese first, with English and German context.");
    if (id == QStringLiteral("auto-vi-en"))
        return tr("Vietnamese first, with English context.");
    if (id == QStringLiteral("auto-european"))
        return tr("Mix English, German, French and Spanish.");
    if (id == QStringLiteral("auto-multilingual"))
        return tr("Experimental five-language mode.");
    if (automaticProfile(id.toStdString()))
        return tr("Mix both languages in the same text.");
    return tr("Use locally loaded rules for this mode.");
}

} // namespace st
