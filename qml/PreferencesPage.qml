// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ScrollView {
    id: preferencesScroll

    property string literalWordsDraft: App.literalWords
    property bool literalWordsDirty: false

    Connections {
        target: App
        function onAutoOptionsChanged() {
            if (!preferencesScroll.literalWordsDirty)
                preferencesScroll.literalWordsDraft = App.literalWords
        }
    }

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
        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Shape how each writing mode handles your words.")
            color: Theme.textSecondary
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: App.accentMode
            spacing: 12

            RetroLabel {
                text: App.languageName
                color: Theme.accent
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroSwitch {
                Layout.fillWidth: true
                text: qsTr("Restore accents")
                checked: App.restoreAccents
                Accessible.name: qsTr("Restore accents")
                Accessible.description: qsTr("Restore accents in recognized words. Explicit compose works either way.")
                onToggled: App.restoreAccents = checked
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                RetroLabel { text: qsTr("Compose prefix") }
                RetroCombo {
                    id: composePrefixPicker
                    Layout.preferredWidth: 180
                    model: [qsTr("Backtick (`)"), qsTr("Tilde (~)")]
                    currentIndex: App.accentComposePrefix === "~" ? 1 : 0
                    Accessible.name: qsTr("Compose prefix")
                    onActivated: (index) => App.accentComposePrefix = index === 1 ? "~" : "`"
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: App.usesVietnamese
            spacing: 12

            RetroLabel {
                text: App.automaticMode ? qsTr("Vietnamese in Automatic") : qsTr("Vietnamese")
                color: Theme.accent
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Telex or VNI rules used when Automatic finds a valid Vietnamese candidate.")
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

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle; visible: !App.accentMode }

        ColumnLayout {
            Layout.fillWidth: true
            visible: App.usesGerman
            spacing: 12

            RetroLabel {
                text: App.automaticMode ? qsTr("German in Automatic") : qsTr("German")
                color: Theme.accent
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("German typing rules used when Automatic recognizes German.")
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

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle; visible: !App.accentMode }

        ColumnLayout {
            Layout.fillWidth: true
            visible: App.automaticMode
            spacing: 10

            RetroLabel {
                text: qsTr("Always keep literal")
                color: Theme.accent
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Words in this list are left as typed, one per line.")
                color: Theme.textSecondary
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            RetroEditor {
                id: literalWordsInput
                font.family: Theme.fontFamily
                Layout.fillWidth: true
                Layout.preferredHeight: 110
                text: preferencesScroll.literalWordsDraft
                wrapMode: TextEdit.Wrap
                selectByMouse: true
                Accessible.name: qsTr("Literal words")
                Accessible.description: qsTr("Enter one word per line that Automatic should always leave unchanged.")
                onTextChanged: {
                    preferencesScroll.literalWordsDraft = text
                    preferencesScroll.literalWordsDirty = text !== App.literalWords
                }
                color: Theme.textPrimary
                selectionColor: Theme.accent
                selectedTextColor: Theme.accentText
                leftPadding: 12
                rightPadding: 12
                topPadding: 10
                bottomPadding: 10
                font.pixelSize: 14
                placeholderText: qsTr("e.g. a name or technical term")
            }
            RetroButton {
                id: saveLiteralWords
                text: qsTr("Save word list")
                Accessible.name: qsTr("Save literal words")
                enabled: preferencesScroll.literalWordsDirty
                onClicked: {
                    preferencesScroll.literalWordsDirty = false
                    App.literalWords = preferencesScroll.literalWordsDraft
                }
                leftPadding: 14
                rightPadding: 14
                topPadding: 9
                bottomPadding: 9
                primary: true
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10
            RetroLabel {
                text: qsTr("Keyboard shortcut")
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
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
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
                onActivated: index => App.appearance = choices[index]
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
