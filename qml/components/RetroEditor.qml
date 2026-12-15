// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic

TextArea {
    id: control
    Accessible.readOnly: control.readOnly
    Accessible.editable: !control.readOnly
    background: RetroFrame {
        color: control.readOnly ? Theme.outputSurface : Theme.fieldSurface
        focused: control.activeFocus
        inset: true
    }
    activeFocusOnTab: true
    Keys.priority: Keys.BeforeItem
    Keys.onPressed: event => {
        if ((event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab)
            && !(event.modifiers & Qt.ControlModifier)) {
            const forward = event.key !== Qt.Key_Backtab && !(event.modifiers & Qt.ShiftModifier)
            const next = nextItemInFocusChain(forward)
            if (next)
                next.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
            event.accepted = true
        }
    }
}
