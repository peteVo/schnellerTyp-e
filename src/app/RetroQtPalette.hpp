// SPDX-License-Identifier: MIT
#pragma once

#include "app/RetroPalette.hpp"

#include <QPalette>
#include <QStringView>

namespace st::retro {

inline const Palette& resolve(QStringView appearance, const QPalette& system)
{
    const bool useDark = appearance == u"retro-dark"
        || (appearance == u"system" && system.color(QPalette::Window).lightnessF() < 0.48);
    return useDark ? dark : light;
}

inline QPalette widgetPalette(const QPalette& system, const Palette& tokens)
{
    auto palette = system;
    palette.setColor(QPalette::Window, QColor(tokens.canvas));
    palette.setColor(QPalette::WindowText, QColor(tokens.ink));
    palette.setColor(QPalette::Base, QColor(tokens.field));
    palette.setColor(QPalette::AlternateBase, QColor(tokens.output));
    palette.setColor(QPalette::Text, QColor(tokens.ink));
    palette.setColor(QPalette::Button, QColor(tokens.raised));
    palette.setColor(QPalette::ButtonText, QColor(tokens.ink));
    palette.setColor(QPalette::Highlight, QColor(tokens.select));
    palette.setColor(QPalette::HighlightedText, QColor(tokens.onSelect));
    palette.setColor(QPalette::PlaceholderText, QColor(tokens.muted));
    palette.setColor(QPalette::Light, QColor(tokens.bevelHighlight));
    palette.setColor(QPalette::Mid, QColor(tokens.border));
    palette.setColor(QPalette::Dark, QColor(tokens.bevelShadow));
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        palette.setColor(QPalette::Disabled, role, QColor(tokens.muted));
    return palette;
}

} // namespace st::retro
