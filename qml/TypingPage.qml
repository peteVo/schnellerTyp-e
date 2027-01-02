// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

RetroScrollView {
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
    property bool supportsEdits: false
    property string editMessage: ""
    readonly property int practiceColumns: practice.columns
    readonly property bool compactPractice: practiceColumns === 1 && height < 450 * Theme.textScale
    FontMetrics { id: practiceMetrics; font: rawInput.font }

    function editorHeight(editor) {
        const minimum = compactPractice ? Math.ceil(2 * practiceMetrics.lineSpacing) + 16
                                        : Math.max(128, 6 * editor.font.pixelSize + 24)
        return Math.max(minimum, editor.implicitHeight)
    }
    signal shortcutsRequested()
    signal diagnosticsRequested()

    function updatePreview() {
        previewOutput = App.replayPractice(effectiveModeId, rawInput.text)
        supportsEdits = App.practiceSupportsEdits()
        editMessage = ""
    }

    function editResult(literal) {
        const result = App.editPractice(literal)
        if (typeof result === "string") {
            previewOutput = result
            editMessage = literal ? qsTr("Kept the last word literal.") : qsTr("Undid the last composition edit.")
        } else {
            editMessage = qsTr("No active edit at the end of the text.")
        }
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


    RetroConfirmDialog {
        id: replaceSample
        objectName: "replacePracticeSample"
        title: qsTr("Replace practice text?")
        message: qsTr("Loading the sample replaces the text you entered.")
        onAccepted: typing.loadSample()
    }

    ColumnLayout {
        width: Math.min(780, typing.availableWidth - 24)
        x: (typing.availableWidth - width) / 2
        spacing: typing.compactPractice ? 6 : 14

        RowLayout {
            Layout.fillWidth: true
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Typing laboratory")
                font.pixelSize: Theme.fontSizeHeading
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            RetroButton {
                id: guide
                objectName: "quickStart"
                checkable: true
                checked: App.firstLaunch
                text: checked ? qsTr("Hide guide") : qsTr("Quick start")
            }
        }

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Try a mode with your own text. Practice stays on this device and is cleared when you quit.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: guide.checked
            spacing: 8
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Choose a preview mode and type in Raw keys. To change the default for other apps, open Languages and select Use for typing.")
                wrapMode: Text.WordWrap
            }
            RetroLabel {
                objectName: "quickStartCapture"
                Layout.fillWidth: true
                text: !App.captureAllowed ? qsTr("Practice only. Capture is disabled for this launch.")
                    : !App.hookRunning ? qsTr("Check Diagnostics for keyboard access and capture options.")
                    : !App.enabled ? qsTr("Select Resume assistance to use the default mode in other apps.")
                    : App.cycleChord === "none" ? qsTr("Open Languages to switch modes.")
                    : qsTr("Press and release %1 to cycle through modes and pause assistance.").arg(App.cycleChordName)
                wrapMode: Text.WordWrap
            }
            RetroLabel {
                visible: Qt.platform.os === "windows" && App.captureAllowed
                Layout.fillWidth: true
                text: qsTr("Pause assistance before typing sensitive text. The Windows hook cannot recognize every password field.")
                color: Theme.warning
                wrapMode: Text.WordWrap
            }
            RowLayout {
                RetroButton {
                    objectName: "guideShortcuts"
                    text: qsTr("Keyboard shortcuts")
                    onClicked: typing.shortcutsRequested()
                }
                RetroButton {
                    objectName: "guideDiagnostics"
                    text: qsTr("Diagnostics")
                    onClicked: typing.diagnosticsRequested()
                }
            }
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
            columns: width >= 660 * Theme.textScale ? 2 : 1
            columnSpacing: 12
            rowSpacing: typing.compactPractice ? 6 : 12

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 1
                spacing: typing.compactPractice ? 4 : 8
                RetroLabel { text: qsTr("Raw keys"); font.weight: Font.DemiBold }
                RetroEditor {
                    id: rawInput
                    objectName: "practiceInput"
                    Layout.fillWidth: true
                    Layout.preferredHeight: typing.editorHeight(rawInput)
                    font.family: Theme.monoFamily
                    font.pixelSize: Theme.textSize(16)
                    text: typing.defaultPracticeExample
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    Accessible.name: qsTr("Raw practice keys")
                    onTextChanged: typing.updatePreview()
                    color: Theme.textPrimary
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.accentText
                    padding: typing.compactPractice ? 8 : 12
                    placeholderText: qsTr("Type raw keys here")
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 1
                spacing: typing.compactPractice ? 4 : 8
                RetroLabel { text: qsTr("Composed result"); font.weight: Font.DemiBold }
                RetroEditor {
                    id: outputArea
                    objectName: "practiceResult"
                    Layout.fillWidth: true
                    Layout.preferredHeight: typing.editorHeight(outputArea)
                    font.family: Theme.monoFamily
                    font.pixelSize: Theme.textSize(16)
                    text: typing.previewOutput
                    readOnly: true
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    Accessible.name: qsTr("Composed practice result")
                    color: Theme.textPrimary
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.accentText
                    padding: typing.compactPractice ? 8 : 12
                    placeholderText: qsTr("Your result appears here")
                }
            }
        }

        Flow {
            Layout.fillWidth: true
            spacing: 8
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
                objectName: "literalPracticeWord"
                text: qsTr("Keep literal")
                visible: typing.supportsEdits
                enabled: rawInput.length > 0 && rawInput.length <= App.previewLimit
                Accessible.description: qsTr("Apply Escape to the last word in the result.")
                onClicked: typing.editResult(true)
            }
            RetroButton {
                objectName: "undoPracticeEdit"
                text: qsTr("Undo edit")
                visible: typing.supportsEdits
                enabled: rawInput.length > 0 && rawInput.length <= App.previewLimit
                Accessible.description: qsTr("Undo a composition edit at the end of the result.")
                onClicked: typing.editResult(false)
            }
            RetroButton {
                objectName: "copyPracticeResult"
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
            text: typing.editMessage.length ? typing.editMessage
                  : typing.supportsEdits
                  ? qsTr("Keep literal (Escape) and Undo edit (Ctrl+Alt+Z) affect the last word in the result. Editing the raw keys starts a fresh replay.")
                  : qsTr("This mode has no literal or undo command. Edit the raw keys to change the result.")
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
