// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls.Basic

ScrollView {
    id: view
    clip: true
    contentWidth: availableWidth

    ScrollBar.vertical: ScrollBar {
        id: bar
        objectName: "workbenchScrollBar"
        parent: view
        x: view.mirrored ? 0 : view.width - width
        y: view.topPadding
        height: view.availableHeight
        policy: ScrollBar.AsNeeded
        visible: size < 1
        minimumSize: Math.min(1, 24 / Math.max(1, height))
        padding: 2
        Accessible.name: qsTr("Page scroll")

        background: Rectangle {
            color: Theme.fieldSurface
            border.color: Theme.border
        }
        contentItem: Rectangle {
            implicitWidth: 8
            color: bar.pressed ? Theme.accentStrong : Theme.border
        }
    }
}
