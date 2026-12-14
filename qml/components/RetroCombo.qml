// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic

ComboBox {
    id: control
    implicitHeight: Math.max(34, contentItem.implicitHeight + topPadding + bottomPadding)
    palette.light: Theme.textPrimary
    palette.midlight: Theme.accentStrong
    palette.mid: Theme.border
    palette.dark: Theme.textPrimary
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeControl
    leftPadding: 10
    rightPadding: 28
    topPadding: 7
    bottomPadding: 7
    opacity: enabled ? 1 : 0.45
    contentItem: RetroLabel {
        text: control.displayText
        font: control.font
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: RetroFrame {
        color: control.hovered ? Theme.surfaceRaised : Theme.fieldSurface
        focused: control.activeFocus
        inset: true
    }
}
