// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ApplicationWindow {
    id: window

    width: 920
    height: 720
    minimumWidth: 640
    minimumHeight: 560
    visible: false
    title: qsTr("schnellerTyp-e — Workstation")
    color: Theme.background
    onClosing: { if (!App.trayAvailable) App.quit() }

    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeControl

    property string page: "typing"
    readonly property var pageOrder: ["typing", "languages", "preferences", "applications", "setup", "about"]
    readonly property int navigationWidth: 12 * Theme.fontSizeControl
    readonly property bool wideNavigation: width >= 664 + navigationWidth
    readonly property string previewOutput: typingScroll.previewOutput
    readonly property string defaultPracticeExample: typingScroll.defaultPracticeExample

    palette.window: Theme.background
    palette.windowText: Theme.textPrimary
    palette.base: Theme.fieldSurface
    palette.alternateBase: Theme.surfaceRaised
    palette.text: Theme.textPrimary
    palette.button: Theme.surfaceRaised
    palette.buttonText: Theme.textPrimary
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentText
    palette.placeholderText: Theme.textMuted

    function reveal() {
        window.show()
        window.raise()
        window.requestActivate()
    }

    function revealFocusedControl() {
        const item = window.activeFocusItem
        const view = pages.children[pages.currentIndex]
        if (!view)
            return
        const flick = view.contentItem
        if (!item || !flick || flick.contentY === undefined)
            return
        let parentItem = item
        while (parentItem && parentItem !== flick.contentItem)
            parentItem = parentItem.parent
        if (!parentItem)
            return
        const top = item.mapToItem(flick.contentItem, 0, 0).y
        const bottom = top + item.height
        const target = top < flick.contentY ? top
                     : bottom > flick.contentY + flick.height ? bottom - flick.height : flick.contentY
        flick.contentY = Math.max(0, Math.min(target, Math.max(0, flick.contentHeight - flick.height)))
    }

    onActiveFocusItemChanged: Qt.callLater(window.revealFocusedControl)

    Component.onCompleted: {
        const layout = App.windowLayout()
        if (pageOrder.includes(layout.page))
            page = layout.page
        if (layout.width !== undefined) {
            width = layout.width
            height = layout.height
            x = layout.x
            y = layout.y
        }
    }

    Connections {
        target: App
        function onSettingsWindowRequested() { window.reveal() }
    }

    ButtonGroup { id: pageButtons }

    component NavigationTab: RetroButton {
        Accessible.role: Accessible.PageTab
        Accessible.selectable: true
        Accessible.selected: checked
        Accessible.checkable: false
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        RowLayout {
            id: header
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(58, header.implicitHeight)
            spacing: 16

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 5
                RetroLabel {
                    Layout.fillWidth: true
                    text: qsTr("schnellerTyp-e")
                    font.pixelSize: Theme.fontSizeTitle
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                RetroLabel {
                    Layout.fillWidth: true
                    text: qsTr("%1 · Default: %2").arg(App.captureStatus).arg(App.languageName)
                    color: App.enabled && App.hookRunning ? Theme.success
                           : App.enabled && App.hookState === "failed" ? Theme.danger : Theme.textSecondary
                    font.pixelSize: Theme.fontSizeSmall
                    wrapMode: Text.WordWrap
                }
            }
            RetroButton {
                text: App.enabled ? qsTr("Pause assistance") : qsTr("Resume assistance")
                Accessible.description: qsTr("Changes typing assistance for the current capture session.")
                onClicked: App.enabled = !App.enabled
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: window.wideNavigation ? 2 : 1
            columnSpacing: 12
            rowSpacing: 10

            GridLayout {
                Accessible.role: Accessible.PageTabList
                Accessible.name: qsTr("Workbench pages")
                Layout.row: 0
                Layout.column: 0
                Layout.alignment: Qt.AlignTop
                Layout.fillWidth: !window.wideNavigation
                Layout.preferredWidth: window.wideNavigation ? window.navigationWidth : -1
                columns: window.wideNavigation ? 1 : width >= 3 * window.navigationWidth + 12 ? 3 : 2
                columnSpacing: 6
                rowSpacing: 6
                NavigationTab {
                    id: typingNav
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Typing")
                    checkable: true
                    ButtonGroup.group: pageButtons
                    checked: window.page === "typing"
                    Accessible.name: qsTr("Typing page")
                    onClicked: window.page = "typing"
                }
                NavigationTab {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Languages")
                    checkable: true
                    ButtonGroup.group: pageButtons
                    checked: window.page === "languages"
                    Accessible.name: qsTr("Languages page")
                    onClicked: window.page = "languages"
                }
                NavigationTab {
                    id: preferencesNav
                    objectName: "preferencesNavigation"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Preferences")
                    checkable: true
                    ButtonGroup.group: pageButtons
                    checked: window.page === "preferences"
                    Accessible.name: qsTr("Preferences page")
                    onClicked: window.page = "preferences"
                }
                NavigationTab {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Applications")
                    checkable: true
                    ButtonGroup.group: pageButtons
                    checked: window.page === "applications"
                    Accessible.name: qsTr("Applications page")
                    onClicked: window.page = "applications"
                }
                NavigationTab {
                    id: setupNav
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Diagnostics")
                    checkable: true
                    ButtonGroup.group: pageButtons
                    checked: window.page === "setup"
                    Accessible.name: qsTr("Diagnostics page")
                    onClicked: window.page = "setup"
                }
                NavigationTab {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("About")
                    checkable: true
                    ButtonGroup.group: pageButtons
                    checked: window.page === "about"
                    Accessible.name: qsTr("About page")
                    onClicked: window.page = "about"
                }
            }

            StackLayout {
                id: pages
                Layout.row: window.wideNavigation ? 0 : 1
                Layout.column: window.wideNavigation ? 1 : 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: Math.max(0, window.pageOrder.indexOf(window.page))

                TypingPage { id: typingScroll }
                LanguagesPage {
                    onPreviewRequested: id => {
                        typingScroll.previewModeId = id
                        window.page = "typing"
                        Qt.callLater(typingScroll.focusInput)
                    }
                    onPreferencesRequested: id => {
                        preferencesScroll.openLanguage(id)
                        window.page = "preferences"
                    }
                }
                PreferencesPage { id: preferencesScroll }
                ApplicationsPage {}
                DiagnosticsPage { id: setupScroll }
                AboutPage {}
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(40, footer.implicitHeight + 4)
            color: Theme.background

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: 1
                color: Theme.borderSubtle
            }

            RowLayout {
                id: footer
                anchors.fill: parent
                anchors.leftMargin: 0
                anchors.rightMargin: 0
                spacing: 14

                RetroLabel {
                    objectName: "statusFooter"
                    Layout.fillWidth: true
                    text: (App.trayAvailable
                        ? qsTr("Close hides this window · %1 · %2 · Offline · %3")
                        : qsTr("Close quits · %1 · %2 · Offline · %3"))
                        .arg(App.captureStatus).arg(App.platformName).arg(Qt.application.version)
                    color: Theme.textMuted
                    font.pixelSize: Theme.textSize(11)
                    wrapMode: Text.WordWrap
                }
                RetroButton {
                    id: quitButton
                    text: qsTr("Quit")
                    leftPadding: 10
                    rightPadding: 10
                    topPadding: 6
                    bottomPadding: 6
                    Accessible.name: qsTr("Quit schnellerTyp-e")
                    onClicked: App.quit()
                }
            }
        }
    }

}
