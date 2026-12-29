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
    property bool exitConfirmed: false

    function requestQuit() {
        if (!exitConfirmed && !App.savingSession()
                && (preferencesScroll.unsavedWords || applicationsScroll.unsavedRules || App.unsavedPreferences)) {
            if (!window.visible || window.visibility === Window.Minimized)
                window.reveal()
            if (!discardOnQuit.visible)
                discardOnQuit.open()
            return false
        }
        App.quit()
        return true
    }

    onClosing: close => {
        if (!App.trayAvailable && !exitConfirmed && !App.savingSession())
            close.accepted = requestQuit()
    }

    RetroConfirmDialog {
        id: discardOnQuit
        objectName: "discardOnQuit"
        title: qsTr("Discard unsaved changes?")
        message: qsTr("Quitting will discard your unsaved settings. Cancel to keep editing.")
        acceptText: qsTr("Discard and quit")
        onAccepted: {
            window.exitConfirmed = true
            App.quit()
        }
    }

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

    function showDiagnostics() {
        window.page = "setup"
        setupNav.forceActiveFocus(Qt.TabFocusReason)
        setupScroll.contentItem.contentY = 0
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
        function onQuitRequested() { window.requestQuit() }
        function onSettingsWindowRequested() { window.reveal() }
    }

    ButtonGroup { id: pageButtons }

    component NavigationTab: RetroButton {
        id: tab
        required property string route
        objectName: route + "Navigation"
        checked: window.page === route
        Accessible.role: Accessible.PageTab
        Accessible.selectable: true
        Accessible.selected: checked
        Accessible.checkable: false
        contentItem: Item {
            implicitWidth: caption.implicitWidth + glyph.width + 10
            implicitHeight: Math.max(caption.implicitHeight, glyph.height)
            Row {
                anchors.verticalCenter: parent.verticalCenter
                x: window.wideNavigation ? 2 : Math.round((parent.width - width) / 2)
                spacing: 10
                Image {
                    id: glyph
                    objectName: tab.route + "Glyph"
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.textSize(16)
                    height: width
                    readonly property int pixels: Math.round(width * Screen.devicePixelRatio)
                    sourceSize: Qt.size(pixels, pixels)
                    source: "image://workbench/" + tab.route + "/" + caption.color.toString().substring(1)
                    Accessible.ignored: true
                }
                RetroLabel {
                    id: caption
                    anchors.verticalCenter: parent.verticalCenter
                    text: tab.text
                    font: tab.font
                    color: tab.checked ? Theme.accentText : Theme.textPrimary
                    Accessible.ignored: true
                }
            }
        }
        onClicked: window.page = route
        Keys.onPressed: event => navigation.moveFocus(tab, event)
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
                    objectName: "captureHeader"
                    Layout.fillWidth: true
                    text: qsTr("%1 · Default: %2").arg(App.captureStatus).arg(App.languageName)
                    color: App.enabled && App.hookRunning ? Theme.success
                           : App.hookState === "failed" ? Theme.danger : Theme.textSecondary
                    font.pixelSize: Theme.fontSizeSmall
                    wrapMode: Text.WordWrap
                }
            }
            RetroButton {
                objectName: "toggleAssistance"
                visible: App.hookRunning
                text: App.enabled ? qsTr("Pause assistance") : qsTr("Resume assistance")
                Accessible.description: qsTr("Changes typing assistance for the current capture session.")
                onClicked: App.enabled = !App.enabled
            }
            RetroButton {
                objectName: "reviewCapture"
                visible: App.captureAllowed && !App.hookRunning && App.hookState !== "starting" && window.page !== "setup"
                text: qsTr("Check capture")
                onClicked: window.showDiagnostics()
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle }

        RowLayout {
            objectName: "sessionSaveWarning"
            visible: App.unsavedPreferences
            Layout.fillWidth: true
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Could not save preferences. Changes apply to this session only.")
                color: Theme.danger
                wrapMode: Text.WordWrap
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
            }
            RetroButton {
                objectName: "retrySessionSave"
                text: qsTr("Retry save")
                onClicked: App.saveSessionChanges()
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: window.wideNavigation ? 2 : 1
            columnSpacing: 12
            rowSpacing: 10

            GridLayout {
                id: navigation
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

                function moveFocus(tab, event) {
                    const index = window.pageOrder.indexOf(tab.route)
                    let target = index
                    switch (event.key) {
                    case Qt.Key_Home: target = 0; break
                    case Qt.Key_End: target = window.pageOrder.length - 1; break
                    case Qt.Key_Up: target -= columns; break
                    case Qt.Key_Down: target += columns; break
                    case Qt.Key_Left: if (!window.wideNavigation) target -= 1; break
                    case Qt.Key_Right: if (!window.wideNavigation) target += 1; break
                    default: return
                    }
                    if (target < 0 || target >= window.pageOrder.length || target === index)
                        return
                    const route = window.pageOrder[target]
                    const next = children.find(button => button.route === route)
                    if (next) {
                        window.page = route
                        next.forceActiveFocus(Qt.TabFocusReason)
                        event.accepted = true
                    }
                }

                NavigationTab {
                    id: typingNav
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Typing")
                    route: "typing"
                    checkable: true
                    ButtonGroup.group: pageButtons
                    Accessible.name: qsTr("Typing page")
                }
                NavigationTab {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Languages")
                    route: "languages"
                    checkable: true
                    ButtonGroup.group: pageButtons
                    Accessible.name: qsTr("Languages page")
                }
                NavigationTab {
                    id: preferencesNav
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Preferences")
                    route: "preferences"
                    checkable: true
                    ButtonGroup.group: pageButtons
                    Accessible.name: qsTr("Preferences page")
                }
                NavigationTab {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Applications")
                    route: "applications"
                    checkable: true
                    ButtonGroup.group: pageButtons
                    Accessible.name: qsTr("Applications page")
                }
                NavigationTab {
                    id: setupNav
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Diagnostics")
                    route: "setup"
                    checkable: true
                    ButtonGroup.group: pageButtons
                    Accessible.name: qsTr("Diagnostics page")
                }
                NavigationTab {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("About")
                    route: "about"
                    checkable: true
                    ButtonGroup.group: pageButtons
                    Accessible.name: qsTr("About page")
                }
            }

            StackLayout {
                id: pages
                Layout.row: window.wideNavigation ? 0 : 1
                Layout.column: window.wideNavigation ? 1 : 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: Math.max(0, window.pageOrder.indexOf(window.page))

                TypingPage {
                    id: typingScroll
                    onShortcutsRequested: {
                        preferencesScroll.section = "shortcuts"
                        window.page = "preferences"
                        Qt.callLater(preferencesScroll.focusShortcuts)
                    }
                    onDiagnosticsRequested: window.showDiagnostics()
                }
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
                ApplicationsPage { id: applicationsScroll }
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
                    objectName: "quitButton"
                    text: qsTr("Quit")
                    leftPadding: 10
                    rightPadding: 10
                    topPadding: 6
                    bottomPadding: 6
                    Accessible.name: qsTr("Quit schnellerTyp-e")
                    onClicked: window.requestQuit()
                }
            }
        }
    }

}
