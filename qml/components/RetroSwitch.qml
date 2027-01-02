// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic

Switch {
    id: control
    implicitHeight: Math.max(34, contentItem.implicitHeight + topPadding + bottomPadding)
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeControl
    leftPadding: 0
    rightPadding: 4
    topPadding: 6
    bottomPadding: 6
    indicator: Rectangle {
        x: control.leftPadding
        y: Math.round((control.height - height) / 2)
        width: 18
        height: 18
        color: !control.enabled || control.hovered ? Theme.surfaceRaised : Theme.background
        border.color: control.activeFocus ? Theme.textPrimary : Theme.border
        border.width: control.activeFocus ? 2 : 1
        Rectangle {
            anchors.centerIn: parent
            width: 8
            height: 8
            color: control.enabled ? Theme.textPrimary : Theme.textMuted
            visible: control.checked
        }
    }
    contentItem: RetroLabel {
        text: control.text
        color: control.enabled ? Theme.textPrimary : Theme.textMuted
        font: control.font
        leftPadding: control.indicator.width + 10
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }
}
