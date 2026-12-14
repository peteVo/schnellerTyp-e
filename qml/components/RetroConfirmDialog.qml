// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic

Dialog {
    id: confirmation
    property alias message: explanation.text
    readonly property real panelWidth: Overlay.overlay ? Math.max(240, Math.min(420, Overlay.overlay.width - 32)) : 420
    anchors.centerIn: Overlay.overlay
    width: panelWidth
    implicitWidth: panelWidth
    modal: true
    standardButtons: Dialog.Ok | Dialog.Cancel
    contentItem: Item {
        implicitHeight: explanation.implicitHeight
        RetroLabel {
            id: explanation
            width: confirmation.panelWidth - confirmation.leftPadding - confirmation.rightPadding
            wrapMode: Text.WordWrap
        }
    }
}
