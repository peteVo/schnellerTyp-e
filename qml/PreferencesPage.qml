// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ScrollView {
    id: preferencesScroll

    objectName: "preferencesPage"
    property string section: "languages"
    property string language: App.accentMode ? App.languageId : App.usesVietnamese ? "vi" : App.usesGerman ? "de" : "fr"

    function openLanguage(id) {
        section = "languages"
        if (["vi", "de", "fr", "es"].includes(id))
            language = id
        else if (id.startsWith("auto-") && ["vi", "de", "fr", "es"].includes(id.slice(5, 7)))
            language = id.slice(5, 7)
    }

    onSectionChanged: { if (contentItem) contentItem.contentY = 0 }

    clip: true
    contentWidth: availableWidth
    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        width: Math.min(640, preferencesScroll.availableWidth - 24)
        x: (preferencesScroll.availableWidth - width) / 2
        spacing: 18

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Preferences")
            color: Theme.textPrimary
            font.pixelSize: 18
            font.weight: Font.DemiBold
        }
        RetroCombo {
            id: sectionPicker
            objectName: "preferencesSection"
            readonly property var sections: ["languages", "literal", "shortcuts", "appearance"]
            model: [qsTr("Language settings"), qsTr("Literal words"), qsTr("Shortcuts"), qsTr("Appearance")]
            currentIndex: sections.indexOf(preferencesScroll.section)
            Accessible.name: qsTr("Preferences section")
            onActivated: index => preferencesScroll.section = sections[index]
        }

        RetroCombo {
            id: languagePicker
            readonly property var ids: ["vi", "de", "fr", "es"]
            visible: preferencesScroll.section === "languages"
            model: [qsTr("Vietnamese"), qsTr("German"), qsTr("French"), qsTr("Spanish")]
            currentIndex: ids.indexOf(preferencesScroll.language)
            Accessible.name: qsTr("Language preferences")
            onActivated: index => preferencesScroll.language = ids[index]
        }

        ColumnLayout {
            id: accentOptions
            Layout.fillWidth: true
            visible: preferencesScroll.section === "languages" && (mode === "fr" || mode === "es")
            spacing: 10
            readonly property string mode: preferencesScroll.language
            property var values: App.accentOptionsFor(mode)
            property string message: ""

            function save(restore, prefix) {
                const saved = App.saveAccentOptions(mode, restore, prefix)
                values = App.accentOptionsFor(mode)
                message = saved ? "" : qsTr("Could not save accent options.")
            }

            onModeChanged: { values = App.accentOptionsFor(mode); message = "" }
            Connections {
                target: App
                function onAccentOptionsChanged() { accentOptions.values = App.accentOptionsFor(accentOptions.mode) }
            }

            Dialog {
                id: resetAccent
                anchors.centerIn: Overlay.overlay
                title: qsTr("Reset these accent settings?")
                modal: true
                standardButtons: Dialog.Ok | Dialog.Cancel
                onAccepted: accentOptions.save(true, "`")
                contentItem: RetroLabel {
                    text: qsTr("This restores lexical accents and the backtick prefix for the selected language.")
                    wrapMode: Text.WordWrap
                }
            }

            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("These settings apply in the standalone mode. Automatic profiles do not use the standalone compose prefix.")
                color: Theme.textSecondary
                wrapMode: Text.WordWrap
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Restore accents")
                checked: accentOptions.values.restore
                Accessible.description: qsTr("Restore accents in recognized words. Explicit compose works either way.")
                onToggled: accentOptions.save(checked, accentOptions.values.prefix)
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                RetroLabel { text: qsTr("Compose prefix") }
                RetroCombo {
                    Layout.preferredWidth: 180
                    model: [qsTr("Backtick (`)"), qsTr("Tilde (~)")]
                    currentIndex: accentOptions.values.prefix === "~" ? 1 : 0
                    Accessible.name: qsTr("Compose prefix")
                    onActivated: index => accentOptions.save(accentOptions.values.restore, index === 1 ? "~" : "`")
                }
            }
            RetroButton { text: qsTr("Reset accent options"); onClicked: resetAccent.open() }
            RetroLabel { visible: text.length > 0; color: Theme.danger; text: accentOptions.message }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: preferencesScroll.section === "languages" && preferencesScroll.language === "vi"
            spacing: 12

            RetroLabel {
                text: qsTr("Vietnamese")
                color: Theme.accent
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Used by Vietnamese mode and Automatic profiles that include Vietnamese.")
                color: Theme.textSecondary
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            RetroCombo {
                id: vnMethodPicker
                Layout.preferredWidth: 220
                model: [qsTr("Telex"), qsTr("VNI")]
                currentIndex: App.vnMethod === "vni" ? 1 : 0
                Accessible.name: qsTr("Vietnamese input method")
                onActivated: (index) => App.vnMethod = index === 1 ? "vni" : "telex"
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
                Layout.fillWidth: true
                text: qsTr("Restore non-Vietnamese words")
                checked: App.vnAutoRestore
                enabled: App.vnSpellCheck
                Accessible.name: qsTr("Restore non-Vietnamese words")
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
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Used by German mode and Automatic profiles that include German.")
                color: Theme.textSecondary
                font.pixelSize: 12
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
                Layout.fillWidth: true
                text: qsTr("Capital sharp S")
                checked: App.deCapitalSharpS
                enabled: App.deSharpS
                Accessible.name: qsTr("Capital German sharp S")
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
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Hold the selected modifiers, then release them without pressing another key to cycle modes and pause.")
                color: Theme.textSecondary
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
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
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }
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
            RetroLabel { visible: appearanceOptions.saveFailed; color: Theme.danger; text: qsTr("Could not save appearance.") }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
