// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ScrollView {
    id: languages
    objectName: "languagesPage"
    property string selectedId: App.languageId
    readonly property var selected: App.languages.find(mode => mode.id === selectedId)
    readonly property var matching: App.languages.filter(mode => {
        const query = filter.text.trim().toLocaleLowerCase()
        return [mode.name, mode.id, mode.badge].some(value => value.toLocaleLowerCase().includes(query))
    })
    readonly property int matchCount: matching.length
    signal previewRequested(string id)
    signal preferencesRequested(string id)

    clip: true
    contentWidth: availableWidth
    ScrollBar.vertical.policy: ScrollBar.AsNeeded
    ButtonGroup { id: modeChoices }

    ColumnLayout {
        width: Math.min(780, languages.availableWidth - 24)
        x: (languages.availableWidth - width) / 2
        spacing: 12

        RetroLabel {
            text: qsTr("Languages")
            font.pixelSize: Theme.fontSizeHeading
            font.weight: Font.DemiBold
        }

        TextField {
            id: filter
            objectName: "languageFilter"
            Layout.fillWidth: true
            placeholderText: qsTr("Search by language or code")
            Accessible.name: placeholderText
            padding: 9
            background: RetroFrame {
                color: Theme.fieldSurface
                focused: filter.activeFocus
                inset: true
            }
        }

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("No modes match your search.")
            visible: languages.matchCount === 0
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: !!languages.selected && languages.matching.some(mode => mode.id === languages.selectedId)
            spacing: 6
            RetroLabel {
                Layout.fillWidth: true
                text: languages.selected ? languages.selected.description : ""
                wrapMode: Text.WordWrap
            }
            RowLayout {
                RetroButton {
                    objectName: "tryLanguageMode"
                    text: qsTr("Try in Typing")
                    onClicked: languages.previewRequested(languages.selectedId)
                }
                RetroButton {
                    objectName: "useLanguageMode"
                    text: languages.selectedId === App.languageId ? qsTr("In use") : qsTr("Use for typing")
                    enabled: languages.selectedId !== App.languageId
                    primary: true
                    onClicked: App.languageId = languages.selectedId
                }
                RetroButton {
                    text: qsTr("Preferences")
                    visible: !!languages.selected && !languages.selectedId.startsWith("custom:")
                    onClicked: languages.preferencesRequested(languages.selectedId)
                }
            }
        }

        Repeater {
            model: [false, true]
            delegate: ColumnLayout {
                id: group
                required property bool modelData
                readonly property var modes: languages.matching.filter(mode => mode.automatic === modelData)
                Layout.fillWidth: true
                visible: modes.length > 0
                spacing: 4
                RetroLabel {
                    text: group.modelData ? qsTr("Automatic") : qsTr("Individual and custom")
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                    Layout.topMargin: 8
                }
                Repeater {
                    model: group.modes
                    delegate: ItemDelegate {
                        id: choice
                        required property var modelData
                        objectName: "languageChoice-" + modelData.id
                        Layout.fillWidth: true
                        padding: 8
                        checkable: true
                        checked: languages.selectedId === modelData.id
                        ButtonGroup.group: modeChoices
                        text: modelData.id === App.languageId
                            ? qsTr("%1 (in use)").arg(modelData.name) : modelData.name
                        onClicked: languages.selectedId = modelData.id
                        background: RetroFrame {
                            focused: choice.visualFocus
                            beveled: false
                            color: choice.checked ? Theme.accent
                                : choice.hovered ? Theme.surfaceRaised : Theme.surface
                        }
                        contentItem: RowLayout {
                            spacing: 10
                            RetroLabel {
                                text: choice.modelData.badge
                                font.family: Theme.monoFamily
                                Layout.preferredWidth: 48
                                elide: Text.ElideRight
                                color: choice.checked ? Theme.accentText : Theme.textSecondary
                            }
                            RetroLabel {
                                text: choice.text
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                color: choice.checked ? Theme.accentText : Theme.textPrimary
                            }
                        }
                    }
                }
            }
        }
    }

}
