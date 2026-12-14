// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

ScrollView {
    id: setupScroll


    clip: true
    contentWidth: availableWidth
    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        width: Math.min(640, setupScroll.availableWidth - 24)
        x: (setupScroll.availableWidth - width) / 2
        spacing: 18

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Diagnostics")
            color: Theme.textPrimary
            font.pixelSize: 18
            font.weight: Font.DemiBold
        }
        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Keyboard access and local rule files.")
            color: Theme.textSecondary
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12
            RetroLabel {
                text: qsTr("Keyboard access")
                color: Theme.accent
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Hook"); color: Theme.textSecondary }
                RetroLabel {
                    Layout.fillWidth: true
                    text: App.hookMessage.length > 0 ? App.hookMessage : App.hookState
                    color: Theme.textPrimary
                    wrapMode: Text.WordWrap
                }
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Platform"); color: Theme.textSecondary }
                RetroLabel { Layout.fillWidth: true; text: App.platformName; color: Theme.textPrimary; wrapMode: Text.WordWrap }
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Permission"); color: Theme.textSecondary }
                RetroLabel { Layout.fillWidth: true; text: App.permissionDetail; color: Theme.textPrimary; wrapMode: Text.WordWrap }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: App.permissionState === "denied"
                RetroButton {
                    id: grantAccess
                    text: qsTr("Grant access")
                    leftPadding: 12
                    rightPadding: 12
                    topPadding: 8
                    bottomPadding: 8
                    Accessible.name: qsTr("Grant keyboard access")
                    onClicked: App.requestPermissions()
                    primary: true
                }
                RetroButton {
                    id: openSettings
                    text: qsTr("Open system settings")
                    enabled: App.permissionActionable
                    Accessible.name: qsTr("Open operating system permission settings")
                    onClicked: App.openPermissionSettings()
                }
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10
            RetroLabel {
                text: qsTr("Custom rules")
                color: Theme.accent
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Add JSON rules, keyboard layout overrides, or German exception words in the config folder.")
                color: Theme.textSecondary
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            RetroLabel {
                Layout.fillWidth: true
                text: App.customRulesSummary
                color: Theme.textPrimary
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                RetroButton {
                    id: openConfig
                    text: qsTr("Open config folder")
                    Accessible.name: qsTr("Open configuration folder")
                    onClicked: App.openConfigDirectory()
                }
                RetroButton {
                    id: reloadRules
                    text: qsTr("Reload rules")
                    leftPadding: 12
                    rightPadding: 12
                    topPadding: 8
                    bottomPadding: 8
                    Accessible.name: qsTr("Reload custom rules")
                    onClicked: App.reloadCustomRules()
                    primary: true
                }
            }
        }
    }
}
