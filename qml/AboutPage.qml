// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ScrollView {
    id: about
    objectName: "aboutPage"
    clip: true
    contentWidth: availableWidth
    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        width: Math.min(780, about.availableWidth - 24)
        x: (about.availableWidth - width) / 2
        spacing: 14
        RetroLabel {
            text: qsTr("About schnellerTyp-e")
            font.pixelSize: Theme.fontSizeHeading
            font.weight: Font.DemiBold
        }
        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Version %1 · Source %2").arg(Qt.application.version).arg(App.buildRevision)
            font.family: Theme.monoFamily
            wrapMode: Text.Wrap
        }
        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Typing assistance and practice run offline. Practice has no saved history. Diagnostic export is local and starts only when you choose a file.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }
        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("The Windows desktop edition uses a keyboard hook. Fcitx on Linux and InputMethodKit on macOS are separate native input sources with their own release checks.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }
        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("The application is MIT-licensed. Frequency data derived from wordfreq is licensed under CC BY-SA 4.0. The notices list the source of each bundled dataset.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            RetroButton {
                text: qsTr("Project on GitHub")
                onClicked: Qt.openUrlExternally("https://github.com/peteVo/schnellerTyp-e")
            }
            RetroButton {
                text: qsTr("Release notes online")
                onClicked: Qt.openUrlExternally("https://github.com/peteVo/schnellerTyp-e/releases")
            }
            RetroButton {
                text: qsTr("License notices online")
                onClicked: Qt.openUrlExternally("https://github.com/peteVo/schnellerTyp-e/blob/master/NOTICE.md")
            }
        }
    }
}
