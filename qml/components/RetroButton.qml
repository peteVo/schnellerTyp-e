// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control
    property bool primary: false
    readonly property bool emphasized: primary || checked
    Accessible.name: control.text
    implicitHeight: Math.max(34, contentItem.implicitHeight + topPadding + bottomPadding)
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeControl
    leftPadding: 12
    rightPadding: 12
    topPadding: 8
    bottomPadding: 8
    opacity: enabled ? 1 : 0.45
    background: RetroFrame {
        color: control.emphasized ? Theme.accent
               : control.down || control.hovered ? Theme.surface : Theme.surfaceRaised
        focused: control.visualFocus
        inset: control.down
        beveled: !control.checked
    }
    contentItem: RetroLabel {
        text: control.text
        font: control.font
        color: control.emphasized ? Theme.accentText : Theme.textPrimary
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
