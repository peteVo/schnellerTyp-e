// SPDX-License-Identifier: MIT

import QtQuick

Rectangle {
    id: frame
    property bool focused: false
    property bool inset: false
    property bool beveled: true

    color: Theme.surfaceRaised
    border.color: focused ? Theme.focus : Theme.border
    border.width: focused ? 2 : 1

    Rectangle {
        anchors { top: parent.top; left: parent.left; right: parent.right; margins: 1 }
        height: 1
        color: frame.inset ? Theme.bevelShadow : Theme.bevelHighlight
        visible: frame.beveled && !frame.focused
    }

    Rectangle {
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom; margins: 1 }
        width: 1
        color: frame.inset ? Theme.bevelShadow : Theme.bevelHighlight
        visible: frame.beveled && !frame.focused
    }

    Rectangle {
        anchors { bottom: parent.bottom; left: parent.left; right: parent.right; margins: 1 }
        height: 1
        color: frame.inset ? Theme.bevelHighlight : Theme.bevelShadow
        visible: frame.beveled && !frame.focused
    }

    Rectangle {
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom; margins: 1 }
        width: 1
        color: frame.inset ? Theme.bevelHighlight : Theme.bevelShadow
        visible: frame.beveled && !frame.focused
    }
}
