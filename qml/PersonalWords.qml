// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ColumnLayout {
    id: words
    objectName: "literalWordsEditor"
    property string savedText: ""
    property var draft: []
    property var previous: null
    property string message: ""
    property bool error: false
    readonly property bool pendingWord: entry.length > 0
    readonly property bool dirty: draft.join("\n") !== split(savedText).join("\n")
    readonly property var matching: draft.filter(word => word.toLocaleLowerCase().includes(filter.text.trim().toLocaleLowerCase()))

    function split(value) {
        return value.split(/[, \t\r\n]+/).filter(word => word.length > 0)
    }

    function resetDraft() {
        savedText = App.literalWords
        draft = split(savedText)
        previous = null
        message = ""
        error = false
    }

    function add() {
        const word = entry.text.trim()
        if (draft.some(other => other.toLocaleLowerCase() === word.toLocaleLowerCase())) {
            message = qsTr("That word is already in the list.")
            error = true
            return
        }
        previous = draft
        draft = draft.concat([word])
        entry.clear()
        filter.clear()
        rows.currentIndex = matching.length - 1
        message = ""
    }

    function removeCurrent() {
        const index = draft.indexOf(matching[rows.currentIndex])
        if (index < 0)
            return
        previous = draft
        draft = draft.filter((word, i) => i !== index)
        message = ""
    }

    function save() {
        const failure = App.saveLiteralWordList(draft.join("\n"), savedText)
        if (failure.length) {
            error = true
            message = failure
        } else {
            resetDraft()
            message = qsTr("Saved literal words.")
        }
    }

    Component.onCompleted: resetDraft()
    Connections {
        target: App
        function onAutoOptionsChanged() {
            if (!words.dirty && App.literalWords !== words.savedText)
                words.resetDraft()
        }
    }

    RetroConfirmDialog {
        id: confirmRemoval
        objectName: "confirmWordRemoval"
        title: qsTr("Save word removals?")
        message: qsTr("The removed words will no longer be on your personal list.")
        onAccepted: words.save()
    }

    spacing: 10
    RetroLabel {
        Layout.fillWidth: true
        text: qsTr("Automatic modes leave these words as typed.")
        color: Theme.textSecondary
        wrapMode: Text.WordWrap
    }

    RowLayout {
        Layout.fillWidth: true
        TextField {
            id: entry
            objectName: "literalWordEntry"
            Layout.fillWidth: true
            placeholderText: qsTr("Add a word")
            Accessible.name: placeholderText
            maximumLength: 256
            validator: RegularExpressionValidator { regularExpression: /[^,\s]+/ }
            padding: 8
            onTextChanged: {
                words.error = false
                words.message = ""
            }
            onAccepted: words.add()
            background: RetroFrame { color: Theme.fieldSurface; focused: entry.activeFocus; inset: true }
        }
        RetroButton {
            text: qsTr("Add")
            enabled: entry.acceptableInput && entry.length > 0
            onClicked: words.add()
        }
    }

    TextField {
        id: filter
        objectName: "literalWordFilter"
        Layout.fillWidth: true
        placeholderText: qsTr("Filter literal words")
        Accessible.name: placeholderText
        padding: 8
        background: RetroFrame { color: Theme.fieldSurface; focused: filter.activeFocus; inset: true }
    }

    RetroLabel {
        Layout.fillWidth: true
        visible: words.matching.length === 0
        text: words.draft.length ? qsTr("No words match the filter.") : qsTr("No personal words yet.")
        color: Theme.textSecondary
    }

    ListView {
        id: rows
        objectName: "literalWordList"
        Layout.fillWidth: true
        Layout.preferredHeight: 128
        visible: count > 0
        model: words.matching
        clip: true
        keyNavigationEnabled: true
        activeFocusOnTab: true
        Accessible.name: qsTr("Personal literal words")
        ScrollBar.vertical: ScrollBar {}
        delegate: ItemDelegate {
            id: word
            required property string modelData
            required property int index
            width: ListView.view.width
            highlighted: ListView.isCurrentItem
            text: modelData
            onClicked: rows.currentIndex = index
            background: RetroFrame {
                focused: rows.activeFocus && word.highlighted
                beveled: false
                color: word.highlighted ? Theme.accent : Theme.fieldSurface
            }
            contentItem: RetroLabel {
                text: word.text
                color: word.highlighted ? Theme.accentText : Theme.textPrimary
                elide: Text.ElideRight
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        RetroButton {
            objectName: "removeLiteralWord"
            text: qsTr("Remove")
            enabled: rows.currentIndex >= 0 && rows.currentIndex < rows.count
            onClicked: words.removeCurrent()
        }
        RetroButton {
            objectName: "undoLiteralWord"
            text: qsTr("Undo change")
            enabled: words.previous !== null
            onClicked: { words.draft = words.previous; words.previous = null; words.message = "" }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        RetroButton {
            objectName: "applyLiteralWords"
            text: qsTr("Apply words")
            primary: true
            enabled: words.dirty && !words.pendingWord
            onClicked: {
                if (words.split(words.savedText).some(word => !words.draft.includes(word)))
                    confirmRemoval.open()
                else
                    words.save()
            }
        }
        RetroButton {
            objectName: "discardLiteralWords"
            text: qsTr("Discard changes")
            enabled: words.dirty || words.pendingWord
            onClicked: {
                App.reloadLiteralWords()
                words.resetDraft()
                entry.clear()
                filter.clear()
            }
        }
    }

    RetroLabel {
        Layout.fillWidth: true
        text: words.message.length ? words.message
              : words.pendingWord ? qsTr("Add the word or clear the field before applying.")
              : words.dirty ? qsTr("Unsaved word changes") : ""
        color: words.error ? Theme.danger : Theme.textSecondary
        wrapMode: Text.WordWrap
        visible: text.length > 0
    }
}
