// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ScrollView {
    id: typingScroll

    property string previewOutput: ""
    readonly property bool germanEnglishPractice: App.languageId === "auto-de-en"
    readonly property bool frenchEnglishPractice: App.languageId === "auto-fr-en"
    readonly property bool spanishEnglishPractice: App.languageId === "auto-es-en"
    readonly property bool europeanPractice: App.languageId === "auto-european"
    readonly property bool multilingualPractice: App.languageId === "auto-multilingual"
    readonly property string defaultPracticeExample: "hoom nay tooi ddeens New York"
    readonly property string practiceExample: App.languageId === "fr"
        ? qsTr("Bonjour, comment ca va? Je suis etudiant. O%1gu?").arg(App.accentComposePrefix)
        : App.languageId === "es"
        ? qsTr("%1?Manana? Buenos dias. Hablo espanol.").arg(App.accentComposePrefix)
        : germanEnglishPractice
        ? qsTr("Ich moechte coffee. Die Strasse ist offen.")
        : frenchEnglishPractice
        ? qsTr("Bonjour, comment ca va? I met l'etudiant yesterday.")
        : spanishEnglishPractice
        ? qsTr("Buenos dias! I will send the report manana. ¿Todo bien?")
        : europeanPractice
        ? qsTr("Ich moechte coffee. Bonjour, comment ca va? Hasta manana.")
        : multilingualPractice
        ? qsTr("heens coffee. Ich moechte Strasse. Bonjour, l'etudiant arrive. Hasta manana.")
        : defaultPracticeExample
    readonly property bool hasModeExample: practiceExample !== defaultPracticeExample
    property string loadedPracticeExample: defaultPracticeExample

    function updatePreview() {
        previewOutput = App.previewTyping(rawInput.text)
    }

    function loadPracticeExample() {
        loadedPracticeExample = practiceExample
        rawInput.text = loadedPracticeExample
    }

    onPracticeExampleChanged: {
        if (rawInput && rawInput.text === loadedPracticeExample)
            loadPracticeExample()
    }

    Connections {
        target: App
        function onLanguageChanged() { typingScroll.updatePreview() }
        function onVnOptionsChanged() { typingScroll.updatePreview() }
        function onDeOptionsChanged() { typingScroll.updatePreview() }
        function onAccentOptionsChanged() { typingScroll.updatePreview() }
        function onAutoOptionsChanged() { typingScroll.updatePreview() }
    }

    Component.onCompleted: updatePreview()

    clip: true
    contentWidth: availableWidth
    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        width: Math.min(640, typingScroll.availableWidth - 24)
        x: (typingScroll.availableWidth - width) / 2
        spacing: 16

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Typing preview")
            color: Theme.textPrimary
            font.pixelSize: 18
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
        RetroLabel {
            Layout.fillWidth: true
            text: App.languageId === "fr" ? qsTr("Français")
                : App.languageId === "es" ? qsTr("Español")
                : typingScroll.germanEnglishPractice ? qsTr("English / Deutsch")
                : typingScroll.frenchEnglishPractice ? qsTr("English / Français")
                : typingScroll.spanishEnglishPractice ? qsTr("English / Español")
                : typingScroll.europeanPractice ? qsTr("English / Deutsch / Français / Español")
                : typingScroll.multilingualPractice ? qsTr("Tiếng Việt / English / Deutsch / Français / Español")
                : qsTr("English / Tiếng Việt / Deutsch")
            color: Theme.textSecondary
            font.pixelSize: 15
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 8
            spacing: 12

            RetroLabel {
                text: qsTr("Mode")
                color: Theme.textPrimary
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroCombo {
                id: modePicker
                objectName: "typingMode"
                Layout.preferredWidth: Math.min(currentIndex < 0 ? 360 : 260, typingScroll.availableWidth - 80)
                model: App.languages
                textRole: "name"
                currentIndex: {
                    for (let i = 0; i < App.languages.length; ++i)
                        if (App.languages[i].id === App.languageId) return i
                    return -1
                }
                displayText: currentIndex < 0 ? App.languageName : currentText
                Accessible.name: qsTr("Typing mode")
                Accessible.description: qsTr("Choose automatic or a specific language engine.")
                onActivated: (index) => {
                    if (index >= 0)
                        App.languageId = App.languages[index].id
                }
            }
            Item { Layout.fillWidth: true }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                RetroLabel {
                    text: qsTr("Try your typing")
                    color: Theme.textPrimary
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
                Item { Layout.fillWidth: true }
                RetroLabel {
                    visible: !typingScroll.hasModeExample
                    text: qsTr("INPUT")
                    color: Theme.textMuted
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1
                }
                RetroButton {
                    visible: typingScroll.hasModeExample
                    text: qsTr("Load example")
                    enabled: rawInput.text !== typingScroll.practiceExample
                    onClicked: typingScroll.loadPracticeExample()
                }
            }

            RetroEditor {
                id: rawInput
                objectName: "practiceInput"
                font.family: Theme.monoFamily
                Layout.fillWidth: true
                Layout.preferredHeight: 104
                text: typingScroll.defaultPracticeExample
                wrapMode: TextEdit.Wrap
                selectByMouse: true
                Accessible.name: qsTr("Practice input")
                Accessible.description: qsTr("Type raw keystrokes to see how the selected mode transforms them.")
                onTextChanged: typingScroll.updatePreview()
                color: Theme.textPrimary
                selectionColor: Theme.accent
                selectedTextColor: Theme.accentText
                leftPadding: 14
                rightPadding: 14
                topPadding: 13
                bottomPadding: 13
                font.pixelSize: 16
                placeholderText: qsTr("Type here…")
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                RetroLabel {
                    text: qsTr("Result")
                    color: Theme.textPrimary
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
                Item { Layout.fillWidth: true }
                RetroLabel {
                    text: qsTr("LIVE PREVIEW")
                    color: Theme.accent
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1
                }
            }

            RetroEditor {
                id: outputArea
                objectName: "practiceResult"
                font.family: Theme.monoFamily
                Layout.fillWidth: true
                Layout.preferredHeight: 128
                text: typingScroll.previewOutput
                readOnly: true
                wrapMode: TextEdit.Wrap
                selectByMouse: true
                Accessible.name: qsTr("Practice result")
                Accessible.description: qsTr("Read-only preview of the transformed text.")
                color: Theme.textPrimary
                selectionColor: Theme.accent
                selectedTextColor: Theme.accentText
                leftPadding: 14
                rightPadding: 14
                topPadding: 13
                bottomPadding: 13
                font.pixelSize: 18
                font.weight: Font.Medium
                placeholderText: qsTr("Your result appears here")
            }
        }

        RetroLabel {
            Layout.fillWidth: true
            visible: App.automaticMode
            text: App.usesVietnamese
                ? qsTr("The current word can change as you type. Space settles it. Esc restores its original keys.")
                : qsTr("Space settles the current word. Esc keeps its original keys. Ctrl+Alt+Z undoes the last composition edit.")
            color: Theme.textSecondary
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        RetroLabel {
            Layout.fillWidth: true
            visible: App.accentMode
            text: App.languageId === "fr"
                ? qsTr("Type %1'e for é, %1gu for ù, or %1&o for œ. Press %1 twice for a literal prefix.").arg(App.accentComposePrefix)
                : qsTr("Type %1'a for á, %2 for ñ, or %1? for ¿. Press %1 twice for a literal prefix.")
                    .arg(App.accentComposePrefix).arg(App.accentComposePrefix === "~" ? "~nn" : "`~n")
            color: Theme.textSecondary
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        Item { Layout.preferredHeight: 12 }
    }
}
