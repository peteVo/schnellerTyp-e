# schnellerTyp-e

An offline cross-platform typing assistant with standalone French and Spanish
and Automatic typing for English, Vietnamese and German. C++20, Qt 6 and QML.

## Downloads and development

| Platform | Latest published download |
| --- | --- |
| Windows x64 | [Windows 0.4.0](https://github.com/peteVo/schnellerTyp-e/releases/tag/windows-v0.4.0) |
| Linux / Omarchy / Arch x86_64 | [Linux 0.4.0](https://github.com/peteVo/schnellerTyp-e/releases/tag/linux-v0.4.0) |

The unified source targets the unreleased 0.5.0 candidate. Published 0.4.0 artifacts do not contain the consolidated changes. Develop from `master` using short-lived feature branches once integration is accepted. Platform release tags and binaries remain independent. Omarchy/Hyprland is the primary development environment.

## Automatic typing

Select **Automatic** for Vietnamese, English and German, or **Automatic (Vietnamese + English)** to disable German conversion. Type Vietnamese using Telex or VNI and, in three-language mode, German using ae, oe, ue and ss. The current word can adjust as you type; Space settles it.
Select **Automatic (English + German)** for German conversion and English
protection in the same mode. This profile enables English and German.
**Automatic (English + French)** restores frequent French accents in mixed
prose and supports French elisions.
**Automatic (English + Spanish)** restores frequent Spanish accents and
preserves typed question and exclamation marks.
For example, with Telex:

    Keys:   hoom nay tooi ddeens New York
    Result: hôm nay tôi đến New York

    Keys:   tooi ddeens Berlin und moechte coffee
    Result: tôi đến Berlin und möchte coffee

In Vietnamese Telex mode, `w` makes `ư`, `ww` types a literal `w`, and `uww`
types `uw`. Automatic also resolves delayed Telex input `nuawx` and `nuwax`
to `nữa`; literal undo remains literal after Space.

Automatic compares literal input with Vietnamese and German candidates using 80,403 offline word-frequency entries and language context. Both Automatic modes prioritize a valid complete Vietnamese candidate over English, including common collisions (`teen` → `tên`, `queen` → `quên`, `is` → `í`). German retains contextual handling when enabled. Use Escape or personal literal words to preserve English spellings. Identical keystrokes can express different intentions; this is not perfect automatic interpretation.

- Press **Escape before Space** to restore the original keys of the current word.
- In Automatic mode, **Ctrl+Alt+V** composes the current word as Vietnamese,
  even when a dictionary or personal literal preference would block it. The
  override ends with the word and never changes saved preferences.
- **Ctrl+Alt+Z** undoes the last current-word keystroke, conversion or temporary
  override. Its history ends when the word is committed or focus changes.
- Add names or technical terms under **Preferences → Keep these words literal**.
- Addresses, paths, identifiers and contractions are kept literal once their
  identifying punctuation is typed.
- German and Vietnamese manual modes and custom JSON profiles remain available.
- New installations default to Automatic; existing saved mode choices are kept.

In native Automatic composition, plain Left/Right/Home/End move within the
unfinished word; Backspace/Delete edit at that caret. Space, punctuation,
Enter or Tab finish composition. Application shortcuts retain their normal
role; the two composition shortcuts above are handled only while applicable.
Right Alt/AltGr does not trigger those shortcuts.

Everything needed for typing runs locally. No account, network service or
typing-history collection is required. Optional debug tracing can include
keystrokes; leave SCHNELLERTYPE_DEBUG unset for normal use.

## Standalone French and Spanish

Select **French** or **Spanish** in the Qt Typing page, tray menu, or Fcitx
configuration. Each mode restores common accents using its own offline
word frequencies. The default backtick compose key lets you enter accents
explicitly, including French ligatures and Spanish inverted punctuation.
Double the prefix to enter it literally. Compose also works with lexical
restoration disabled. See the [key maps and examples](docs/TYPING.md).

## Desktop interface

The compact terminal-inspired Qt/QML settings interface follows the system appearance.
**Typing** contains the mode selector and a live practice field using the real
configured engine. **Preferences** contains Telex/VNI, German rules, French
and Spanish compose settings, personal literal words and shortcuts.
**Setup** contains availability, permissions and
custom-rule recovery. The interface follows the system light/dark appearance
and supports keyboard navigation.

The app stays in the tray when its settings window closes. Left-click the tray
to pause/resume, double-click for settings, and right-click for its menu.
Ctrl+Shift cycles the available built-in and custom profiles, then Off.
Preferences can change or disable that shortcut. Select Automatic to mix all
three languages within one mode.

## Windows

Use the portable Windows x64 zip: unzip the whole folder, then run
schnellerTyp-e.exe. A local build is unsigned. Higher-privilege windows and
applications that reject simulated input require separate compatibility testing.
The settings/practice window intentionally accepts literal keys; the global
hook does not transform its own process.

[BUILD.md](BUILD.md) describes the full build prerequisites. For a matching
MinGW Qt/toolchain build, tools/package-windows-mingw.ps1 assembles a portable
zip and its dependencies. tools/package-windows.ps1 is the MSVC packaging path.

## Linux and macOS

Optional native adapters use Fcitx 5 on Linux and InputMethodKit on macOS. They
share the language engine and saved built-in preferences with the desktop app.
The Fcitx addon provides native status/menu controls and a standard Fcitx
configuration dialog. **Status & Setup** checks the session and exports a
diagnostic report without typed text, personal words, app IDs or paths.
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
literal words and native composition. The optional Windows scratch-window probe
checks the real hook/injection path without editing user documents.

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
