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
    padding: 10
    spacing: 8
    topPadding: 7
    bottomPadding: 7
    contentItem: RetroLabel {
        text: control.displayText
        color: control.enabled ? Theme.textPrimary : Theme.textMuted
        font: control.font
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: RetroFrame {
        color: !control.enabled ? Theme.background : control.hovered ? Theme.surfaceRaised : Theme.fieldSurface
        beveled: control.enabled
        focused: control.activeFocus
        inset: true
    }
}
