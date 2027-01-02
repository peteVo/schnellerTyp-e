// SPDX-License-Identifier: MIT
#pragma once

// One semantic palette contract for Qt Quick and the native Fcitx Widgets UI.
// Keep the values in DESIGN.md in sync; no platform-specific color forks.
namespace st::retro {
struct Palette {
    const char* canvas;
    const char* panel;
    const char* field;
    const char* output;
    const char* raised;
    const char* ink;
    const char* secondary;
    const char* muted;
    const char* select;
    const char* onSelect;
    const char* border;
    const char* bevelHighlight;
    const char* bevelShadow;
    const char* success;
    const char* warning;
    const char* error;
    const char* focus;
};

inline constexpr Palette light{"#E5DECA", "#F7F1DF", "#FFFAF0", "#E4E9D8",
    "#D6CEBA", "#34382F", "#57584B", "#5C5647", "#233E52", "#FFF5DF",
    "#79715D", "#FFF8E8", "#8D8571", "#365B3A", "#785019", "#952F29", "#245D91"};
inline constexpr Palette dark{"#242923", "#30362E", "#1C251F", "#26392F",
    "#3C463B", "#F0EAD7", "#D0CCB8", "#B9B7A7", "#A8C6D5", "#182A32",
    "#909580", "#697363", "#111710", "#B0D5A1", "#E7BD72", "#F1AAA2", "#C6E2F0"};
} // namespace st::retro
