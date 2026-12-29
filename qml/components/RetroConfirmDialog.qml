// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic

Dialog {
    id: confirmation
    property string acceptText: qsTr("OK")
    property alias message: explanation.text
    readonly property real panelWidth: Overlay.overlay ? Math.max(240, Math.min(420, Overlay.overlay.width - 32)) : 420
    anchors.centerIn: Overlay.overlay
    width: panelWidth
    implicitWidth: panelWidth
    modal: true
    focus: true
    background: RetroFrame { color: Theme.surface; beveled: false }
    footer: DialogButtonBox {
        alignment: Qt.AlignRight
        spacing: 8
        padding: 12
        background: Item {}
        RetroButton { text: confirmation.acceptText; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole }
        RetroButton {
            id: cancel
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }
    onOpened: cancel.forceActiveFocus(Qt.TabFocusReason)
    contentItem: Item {
        implicitHeight: explanation.implicitHeight
        RetroLabel {
            id: explanation
            width: confirmation.panelWidth - confirmation.leftPadding - confirmation.rightPadding
            wrapMode: Text.WordWrap
        }
    }
}
