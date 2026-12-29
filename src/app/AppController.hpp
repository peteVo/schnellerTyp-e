// SPDX-License-Identifier: MIT
//
// The only class that both halves of the application know about.
//
// QML talks to it through properties and Q_INVOKABLE methods; the hook service
// talks to it through a callback that is marshalled onto the GUI thread with a
// queued connection. Neither side ever touches the other directly, which is
// what keeps the hook off the Qt event loop and the Qt event loop out of the
// OS keyboard callback.

#pragma once

#include "app/Settings.hpp"
#include "app/TypingPreview.hpp"
#include "core/LanguageRuleEngine.hpp"
#include "core/german/GermanRuleEngine.hpp"
#include "hook/HookService.hpp"

#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>

#include <functional>
#include <memory>

namespace st {

namespace smoke { struct CaptureFixture; }

class AppController : public QObject {
    Q_OBJECT

    // --- master state -------------------------------------------------------
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool unsavedPreferences READ unsavedPreferences NOTIFY unsavedPreferencesChanged)
    Q_PROPERTY(QString languageId READ languageId WRITE setLanguageId NOTIFY languageChanged)
    Q_PROPERTY(QVariantList languages READ languages NOTIFY languagesChanged)
    Q_PROPERTY(QString trayBadge READ trayBadge NOTIFY trayBadgeChanged)
    Q_PROPERTY(bool trayAvailable READ trayAvailable NOTIFY trayAvailableChanged)
    Q_PROPERTY(bool firstLaunch READ firstLaunch CONSTANT)
    Q_PROPERTY(QString languageName READ languageName NOTIFY languageChanged)
    Q_PROPERTY(bool automaticMode READ automaticMode NOTIFY languageChanged)
    Q_PROPERTY(bool usesVietnamese READ usesVietnamese NOTIFY languageChanged)
    Q_PROPERTY(bool usesGerman READ usesGerman NOTIFY languageChanged)

    // --- shortcut -----------------------------------------------------------
    Q_PROPERTY(QString cycleChord READ cycleChord WRITE setCycleChord NOTIFY cycleChordChanged)
    Q_PROPERTY(QString cycleChordName READ cycleChordName NOTIFY cycleChordChanged)
    Q_PROPERTY(QVariantList cycleChordOptions READ cycleChordOptions CONSTANT)
    Q_PROPERTY(QString appearance READ appearance WRITE setAppearance NOTIFY appearanceChanged)
    Q_PROPERTY(QVariantMap presentationPalette READ presentationPalette NOTIFY appearanceChanged)
    Q_PROPERTY(int previewLimit READ previewLimit CONSTANT)

    // --- diagnostics --------------------------------------------------------
    Q_PROPERTY(QString hookState READ hookState NOTIFY statusChanged)
    Q_PROPERTY(QString captureStatus READ captureStatus NOTIFY statusChanged)
    Q_PROPERTY(bool captureAllowed READ captureAllowed CONSTANT)
    Q_PROPERTY(QString buildRevision READ buildRevision CONSTANT)
    Q_PROPERTY(bool applicationRulesSupported READ applicationRulesSupported CONSTANT)
    Q_PROPERTY(QString hookMessage READ hookMessage NOTIFY statusChanged)
    Q_PROPERTY(bool hookRunning READ hookRunning NOTIFY statusChanged)
    Q_PROPERTY(QString permissionState READ permissionState NOTIFY statusChanged)
    Q_PROPERTY(QString permissionDetail READ permissionDetail NOTIFY statusChanged)
    Q_PROPERTY(bool permissionActionable READ permissionActionable NOTIFY statusChanged)
    Q_PROPERTY(QString injectorBackend READ injectorBackend NOTIFY statusChanged)
    Q_PROPERTY(QString platformName READ platformName CONSTANT)
    Q_PROPERTY(bool canSuppress READ canSuppress NOTIFY statusChanged)
    Q_PROPERTY(QString configDirectory READ configDirectory CONSTANT)
    Q_PROPERTY(QString customRulesSummary READ customRulesSummary NOTIFY customRulesChanged)

    // --- Vietnamese ---------------------------------------------------------
    Q_PROPERTY(QString vnMethod READ vnMethod WRITE setVnMethod NOTIFY vnOptionsChanged)
    Q_PROPERTY(bool vnModernTone READ vnModernTone WRITE setVnModernTone NOTIFY vnOptionsChanged)
    Q_PROPERTY(bool vnSpellCheck READ vnSpellCheck WRITE setVnSpellCheck NOTIFY vnOptionsChanged)
    Q_PROPERTY(bool vnAutoRestore READ vnAutoRestore WRITE setVnAutoRestore NOTIFY vnOptionsChanged)

    // --- German -------------------------------------------------------------
    Q_PROPERTY(bool deUmlauts READ deUmlauts WRITE setDeUmlauts NOTIFY deOptionsChanged)
    Q_PROPERTY(bool deSharpS READ deSharpS WRITE setDeSharpS NOTIFY deOptionsChanged)
    Q_PROPERTY(bool deCapitalSharpS READ deCapitalSharpS WRITE setDeCapitalSharpS
                   NOTIFY deOptionsChanged)
    Q_PROPERTY(bool deDoubleKeyRevert READ deDoubleKeyRevert WRITE setDeDoubleKeyRevert
                   NOTIFY deOptionsChanged)
    Q_PROPERTY(bool deUseExceptions READ deUseExceptions WRITE setDeUseExceptions
                   NOTIFY deOptionsChanged)
    Q_PROPERTY(QString literalWords READ literalWords WRITE setLiteralWords
                   NOTIFY autoOptionsChanged)

    // --- Standalone accent modes --------------------------------------------
    Q_PROPERTY(bool accentMode READ accentMode NOTIFY languageChanged)
    Q_PROPERTY(QString accentComposePrefix READ accentComposePrefix WRITE setAccentComposePrefix
                   NOTIFY accentOptionsChanged)
    Q_PROPERTY(bool restoreAccents READ restoreAccents WRITE setRestoreAccents
                   NOTIFY accentOptionsChanged)

public:
    explicit AppController(bool allowCapture, QObject* parent = nullptr);
    ~AppController() override;

    /// Wire up the hook and restore the persisted configuration. Called once
    /// from main() after the QML engine exists.
    void initialise();

    void setTrayAvailable(bool value)
    {
        if (trayAvailable_ == value)
            return;
        trayAvailable_ = value;
        emit trayAvailableChanged();
    }
    bool eventFilter(QObject* watched, QEvent* event) override;

    // --- properties ---------------------------------------------------------
    [[nodiscard]] bool         enabled() const { return enabled_; }
    [[nodiscard]] bool         unsavedPreferences() const { return unsavedPreferences_; }
    Q_INVOKABLE void saveSessionChanges();
    void                       setEnabled(bool enabled);
    [[nodiscard]] QString      languageId() const { return languageId_; }
    void                       setLanguageId(const QString& id);
    [[nodiscard]] QString      languageName() const;
    [[nodiscard]] QVariantList languages() const { return languages_; }
    [[nodiscard]] QString      trayBadge() const;
    [[nodiscard]] bool         trayAvailable() const { return trayAvailable_; }
    [[nodiscard]] bool         firstLaunch() const { return firstLaunch_; }
    [[nodiscard]] bool         automaticMode() const;
    [[nodiscard]] bool         usesVietnamese() const;
    [[nodiscard]] bool         usesGerman() const;

    /// The cycle shortcut, as "ctrl+shift" / "ctrl+alt" / "alt+shift" / "none".
    [[nodiscard]] QString      cycleChord() const;
    void                       setCycleChord(const QString& chord);
    /// The same thing spelled for humans, e.g. "Ctrl + Shift".
    [[nodiscard]] QString      cycleChordName() const;
    /// [{ value, label }, …] for the settings window.
    [[nodiscard]] QVariantList cycleChordOptions() const;
    [[nodiscard]] QString appearance() const { return settings_.appearance(); }
    void setAppearance(const QString& choice);
    [[nodiscard]] QVariantMap presentationPalette() const;

    [[nodiscard]] QString hookState() const;
    [[nodiscard]] QString captureStatus() const;
    [[nodiscard]] bool captureAllowed() const { return bool(startCapture_); }
    [[nodiscard]] QString buildRevision() const;
    [[nodiscard]] bool applicationRulesSupported() const;
    [[nodiscard]] QString hookMessage() const { return QString::fromStdString(status_.message); }
    [[nodiscard]] bool    hookRunning() const;
    [[nodiscard]] QString permissionState() const;
    [[nodiscard]] QString permissionDetail() const
    {
        return QString::fromStdString(status_.permission.detail);
    }
    [[nodiscard]] bool    permissionActionable() const;
    [[nodiscard]] QString injectorBackend() const
    {
        return QString::fromStdString(status_.injectorBackend);
    }
    [[nodiscard]] QString platformName() const;
    [[nodiscard]] bool    canSuppress() const { return status_.canSuppress; }
    [[nodiscard]] QString configDirectory() const { return Settings::configDirectory(); }
    [[nodiscard]] QString customRulesSummary() const { return customRulesSummary_; }

    [[nodiscard]] QString vnMethod() const;
    void                  setVnMethod(const QString& method);
    [[nodiscard]] bool    vnModernTone() const { return vnOptions_.modernTone; }
    void                  setVnModernTone(bool value);
    [[nodiscard]] bool    vnSpellCheck() const { return vnOptions_.spellCheck; }
    void                  setVnSpellCheck(bool value);
    [[nodiscard]] bool    vnAutoRestore() const { return vnOptions_.autoRestore; }
    void                  setVnAutoRestore(bool value);

    [[nodiscard]] bool deUmlauts() const { return deOptions_.umlauts; }
    void               setDeUmlauts(bool value);
    [[nodiscard]] bool deSharpS() const { return deOptions_.sharpS; }
    void               setDeSharpS(bool value);
    [[nodiscard]] bool deCapitalSharpS() const { return deOptions_.capitalSharpS; }
    void               setDeCapitalSharpS(bool value);
    [[nodiscard]] bool deDoubleKeyRevert() const { return deOptions_.doubleKeyRevert; }
    void               setDeDoubleKeyRevert(bool value);
    [[nodiscard]] bool deUseExceptions() const { return deOptions_.useExceptions; }
    void               setDeUseExceptions(bool value);
    [[nodiscard]] QString literalWords() const { return literalWords_; }
    void                  setLiteralWords(const QString& words);

    [[nodiscard]] bool    accentMode() const;
    [[nodiscard]] QString accentComposePrefix() const;
    void                  setAccentComposePrefix(const QString& prefix);
    [[nodiscard]] bool    restoreAccents() const;
    void                  setRestoreAccents(bool restore);

    // --- actions ------------------------------------------------------------
public slots:
    void toggleEnabled();
    /// Step through the configured languages — the tray's middle-click action.
    void cycleLanguage();
    /// Step through the languages and then Off, wrapping back to the first
    /// language. This is what the keyboard chord drives.
    void cycleLanguageOrOff();
    void requestPermissions();
    void openPermissionSettings();
    void openConfigDirectory();
    void reloadCustomRules();
    void showSettings();
    bool savingSession() const;
    void quit();
    Q_INVOKABLE QString previewTyping(const QString& raw);
    [[nodiscard]] int previewLimit() const;
    Q_INVOKABLE QString previewTypingFor(const QString& id, const QString& raw);
    Q_INVOKABLE QString replayPractice(const QString& id, const QString& raw);
    Q_INVOKABLE bool practiceSupportsEdits() const { return practice_.supportsEdits(); }
    Q_INVOKABLE QVariant editPractice(bool literal);
    Q_INVOKABLE QString practiceSample(const QString& id) const;
    Q_INVOKABLE QString accentPrefixFor(const QString& id) const;
    Q_INVOKABLE QVariantMap accentOptionsFor(const QString& id) const;
    Q_INVOKABLE bool saveAccentOptions(const QString& id, bool restore, const QString& prefix);
    Q_INVOKABLE bool saveAppearance(const QString& choice);
    Q_INVOKABLE void reloadLiteralWords();
    Q_INVOKABLE QString saveLiteralWordList(const QString& words, QString expected);
    QString saveLiteralWordList(const QString& words) { return saveLiteralWordList(words, literalWords_); }
    Q_INVOKABLE bool exportDiagnostics(const QUrl& path) const;
    Q_INVOKABLE QVariantMap windowLayout() const;
    Q_INVOKABLE QVariantList applicationRules() const;
    Q_INVOKABLE QString saveApplicationRules(const QVariantList& rows, const QVariantList& expected);
    QString saveApplicationRules(const QVariantList& rows) { return saveApplicationRules(rows, applicationRules()); }
    void saveWindowLayout(const QRect& bounds, const QString& page);

signals:
    void trayAvailableChanged();
    void unsavedPreferencesChanged();
    void enabledChanged();
    void languageChanged();
    void languagesChanged();
    void trayBadgeChanged();
    void statusChanged();
    void vnOptionsChanged();
    void deOptionsChanged();
    void autoOptionsChanged();
    void accentOptionsChanged();
    void customRulesChanged();
    void cycleChordChanged();
    void appearanceChanged();
    /// Emitted when the tray or a second instance asks for the window.
    void settingsWindowRequested();
    void quitRequested();

private:
    friend struct smoke::CaptureFixture;
    QString replay(TypingPreview& preview, const QString& id, const QString& raw);
    void rebuildLanguageList();
    void applyEngine();
    void setAccentOption(const char* key, const std::string& value);
    [[nodiscard]] EnginePtr createConfiguredEngine(const QString& id) const;
    [[nodiscard]] QString describeMode(const QString& id) const;
    void onStatus(HookService::Status status);

    Settings                         settings_;
    const bool                       firstLaunch_ = settings_.isNewProfile();
    TypingPreview                    practice_;
    std::unique_ptr<HookService>     hook_;
    HookService::Status              status_;
    QVariantList                     languages_;
    QString                          languageId_;
    QString                          customRulesSummary_;
    QString                          literalWords_;
    bool                             enabled_ = true;
    bool                             unsavedPreferences_ = false;
    // Installed before QML registration. --no-hook leaves the native action empty.
    std::function<void()> startCapture_;
    std::function<platform::PermissionInfo()> requestAccess_;
    bool                             requestingAccess_ = false;
    bool                             trayAvailable_ = false;

    // Mirrors of the engine option structs so QML can bind to them without the
    // engine having to exist yet.
    struct VnOptions {
        QString method      = QStringLiteral("telex");
        bool    modernTone  = false;
        bool    spellCheck  = true;
        bool    autoRestore = true;
    } vnOptions_;

    struct DeOptions {
        bool umlauts         = true;
        bool sharpS          = true;
        bool capitalSharpS   = false;
        bool doubleKeyRevert = true;
        bool useExceptions   = true;
    } deOptions_;

    GermanRuleEngine::ExceptionTable germanExceptions_;
};

} // namespace st
