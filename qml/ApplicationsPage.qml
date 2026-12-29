// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

RetroScrollView {
    id: apps
    objectName: "applicationsPage"
    property var saved: App.applicationRules()
    property var draft: saved
    property string editing: ""
    property string originalModeId: "literal"
    property string selectedModeId: "literal"
    readonly property bool validMode: modePicker.currentValue === selectedModeId
    property string message: ""
    property bool error: false
    readonly property bool unsavedRules: dirty || editorChanged
    readonly property bool editorChanged: editing.length
        ? image.text !== editing || selectedModeId !== originalModeId
        : image.length > 0
    readonly property bool pendingRule: image.length > 0 || editing.length > 0
    readonly property bool dirty: JSON.stringify(draft) !== JSON.stringify(saved)
    readonly property var matches: draft.filter(rule => rule.image.toLocaleLowerCase().includes(search.text.trim().toLocaleLowerCase()))
    readonly property var modes: [{id: "literal", name: qsTr("Pass through")}].concat(App.languages)

    Connections {
        target: App
        function onCustomRulesChanged() {
            if (!App.applicationRulesSupported || apps.dirty || apps.pendingRule)
                return
            const latest = App.applicationRules()
            if (JSON.stringify(latest) !== JSON.stringify(apps.saved)) {
                apps.saved = latest
                apps.draft = latest
                apps.message = ""
                apps.error = false
            }
        }
    }

    function modeName(id) {
        const mode = modes.find(item => item.id === id)
        return mode ? mode.name : qsTr("Pass through · mode missing")
    }

    function edit(rule) {
        if (editorChanged) {
            message = qsTr("Finish or cancel this edit before opening another rule.")
            error = true
            image.forceActiveFocus(Qt.TabFocusReason)
            return
        }
        editing = rule.image
        image.text = rule.image
        originalModeId = rule.mode
        selectedModeId = rule.mode
    }

    function clearEditor() {
        editing = ""
        image.clear()
        selectedModeId = "literal"
        error = false
        message = ""
    }

    function stage() {
        if (!validMode)
            return
        const row = {image: image.text.trim(), mode: selectedModeId}
        const next = draft.filter(rule => rule.image !== editing)
        if (next.some(rule => rule.image.toLocaleLowerCase() === row.image.toLocaleLowerCase())) {
            error = true
            message = qsTr("That executable already has a rule.")
            return
        }
        draft = next.concat([row])
        clearEditor()
        message = ""
    }

    function save() {
        const failure = App.saveApplicationRules(draft, saved)
        error = failure.length > 0
        if (error) {
            message = failure
        } else {
            saved = App.applicationRules()
            draft = saved
            clearEditor()
            message = qsTr("Saved application rules.")
        }
    }

    RetroConfirmDialog {
        id: confirmRemoval
        objectName: "confirmRuleRemoval"
        title: qsTr("Remove saved application rules?")
        message: qsTr("Applications with removed rules return to the default typing mode.")
        onAccepted: apps.save()
    }

    ColumnLayout {
        width: Math.min(780, apps.availableWidth - 24)
        x: (apps.availableWidth - width) / 2
        spacing: 12

        RetroLabel {
            text: qsTr("Applications")
            font.pixelSize: Theme.fontSizeHeading
            font.weight: Font.DemiBold
        }
        RetroLabel {
            Layout.fillWidth: true
            text: App.applicationRulesSupported
                ? qsTr("Choose an override for an exact executable name, such as editor.exe. Other apps use the default mode. If the hook cannot identify the focused application, it leaves input unchanged.")
                : qsTr("Application overrides are unavailable in this desktop adapter. Configure native Fcitx application rules in its settings window.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: App.applicationRulesSupported
            spacing: 10

            TextField {
                id: search
                objectName: "applicationFilter"
                Layout.fillWidth: true
                placeholderText: qsTr("Filter executable names")
                Accessible.name: placeholderText
                padding: 8
                background: RetroFrame { color: Theme.fieldSurface; focused: search.activeFocus; inset: true }
            }
            RetroLabel {
                Layout.fillWidth: true
                visible: apps.matches.length === 0
                text: apps.draft.length ? qsTr("No rules match the filter.") : qsTr("No application overrides yet.")
                color: Theme.textSecondary
            }
            ListView {
                id: rows
                objectName: "applicationList"
                readonly property int rowHeight: Math.max(44, Math.ceil(1.35 * Theme.fontSizeControl) + 22)
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(3, count) * rowHeight
                visible: count > 0
                model: apps.matches
                clip: true
                activeFocusOnTab: true
                keyNavigationEnabled: true
                Keys.onReturnPressed: {
                    if (currentIndex >= 0 && currentIndex < count)
                        apps.edit(apps.matches[currentIndex])
                }
                Accessible.name: qsTr("Application overrides")
                ScrollBar.vertical: ScrollBar {}
                delegate: ItemDelegate {
                    id: row
                    required property var modelData
                    width: ListView.view.width
                    height: rows.rowHeight
                    highlighted: apps.editing === modelData.image
                    text: qsTr("%1 · %2").arg(modelData.image).arg(apps.modeName(modelData.mode))
                    onClicked: apps.edit(modelData)
                    background: RetroFrame {
                        focused: row.visualFocus || (rows.activeFocus && row.ListView.isCurrentItem)
                        color: row.highlighted ? Theme.accent : Theme.fieldSurface
                        beveled: false
                    }
                    contentItem: RetroLabel {
                        text: row.text
                        color: row.highlighted ? Theme.accentText : Theme.textPrimary
                        elide: Text.ElideRight
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12
                RetroLabel { text: qsTr("Executable") }
                TextField {
                    id: image
                    objectName: "applicationImage"
                    Layout.fillWidth: true
                    placeholderText: qsTr("editor.exe")
                    Accessible.name: qsTr("Executable name")
                    maximumLength: 256
                    onTextChanged: {
                        apps.error = false
                        apps.message = ""
                    }
                    padding: 8
                    background: RetroFrame { color: Theme.fieldSurface; focused: image.activeFocus; inset: true }
                }
                RetroLabel { text: qsTr("Override") }
                RetroCombo {
                    id: modePicker
                    objectName: "applicationMode"
                    Layout.fillWidth: true
                    model: apps.modes
                    textRole: "name"
                    valueRole: "id"
                    currentIndex: model.findIndex(mode => mode.id === apps.selectedModeId)
                    onActivated: index => apps.selectedModeId = model[index].id
                    displayText: apps.validMode ? currentText : qsTr("Mode missing · choose a replacement")
                    Accessible.name: qsTr("Application typing mode")
                }
            }

            RowLayout {
                RetroButton {
                    objectName: "stageApplicationRule"
                    text: apps.editing.length ? qsTr("Update rule") : qsTr("Add rule")
                    enabled: image.text.trim().length > 0 && apps.validMode
                    onClicked: apps.stage()
                }
                RetroButton {
                    objectName: "removeApplicationRule"
                    text: qsTr("Remove rule")
                    enabled: apps.editing.length > 0
                    onClicked: {
                        apps.draft = apps.draft.filter(rule => rule.image !== apps.editing)
                        apps.clearEditor()
                        apps.message = ""
                    }
                }
                RetroButton {
                    text: qsTr("Cancel edit")
                    enabled: apps.pendingRule
                    onClicked: apps.clearEditor()
                }
            }

            RowLayout {
                RetroButton {
                    objectName: "saveApplicationRules"
                    text: qsTr("Apply rules")
                    enabled: apps.dirty && !apps.pendingRule
                    primary: true
                    onClicked: {
                        if (apps.saved.some(rule => !apps.draft.some(next => next.image === rule.image)))
                            confirmRemoval.open()
                        else
                            apps.save()
                    }
                }
                RetroButton {
                    objectName: "discardApplicationRules"
                    text: qsTr("Discard changes")
                    enabled: apps.dirty || apps.pendingRule
                    onClicked: {
                        apps.saved = App.applicationRules()
                        apps.draft = apps.saved
                        apps.clearEditor()
                        search.clear()
                        apps.error = false
                        apps.message = ""
                    }
                }
            }

            RetroLabel {
                Layout.fillWidth: true
                visible: text.length > 0
                text: apps.message.length ? apps.message
                      : apps.editing.length ? qsTr("Update the rule or cancel the edit before applying.")
                      : apps.pendingRule ? qsTr("Add the rule or clear the field before applying.")
                      : apps.dirty ? qsTr("Unsaved rule changes") : ""
                color: apps.error ? Theme.danger : Theme.textSecondary
                wrapMode: Text.WordWrap
            }
        }
    }
}
