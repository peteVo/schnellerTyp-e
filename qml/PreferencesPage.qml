// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

RetroScrollView {
    id: preferencesScroll

    objectName: "preferencesPage"
    property string section: "languages"
    property string language: App.accentMode ? App.languageId : App.usesVietnamese ? "vi" : App.usesGerman ? "de" : "fr"

    function openLanguage(id) {
        if (["vi", "de", "fr", "es"].includes(id)) {
            section = "languages"
            language = id
        } else {
            section = "literal"
        }
    }

    onSectionChanged: { if (contentItem) contentItem.contentY = 0 }

    function focusShortcuts() {
        shortcutPicker.forceActiveFocus(Qt.TabFocusReason)
    }

    component PreferenceRow: RowLayout {
        required property string caption
        id: row
        spacing: 12

        RetroLabel {
            objectName: "preferenceCaption"
            Layout.preferredWidth: Theme.fontSizeControl * 8
            text: row.caption
            wrapMode: Text.WordWrap
        }
    }

    ColumnLayout {
        width: Math.min(640, preferencesScroll.availableWidth - 24)
        x: (preferencesScroll.availableWidth - width) / 2
        spacing: 18

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Preferences")
            color: Theme.textPrimary
            font.pixelSize: Theme.fontSizeHeading
            font.weight: Font.DemiBold
        }
        PreferenceRow {
            caption: qsTr("Section")
            RetroCombo {
                id: sectionPicker
                Layout.preferredWidth: Math.max(220, Theme.fontSizeControl * 12)
                objectName: "preferencesSection"
                readonly property var sections: ["languages", "literal", "shortcuts", "appearance"]
                model: [qsTr("Language settings"), qsTr("Literal words"), qsTr("Shortcuts"), qsTr("Appearance")]
                currentIndex: sections.indexOf(preferencesScroll.section)
                Accessible.name: qsTr("Preferences section")
                onActivated: index => preferencesScroll.section = sections[index]
            }
        }

        PreferenceRow {
            caption: qsTr("Language")
            visible: preferencesScroll.section === "languages"
            RetroCombo {
                id: languagePicker
                objectName: "preferencesLanguage"
                Layout.preferredWidth: Math.max(220, Theme.fontSizeControl * 12)
                readonly property var ids: ["vi", "de", "fr", "es"]
                model: [qsTr("Vietnamese"), qsTr("German"), qsTr("French"), qsTr("Spanish")]
                currentIndex: ids.indexOf(preferencesScroll.language)
                Accessible.name: qsTr("Language preferences")
                onActivated: index => preferencesScroll.language = ids[index]
            }
        }

        ColumnLayout {
            id: accentOptions
            Layout.fillWidth: true
            visible: preferencesScroll.section === "languages" && (mode === "fr" || mode === "es")
            spacing: 10
            readonly property string mode: preferencesScroll.language
            property var values: App.accentOptionsFor(mode)
            property string message: ""

            function save(restore, prefix, target = mode) {
                const saved = App.saveAccentOptions(target, restore, prefix)
                values = App.accentOptionsFor(mode)
                message = saved ? "" : qsTr("Could not save accent options.")
            }

            onModeChanged: { values = App.accentOptionsFor(mode); message = "" }
            Connections {
                target: App
                function onAccentOptionsChanged() { accentOptions.values = App.accentOptionsFor(accentOptions.mode) }
            }

            RetroConfirmDialog {
                id: resetAccent
                objectName: "confirmAccentReset"
                property string targetMode: ""
                onAboutToShow: targetMode = accentOptions.mode
                title: targetMode === "es" ? qsTr("Reset Spanish accents?") : qsTr("Reset French accents?")
                message: qsTr("Turn on accent restoration and use the backtick as the compose prefix. Other languages keep their settings.")
                onAccepted: accentOptions.save(true, "`", targetMode)
            }

            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("These settings apply in the standalone mode. Automatic profiles do not use the standalone compose prefix.")
                color: Theme.textSecondary
                wrapMode: Text.WordWrap
            }
            RetroSwitch {
                objectName: "restoreStandaloneAccents"
                Layout.fillWidth: true
                text: qsTr("Restore accents")
                checked: accentOptions.values.restore
                Accessible.description: qsTr("Restore accents in recognized words. Explicit compose works either way.")
                onToggled: accentOptions.save(checked, accentOptions.values.prefix)
            }
            PreferenceRow {
                caption: qsTr("Compose prefix")
                RetroCombo {
                    objectName: "standaloneComposePrefix"
                    Layout.preferredWidth: 180
                    model: [qsTr("Backtick (`)"), qsTr("Tilde (~)")]
                    currentIndex: accentOptions.values.prefix === "~" ? 1 : 0
                    Accessible.name: qsTr("Compose prefix")
                    onActivated: index => accentOptions.save(accentOptions.values.restore, index === 1 ? "~" : "`")
                }
            }
            RetroButton {
                objectName: "resetAccentOptions"
                text: qsTr("Reset accent options")
                onClicked: resetAccent.open()
            }
            RetroLabel { visible: text.length > 0; color: Theme.danger; text: accentOptions.message }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: preferencesScroll.section === "languages" && preferencesScroll.language === "vi"
            spacing: 12

            RetroLabel {
                text: qsTr("Vietnamese typing")
                color: Theme.accent
                font.pixelSize: Theme.fontSizeBody
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Used by Vietnamese mode and Automatic profiles that include Vietnamese.")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSmall
                wrapMode: Text.WordWrap
            }
            PreferenceRow {
                caption: qsTr("Input method")
                RetroCombo {
                    id: vnMethodPicker
                    objectName: "preferencesMethod"
                    Layout.preferredWidth: Math.max(220, Theme.fontSizeControl * 12)
                    model: [qsTr("Telex"), qsTr("VNI")]
                    currentIndex: App.vnMethod === "vni" ? 1 : 0
                    Accessible.name: qsTr("Vietnamese input method")
                    onActivated: (index) => App.vnMethod = index === 1 ? "vni" : "telex"
                }
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Modern tone placement")
                checked: App.vnModernTone
                Accessible.name: qsTr("Modern Vietnamese tone placement")
                Accessible.description: qsTr("Use hoà and thuỷ instead of hòa and thủy.")
                onToggled: App.vnModernTone = checked
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Spelling check")
                checked: App.vnSpellCheck
                Accessible.name: qsTr("Vietnamese spelling check")
                Accessible.description: qsTr("Reject diacritics that create impossible syllables.")
                onToggled: App.vnSpellCheck = checked
            }
            RetroSwitch {
                objectName: "restoreVietnameseWords"
                Layout.fillWidth: true
                text: enabled ? qsTr("Restore non-Vietnamese words")
                              : qsTr("Restore non-Vietnamese words (requires Spelling check)")
                checked: App.vnAutoRestore
                enabled: App.vnSpellCheck
                Accessible.name: text
                Accessible.description: qsTr("Put original keystrokes back when a completed word is not Vietnamese.")
                onToggled: App.vnAutoRestore = checked
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: preferencesScroll.section === "languages" && preferencesScroll.language === "de"
            spacing: 12

            RetroLabel {
                text: qsTr("German")
                color: Theme.accent
                font.pixelSize: Theme.fontSizeBody
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Used by German mode and Automatic profiles that include German.")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSmall
                wrapMode: Text.WordWrap
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Umlauts")
                checked: App.deUmlauts
                Accessible.name: qsTr("German umlauts")
                Accessible.description: qsTr("Convert ae, oe, and ue to their umlaut forms.")
                onToggled: App.deUmlauts = checked
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Sharp S")
                checked: App.deSharpS
                Accessible.name: qsTr("German sharp S")
                Accessible.description: qsTr("Convert ss to sharp S.")
                onToggled: App.deSharpS = checked
            }
            RetroSwitch {
                objectName: "capitalSharpS"
                Layout.fillWidth: true
                text: enabled ? qsTr("Capital sharp S") : qsTr("Capital sharp S (requires Sharp S)")
                checked: App.deCapitalSharpS
                enabled: App.deSharpS
                Accessible.name: enabled ? qsTr("Capital German sharp S") : text
                Accessible.description: qsTr("Use ẞ for uppercase sharp S.")
                onToggled: App.deCapitalSharpS = checked
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Exception dictionary")
                checked: App.deUseExceptions
                Accessible.name: qsTr("German exception dictionary")
                Accessible.description: qsTr("Keep words such as Dauer and Wasser literal.")
                onToggled: App.deUseExceptions = checked
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Double-key undo")
                checked: App.deDoubleKeyRevert
                Accessible.name: qsTr("German double-key undo")
                Accessible.description: qsTr("Type the changed key again to restore the plain letters.")
                onToggled: App.deDoubleKeyRevert = checked
            }
        }

        PersonalWords {
            Layout.fillWidth: true
            visible: preferencesScroll.section === "literal"
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10
            visible: preferencesScroll.section === "shortcuts"
            RetroLabel {
                text: qsTr("Keyboard shortcuts")
                color: Theme.accent
                font.pixelSize: Theme.fontSizeBody
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Press and release the selected modifiers together to cycle modes and pause. Use left Alt for shortcuts. Right Alt is reserved for AltGr.")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSmall
                wrapMode: Text.WordWrap
            }
            PreferenceRow {
                caption: qsTr("Cycle modes")
                RetroCombo {
                    id: shortcutPicker
                    Layout.preferredWidth: Math.min(280, preferencesScroll.availableWidth - 8)
                    model: App.cycleChordOptions
                    textRole: "label"
                    currentIndex: {
                        for (let i = 0; i < App.cycleChordOptions.length; ++i)
                            if (App.cycleChordOptions[i].value === App.cycleChord) return i
                        return 0
                    }
                    Accessible.name: qsTr("Mode cycling shortcut")
                    onActivated: (index) => App.cycleChord = App.cycleChordOptions[index].value
                }
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Fixed shortcuts")
                font.weight: Font.DemiBold
            }
            Repeater {
                model: [
                    {key: qsTr("Escape"), explanation: qsTr("Keep the active word literal.")},
                    {key: qsTr("Ctrl+Alt+Z"), explanation: qsTr("Undo the last composition edit in supported modes.")},
                    {key: qsTr("Ctrl+Alt+V"), explanation: qsTr("Force Vietnamese for the current word when the active Automatic profile includes it.")},
                    {key: qsTr("Ctrl+Alt+L"), explanation: qsTr("Learn a literal word in compatible native Fcitx fields. Use the literal words panel on Windows.")}
                ]
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    RetroKeycap { text: modelData.key; Layout.preferredWidth: 100 }
                    RetroLabel {
                        Layout.fillWidth: true
                        text: modelData.explanation
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            property bool saveFailed: false
            id: appearanceOptions
            visible: preferencesScroll.section === "appearance"
            RetroLabel {
                text: qsTr("Appearance")
                color: Theme.textPrimary
                font.pixelSize: Theme.textSize(15)
                font.weight: Font.DemiBold
            }
            PreferenceRow {
                caption: qsTr("Theme")
                RetroCombo {
                    id: appearancePicker
                    objectName: "appearancePicker"
                    readonly property var choices: ["system", "retro-light", "retro-dark", "system-colors"]
                    Layout.preferredWidth: 240
                    model: [qsTr("System"), qsTr("Retro Light"), qsTr("Retro Dark"), qsTr("System colors")]
                    currentIndex: choices.indexOf(App.appearance)
                    Accessible.name: qsTr("Application appearance")
                    Accessible.description: qsTr("Choose System colors to use your accessibility palette.")
                    onActivated: index => {
                        appearanceOptions.saveFailed = !App.saveAppearance(choices[index])
                        if (appearanceOptions.saveFailed)
                            currentIndex = Qt.binding(() => choices.indexOf(App.appearance))
                    }
                }
            }
            RetroLabel { visible: appearanceOptions.saveFailed; color: Theme.danger; text: qsTr("Could not save appearance.") }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
