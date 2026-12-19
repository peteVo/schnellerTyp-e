# schnellerTyp-e

An offline cross-platform typing assistant for English, Vietnamese, German,
French and Spanish. C++20, Qt 6 and QML.

## Downloads and development

| Platform | Latest published download |
| --- | --- |
| Windows x64 | [Windows 0.4.0](https://github.com/peteVo/schnellerTyp-e/releases/tag/windows-v0.4.0) |
| Linux / Omarchy / Arch x86_64 | [Linux 0.6.1](https://github.com/peteVo/schnellerTyp-e/releases/tag/linux-v0.6.1) |

The 0.7.0 campaign develops the Windows workbench and preserves native
Fcitx support for Omarchy/Hyprland. The downloads above are the published
versions. See the [local candidate instructions](RELEASE.md#local-windows-070-candidate)
and [verification status](VERIFICATION.md).

**0.7.0 remains blocked for release.** In GTK 3 on Wayland, typing immediately
after Ctrl+A or clearing a selection can lose or duplicate text when input
queues up. Wait for the selection or deletion to appear and check the result.
The new Automatic language pairs also miss the independent accuracy targets.
See the [GTK comparison](VERIFICATION.md#private-gtk-3-frontend-comparison),
[per-process workaround](PLATFORMS.md#gtk-3-queued-input) and
[language results](VERIFICATION.md#december-19-language-evaluation).

## Automatic typing

Select **Automatic** for Vietnamese, English and German, or **Automatic (Vietnamese + English)** to disable German conversion. Type Vietnamese using Telex or VNI and, in three-language mode, German using ae, oe, ue and ss. The current word can adjust as you type; Space settles it.
Select **Automatic (English + German)** for German conversion and English
protection in the same mode. This profile enables English and German.
**Automatic (English + French)** restores frequent French accents in mixed
prose and supports French elisions.
**Automatic (English + Spanish)** restores frequent Spanish accents and
preserves typed question and exclamation marks.
Use **Automatic (European)** to combine English, German, French and Spanish.
For example, with Telex:

    Keys:   hoom nay tooi ddeens New York
    Result: hôm nay tôi đến New York

    Keys:   tooi ddeens Berlin und moechte coffee
    Result: tôi đến Berlin und möchte coffee

In Vietnamese Telex mode, `w` makes `ư`, `ww` types a literal `w`, and `uww`
types `uw`. Automatic also resolves delayed Telex input `nuawx` and `nuwax`
to `nữa`; literal undo remains literal after Space.

The two original Automatic profiles compare literal input with their enabled
candidates using offline word frequencies and prior-word context. Both
prioritize a valid complete Vietnamese candidate over English, including
`teen` → `tên`, `queen` → `quên`, and `is` → `í`. German retains contextual
handling when enabled. Use Escape or personal literal words to preserve English
spellings in those cases.

- Press **Escape before Space** to restore the original keys of the current word.
- In Automatic profiles that include Vietnamese, **Ctrl+Alt+V** composes the current word as Vietnamese,
  even when a dictionary or personal literal preference would block it. The
  override ends with the word and never changes saved preferences.
- **Ctrl+Alt+Z** undoes the last current-word keystroke, conversion or temporary
  override. Its history ends when the word is committed or focus changes.
- Add names or technical terms in the personal literal words editor in **Preferences**.
- Addresses, paths, identifiers and contractions are kept literal once their
  identifying punctuation is typed.
- German and Vietnamese manual modes and custom JSON profiles remain available.
- New installations default to Automatic; existing saved mode choices are kept.

In native Automatic composition, plain Left/Right/Home/End move within the
unfinished word; Backspace/Delete edit at that caret. Space, punctuation,
Enter or Tab finish composition. Application shortcuts retain their normal
role; the two composition shortcuts above are handled only while applicable.
Right Alt/AltGr does not trigger those shortcuts.

Typing and practice run locally without an account or network service.
The app keeps the unfinished word in memory for composition and discards
practice at quit. It records no typing history.

## Standalone French and Spanish

Select **French** or **Spanish** in the Windows Languages page, tray menu, or Fcitx
configuration. Each mode restores common accents using its own offline
word frequencies. The default backtick compose key lets you enter accents
explicitly, including French ligatures and Spanish inverted punctuation.
Double the prefix to enter it literally. Compose also works with lexical
restoration disabled. See the [key maps and examples](docs/TYPING.md).

## Desktop interface

The Qt workbench uses the system appearance, Retro Light, Retro Dark or
System Colors. **Typing** replays raw keys with the real engine and can use
a preview profile independent of the active capture mode. **Languages**
finds and selects profiles. **Preferences** holds language settings, personal
literal words, shortcuts and appearance. If an immediate change such as
pausing assistance cannot be saved, it still applies to the current session.
Use **Retry save** before quitting to keep those changes.

**Applications** sets optional pass-through and language rules for exact
Windows executable basenames. **Diagnostics** shows capture status and rule
files and can save a local redacted report. **About** shows the version,
source revision and license links.

Personal words and application rules stay in a draft while you switch
pages. Apply saves the list and asks before removing saved entries.
If the saved list has changed elsewhere, Apply keeps your draft open.
Use **Discard changes** to load the updated list before editing again.

On the first launch with an empty profile, the workbench opens in
**Typing**. **Quick start** explains how to try a mode, change the
default and reach the shortcuts and capture settings. You can hide
or reopen the guide without changing a preference.

On later launches the app starts in the tray when available.
When the tray is available, closing Settings leaves the app running.
Click the icon to reopen Settings, middle-click to cycle profiles, or
right-click for the language, pause, resume and quit actions. Without a tray,
closing the window quits the app.
Ctrl+Shift cycles the available built-in and custom profiles, then Off.
Preferences can change or disable that shortcut. For shortcuts with Alt,
use left Alt. Right Alt is reserved for AltGr. Select Automatic to mix
Vietnamese, English and German within one mode.

## Windows

Extract the whole portable Windows x64 ZIP and run `schnellerTyp-e.exe` as a
standard user. The workbench can open with `--no-hook --no-tray` for offline
practice. The capture adapter excludes its own process, higher-integrity
targets and known native password-style controls. A custom browser or
toolkit field can lack such metadata. Pause assistance for sensitive typing
in those apps. See [platform coverage](PLATFORMS.md).

[BUILD.md](BUILD.md) describes the full build prerequisites. For a matching
MinGW Qt/toolchain build, tools/package-windows-mingw.ps1 assembles a portable
zip and its dependencies. tools/package-windows.ps1 is the MSVC packaging path.

## Linux and macOS

Optional native adapters use Fcitx 5 on Linux and InputMethodKit on macOS. They
share the language engine and saved built-in preferences with the desktop app.
On Arch and Omarchy, open **schnellerTyp-e** from the app launcher. Switch
between English (US) and the native input source, choose a typing mode and
try it in the practice editor. **Preferences** holds language options and
literal words. **Applications** lets you set rules for individual apps.
**Setup** checks the session and exports privacy-preserving diagnostics.
**Repair setup files** previews the Fcitx toolkit and Chromium changes.
It backs up existing files beside the originals and verifies the saved
content. **Undo repair** restores the last repair while the window is
open, provided the files and backups are unchanged. Neither action
restarts Fcitx.
In Automatic mode, **Ctrl+Alt+L** keeps the current word literal and remembers
its raw spelling. App preferences can choose a mode or literal input for an
exact client ID. Unsupported saved JSON profiles pass through literally;
choose a built-in mode to resume assistance.
See the [native Arch package guide](packaging/linux/fcitx5/README.md) for
installation, upgrades, rollback and the isolated desktop test harness.
See [PLATFORMS.md](PLATFORMS.md) for build flags, installation and verification
limits. The legacy Linux/X11 and macOS event-injection backends remain available.
The X11 backend is not a native Wayland solution. Avoid running a native input
method and the legacy hook against the same typing session.

## Build and tests

The engine tests require only a C++20 compiler and CMake:

    cmake -S . -B build-core -DSCHNELLERTYPE_BUILD_APP=OFF
    cmake --build build-core --config Release --parallel
    ctest --test-dir build-core -C Release --output-on-failure

The full desktop app additionally requires Qt 6.4+ and libuiohook. Tests simulate
the final visible text, including mixed languages, editing, reset boundaries,
literal words and native composition. The optional Windows scratch-window
probe checks the real hook and delivery path in an approved scratch environment
with synthetic text.

    src/core/       platform-independent rules, Automatic and composition session
    src/hook/       keyboard capture and legacy native injectors
    src/app/        shared preferences, Qt bridge and tray
    src/platform/   optional Fcitx 5 and InputMethodKit hosts
    qml/            settings and practice interface
    tests/          core, native-preference and opt-in Windows integration checks
    config/         custom rules and exception examples

## Data and attribution

Application code is MIT. The filtered word-frequency data is CC BY-SA 4.0,
derived from wordfreq 3.1.1 by Robyn Speer. Its full attribution and license are
in src/core/auto/data/; tools/generate-frequency-data.py reproduces the
checked-in tables. Python/wordfreq is development tooling, not an app dependency.
German sharp-S candidate data is derived from
[enz/german-wordlist](https://github.com/enz/german-wordlist) and licensed under
CC0 1.0; source details and scope are in
[NOTICE-german-spelling.md](src/core/auto/data/NOTICE-german-spelling.md).
See [NOTICE.md](NOTICE.md) for all attributions and the relationship to UniKey.
