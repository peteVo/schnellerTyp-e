// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ScrollView {
    id: typing
    objectName: "typingPage"

    property string previewModeId: ""
    readonly property string effectiveModeId: App.languages.some(mode => mode.id === previewModeId)
        ? previewModeId : App.languageId
    readonly property var previewModes: [{id: "", name: qsTr("Follow active mode")}].concat(App.languages)
    readonly property string defaultPracticeExample: "hoom nay tooi ddeens New York"
    property string loadedSample: defaultPracticeExample
    property string sample: ""
    property string composePrefix: ""
    property string previewOutput: ""
    readonly property int practiceColumns: practice.columns

    function updatePreview() {
        previewOutput = App.previewTypingFor(effectiveModeId, rawInput.text)
    }

    function focusInput() {
        rawInput.forceActiveFocus(Qt.OtherFocusReason)
    }

    function loadSample() {
        loadedSample = sample
        rawInput.text = sample
    }

    function refreshPractice() {
        if (!rawInput)
            return
        sample = App.practiceSample(effectiveModeId)
        composePrefix = App.accentPrefixFor(effectiveModeId)
        if (sample.length && rawInput.text === loadedSample && sample !== loadedSample)
            loadSample()
        updatePreview()
    }

    onEffectiveModeIdChanged: refreshPractice()
    Component.onCompleted: refreshPractice()

    Connections {
        target: App
        function onVnOptionsChanged() { typing.refreshPractice() }
        function onDeOptionsChanged() { typing.refreshPractice() }
        function onAccentOptionsChanged() { typing.refreshPractice() }
        function onAutoOptionsChanged() { typing.refreshPractice() }
        function onCustomRulesChanged() { typing.refreshPractice() }
    }

    clip: true
    contentWidth: availableWidth
    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    Dialog {
        id: replaceSample
        objectName: "replacePracticeSample"
        anchors.centerIn: Overlay.overlay
        title: qsTr("Replace practice text?")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: typing.loadSample()
        contentItem: RetroLabel {
            text: qsTr("Loading the sample replaces the text you entered.")
            wrapMode: Text.WordWrap
        }
    }

    ColumnLayout {
        width: Math.min(780, typing.availableWidth - 24)
        x: (typing.availableWidth - width) / 2
        spacing: 14

        RetroLabel {
            text: qsTr("Typing laboratory")
            font.pixelSize: 18
            font.weight: Font.DemiBold
        }

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Try a mode with your own text. Practice stays on this device and is cleared when you quit.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            RetroLabel { text: qsTr("Preview mode"); font.weight: Font.DemiBold }
            RetroCombo {
                id: modePicker
                objectName: "typingMode"
                Layout.fillWidth: true
                model: typing.previewModes
                textRole: "name"
                valueRole: "id"
                currentIndex: Math.max(0, indexOfValue(typing.previewModeId))
                displayText: currentIndex === 0 ? qsTr("Follow active mode (%1)").arg(App.languageName) : currentText
                Accessible.name: qsTr("Preview mode")
                Accessible.description: qsTr("Choose a mode for this preview without changing typing assistance in other apps.")
                onActivated: typing.previewModeId = currentValue
            }
        }

        GridLayout {
            id: practice
            Layout.fillWidth: true
            columns: width >= 660 ? 2 : 1
            columnSpacing: 12
            rowSpacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 1
                spacing: 8
                RetroLabel { text: qsTr("Raw keys"); font.weight: Font.DemiBold }
                RetroEditor {
                    id: rawInput
                    objectName: "practiceInput"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 128
                    font.family: Theme.monoFamily
                    font.pixelSize: 16
                    text: typing.defaultPracticeExample
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    Accessible.name: qsTr("Raw practice keys")
                    onTextChanged: typing.updatePreview()
                    color: Theme.textPrimary
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.accentText
                    padding: 12
                    placeholderText: qsTr("Type raw keys here")
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 1
                spacing: 8
                RetroLabel { text: qsTr("Composed result"); font.weight: Font.DemiBold }
                RetroEditor {
                    id: outputArea
                    objectName: "practiceResult"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 128
                    font.family: Theme.monoFamily
                    font.pixelSize: 16
                    text: typing.previewOutput
                    readOnly: true
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    Accessible.name: qsTr("Composed practice result")
                    color: Theme.textPrimary
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.accentText
                    padding: 12
                    placeholderText: qsTr("Your result appears here")
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            RetroButton {
                objectName: "loadPracticeSample"
                text: qsTr("Load sample")
                visible: typing.sample.length > 0
                enabled: rawInput.text !== typing.sample
                onClicked: {
                    if (rawInput.text.length && rawInput.text !== typing.loadedSample)
                        replaceSample.open()
                    else
                        typing.loadSample()
                }
            }
            RetroButton {
                objectName: "clearPractice"
                text: qsTr("Clear")
                enabled: rawInput.length > 0
                onClicked: { rawInput.remove(0, rawInput.length); rawInput.forceActiveFocus() }
            }
            RetroButton {
                text: qsTr("Copy result")
                enabled: outputArea.length > 0
                onClicked: {
                    const start = outputArea.selectionStart
                    const end = outputArea.selectionEnd
                    outputArea.selectAll()
                    outputArea.copy()
                    outputArea.select(start, end)
                }
            }
        }

        RetroLabel {
            Layout.fillWidth: true
            visible: rawInput.length > App.previewLimit
            text: qsTr("Preview is limited to the beginning of this text.")
            color: Theme.warning
            wrapMode: Text.WordWrap
        }

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("In other apps, press Escape to keep the current word literal. Ctrl+Alt+Z undoes its last composition edit.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }

        RetroLabel {
            Layout.fillWidth: true
            visible: typing.effectiveModeId === "fr" || typing.effectiveModeId === "es"
            text: {
                const prefix = typing.composePrefix
                return typing.effectiveModeId === "fr"
                    ? qsTr("Compose %1'e for é, %1gu for ù, or %1&o for œ. Double the prefix to type it literally.").arg(prefix)
                    : qsTr("Compose %1'a for á, %2 for ñ, or %1? for ¿. Double the prefix to type it literally.")
                        .arg(prefix).arg(prefix === "~" ? "~nn" : "`~n")
            }
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }
    }
}
