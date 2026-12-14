pragma Singleton

// SPDX-License-Identifier: MIT

import QtQuick
import SchnellerTypE.Backend

QtObject {
    readonly property var colors: App.presentationPalette
    // Qt's offscreen default can resolve to a narrow display face on Windows.
    // Segoe UI is installed with Windows; native Qt fallback handles other OSes.
    readonly property string fontFamily: Qt.platform.os === "windows" ? "Segoe UI" : Qt.application.font.family
    readonly property string monoFamily: Qt.platform.os === "windows" ? "Consolas" : "monospace"
    readonly property color background: colors.canvas
    readonly property color rail: colors.raised
    readonly property color surface: colors.panel
    readonly property color surfaceRaised: colors.raised
    readonly property color outputSurface: colors.output
    readonly property color fieldSurface: colors.field
    readonly property color border: colors.border
    readonly property color borderSubtle: colors.border
    readonly property color bevelHighlight: colors.highlight
    readonly property color bevelShadow: colors.shadow
    readonly property color textPrimary: colors.ink
    readonly property color textSecondary: colors.secondary
    readonly property color textMuted: colors.muted
    readonly property color accent: colors.select
    readonly property color accentStrong: colors.select
    readonly property color accentSoft: colors.raised
    readonly property color accentText: colors.onSelect
    readonly property color success: colors.success
    readonly property color warning: colors.warning
    readonly property color danger: colors.error
    readonly property color focus: colors.focus

    readonly property int radius: 0
    readonly property int radiusSmall: 0
    readonly property int gap: 16
    readonly property int gapSmall: 8
    readonly property int padding: 16

    readonly property int fontSizeTitle: 22
    readonly property int fontSizeSection: 12
    readonly property int fontSizeBody: 14
    readonly property int fontSizeSmall: 12

    function statusColor(state) {
        switch (state) {
        case "running": return success
        case "starting": return warning
        case "failed": return danger
        default: return textMuted
        }
    }
}
