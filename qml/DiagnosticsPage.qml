// SPDX-License-Identifier: MIT

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import SchnellerTypE.Backend
import SchnellerTypE.Components

RetroScrollView {
    id: setupScroll
    property string exportMessage: ""
    property bool exportFailed: false

    FileDialog {
        id: exportFile
        title: qsTr("Save diagnostic report")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: [qsTr("JSON reports (*.json)")]
        onAccepted: {
            setupScroll.exportFailed = !App.exportDiagnostics(selectedFile)
            setupScroll.exportMessage = setupScroll.exportFailed
                ? qsTr("Could not save the diagnostic report.") : qsTr("Diagnostic report saved.")
        }
    }

    ColumnLayout {
        width: Math.min(640, setupScroll.availableWidth - 24)
        x: (setupScroll.availableWidth - width) / 2
        spacing: 18

        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Diagnostics")
            color: Theme.textPrimary
            font.pixelSize: Theme.fontSizeHeading
            font.weight: Font.DemiBold
        }
        RetroLabel {
            Layout.fillWidth: true
            objectName: "diagnosticBuild"
            text: qsTr("Version %1 · Source %2").arg(Qt.application.version).arg(App.buildRevision)
            color: Theme.textSecondary
            font.family: Theme.monoFamily
            wrapMode: Text.Wrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12
            RetroLabel {
                text: qsTr("Keyboard access")
                color: Theme.accent
                font.pixelSize: Theme.fontSizeBody
                font.weight: Font.DemiBold
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Default mode"); color: Theme.textSecondary }
                RetroLabel {
                    objectName: "diagnosticMode"
                    Layout.fillWidth: true
                    text: App.languageName
                    wrapMode: Text.Wrap
                }
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Hook"); color: Theme.textSecondary }
                RetroLabel {
                    objectName: "hookDetail"
                    Layout.fillWidth: true
                    text: App.hookMessage.length > 0 ? App.hookMessage : App.captureStatus
                    color: Theme.textPrimary
                    wrapMode: Text.WordWrap
                }
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Adapter"); color: Theme.textSecondary }
                RetroLabel { Layout.fillWidth: true; text: App.injectorBackend; wrapMode: Text.WordWrap }
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Platform"); color: Theme.textSecondary }
                RetroLabel { Layout.fillWidth: true; text: App.platformName; color: Theme.textPrimary; wrapMode: Text.WordWrap }
            }
            RowLayout {
                Layout.fillWidth: true
                RetroLabel { Layout.preferredWidth: 132; text: qsTr("Permission"); color: Theme.textSecondary }
                RetroLabel {
                    objectName: "permissionDetail"
                    Layout.fillWidth: true
                    text: App.permissionDetail
                    color: Theme.textPrimary
                    wrapMode: Text.WordWrap
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: App.captureAllowed && (App.hookState === "stopped" || App.hookState === "failed")
                RetroButton {
                    objectName: "startCapture"
                    text: App.permissionState === "denied" ? qsTr("Request keyboard access")
                        : App.hookState === "failed" ? qsTr("Retry capture") : qsTr("Start capture")
                    onClicked: App.requestPermissions()
                    primary: true
                }
                RetroButton {
                    id: openSettings
                    text: qsTr("Open system settings")
                    visible: App.permissionActionable
                    Accessible.name: qsTr("Open operating system permission settings")
                    onClicked: App.openPermissionSettings()
                }
            }
            RetroLabel {
                Layout.fillWidth: true
                visible: !App.captureAllowed
                text: qsTr("Capture is disabled for this launch. You can still use the Typing laboratory.")
                color: Theme.textSecondary
                wrapMode: Text.WordWrap
            }
            RetroLabel {
                visible: Qt.platform.os === "windows"
                Layout.fillWidth: true
                text: qsTr("Run as a standard user. Windows privilege isolation (UIPI) limits editing in elevated apps. Raw-input apps may ignore edits. Pause before entering sensitive text, especially in browser or custom password fields.")
                color: Theme.textSecondary
                wrapMode: Text.WordWrap
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10
            RetroLabel {
                text: qsTr("Custom rules")
                color: Theme.accent
                font.pixelSize: Theme.fontSizeBody
                font.weight: Font.DemiBold
            }
            RetroLabel {
                Layout.fillWidth: true
                text: qsTr("Add JSON rules, keyboard layout overrides, or German exception words in the config folder.")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSmall
                wrapMode: Text.WordWrap
            }
            RetroLabel {
                Layout.fillWidth: true
                text: App.customRulesSummary
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeSmall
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

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borderSubtle }
        RetroLabel {
            text: qsTr("Diagnostic report")
            font.weight: Font.DemiBold
            color: Theme.accent
        }
        RetroLabel {
            Layout.fillWidth: true
            text: qsTr("Save the version, adapter and readiness state for troubleshooting. The report excludes input, personal words, app IDs and file paths.")
            color: Theme.textSecondary
            wrapMode: Text.WordWrap
        }
        RetroButton { text: qsTr("Save report…"); onClicked: exportFile.open() }
        RetroLabel {
            Layout.fillWidth: true
            visible: setupScroll.exportMessage.length > 0
            text: setupScroll.exportMessage
            color: setupScroll.exportFailed ? Theme.danger : Theme.success
            wrapMode: Text.WordWrap
        }
    }
}
