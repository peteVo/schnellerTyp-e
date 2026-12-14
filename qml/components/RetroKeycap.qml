// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic

Label {
    font.family: Theme.monoFamily
    font.pixelSize: Theme.fontSizeSmall
    color: Theme.textPrimary
    horizontalAlignment: Text.AlignHCenter
    verticalAlignment: Text.AlignVCenter
    padding: 5
    background: RetroFrame {}
}
