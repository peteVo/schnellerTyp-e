# Native input methods

Windows is the primary development environment for the 0.7.0 campaign. Omarchy/Hyprland remains a native release target. The Windows tray application uses tagged input events and checks the target before applying queued edits.
Automatic gives valid complete Vietnamese spellings priority over English; established German context and explicit literal overrides remain. The `auto-vi-en` mode disables German selection entirely. Ambiguous sequences may require Escape or a personal literal word.

The optional native adapters reuse the same engine through `CompositionSession`:
edits affect an owned preedit buffer. In Automatic mode, plain Left/Right/Home/End
move within that buffer and Backspace/Delete edit at the caret. Space and
punctuation commit it; Enter, Tab, broader navigation and ordinary command
shortcuts commit pending text before being forwarded. Ctrl+Alt+V temporarily
forces the current word in Automatic profiles with Vietnamese enabled.
Ctrl+Alt+Z undoes a current-word edit.
Native hosts
reload saved built-in mode and language preferences when activated. A saved
custom JSON mode passes through literally in the native adapters.
French (`fr`) and Spanish (`es`) are built-in choices in the Qt tray and
Fcitx configuration. InputMethodKit uses the saved built-in global mode.
All adapters share the explicit compose and accent settings described in
the [typing guide](docs/TYPING.md).
Disable the desktop keyboard hook when using a native input source so there
is only one processor of your keystrokes.

## Shared behavior and Windows adaptation

Language selection, word overrides, bounded current-word undo and native caret
editing remain C++20 code under `src/core/`, with no Qt or OS dependencies.
The core test suite runs on MSVC, Linux and macOS. Adapters translate keys and
modifiers; Right Alt/AltGr is excluded from composition shortcuts.

The Windows hook uses the shared selection/override/undo behavior through its
existing end-of-word edit contract. Navigation still ends its tracked word.
Native caret editing is exposed by `CompositionSession::Result::cursor` in
Unicode codepoints. A future Windows TSF adapter can use this same session and
translate the cursor to UTF-16, as the macOS adapter does. It should own a native
composition buffer rather than backspace across application-owned text.
Windows interactive hook tests remain opt-in; compilation and shared-core tests
do not establish compatibility with every Windows application.
The Windows hook checks that the same foreground window, focused control,
thread and process still own each queued edit. It excludes elevated processes,
its own windows and Edit/RichEdit controls marked with the password style.
Custom and browser fields can have no corresponding native password-style
control. Pause assistance before entering sensitive text in those apps.
The hook does not log key identities or edit text.

The Windows mapper tracks the Caps Lock toggle and held state in memory
across pauses. It ignores repeated down events until release. A failed
edit stops further processing until capture is restarted. Changing the
enabled preference alone cannot restart failed delivery. Test physical
lock-key behavior and recovery in an approved scratch session. The hook
can miss lock state changes while the desktop is inaccessible.

Pausing or reloading a profile cancels pending replacements and clears
the tracked word. A key still being translated during the change passes
through without contributing to the new word. The synthetic replay tests
exercise the actual engine and queue with two simulated targets. They also
check a password-style change in place and the return of tagged Backspace
and Unicode events. No worker thread sends input during this test.

The layout translator accepts a complete UTF-16 surrogate pair returned
by one key as a single character. It leaves isolated surrogates, dead
keys and multiple characters returned together to Windows. A queued
supplementary character produces two tagged Unicode presses. Deleting
a combining sequence still depends on how the editor handles Backspace.

Queued navigation, Tab and Enter retain the scan code, extended-key flag
and original Shift state. If Shift changes before delivery, the hook drops
the command and pending edits for that context. This prevents a delayed
Delete or Insert from becoming Cut or Paste when the change is detected.
The synthetic sender checks both keypad and dedicated keys. Modifier
changes can still race the final send, and a partial send may already have
changed the target. The app stops further delivery after a detected error.
Check the affected text before restarting capture. Dead keys, a second
IME, rapid selection changes and non-US physical layouts require separate
scratch testing. A foreground check cannot make delivery atomic.

## Omarchy / Linux (Fcitx 5)

Prerequisites: a C++20 compiler, CMake 3.21+, Fcitx 5 development files and Qt 6.4+
Core, Widgets and DBus. The addon itself links Qt Core; Status & Setup uses
Widgets and DBus. The native package does not need libuiohook, XTest or Qt Quick.
The optional
legacy settings panel uses Qt Quick and can be launched with `--no-hook`.
The addon also exposes built-in preferences through Fcitx's standard
configuration dialog, requiring no legacy app. The
[native Arch package guide](packaging/linux/fcitx5/README.md) is the preferred
installation/upgrade path on Omarchy.

```sh
cmake -S . -B build-native -DSCHNELLERTYPE_BUILD_APP=OFF \
  -DSCHNELLERTYPE_BUILD_FCITX5=ON -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
sudo cmake --install build-native
```

If Fcitx is already running, restart it through the desktop's existing service.
If it is not running, start `fcitx5 -d` once for the current desktop session.
Open `fcitx5-configtool`, disable the
"Only show current language" filter if needed, and add **schnellerTyp-e**. Select
that input method once; Automatic interprets words within that one source. On
Omarchy reuse its existing Fcitx service/autostart when present.
The addon uses per-field composition and bypasses password/sensitive fields
when the client reports those capabilities. Toolkit support must be checked in
your actual browser/editor applications on Wayland and XWayland.

The native build includes `fcitx5-composition`: an in-memory client with an
isolated settings directory and all unrelated desktop addons disabled. It loads
the built shared addon through Fcitx's actual loader and exercises its callbacks,
including UTF-8 cursor placement, one-time focus-out commits, editing,
shortcuts, field isolation, sensitive-field
transitions, and saved settings. It does not establish Wayland protocol or
browser/editor compatibility. See [VERIFICATION.md](VERIFICATION.md) for the
local desktop results and compatibility limits.

Use the existing X11 tray app as a separate fallback; its erase-and-retype
behavior is not native Wayland support. IBus integration is not included.

### GTK 3 queued input

On Wayland, an asynchronous Fcitx GTK 3 client can apply Ctrl+A or
Backspace after the next word has already begun. This can delete,
duplicate or change text. Check the selection or deletion before typing
again. For important text use a client you have verified independently.

In the private GTK 3 scratch client, synchronous mode passed the queued
comparisons. For an optional per-process check, launch a fresh instance
of a GTK 3 editor with `FCITX_ENABLE_SYNC_MODE=1` in its environment.
For example, replace `your-gtk3-editor` with its executable name in
`env FCITX_ENABLE_SYNC_MODE=1 your-gtk3-editor`. Use a blank scratch
document and synthetic text. A command that reuses an existing process
may leave its environment unchanged. Closing that process and launching
normally ends the workaround.

A separate duplicate insertion when the editor moved focus during a
commit was fixed in the addon at 3de988b. The
[nested focus test](VERIFICATION.md#gtk-focus-inside-insertion)
passed with both asynchronous and synchronous clients. The queued
shortcut problem remains open.
Synchronous processing can stall the application's event loop while it
waits for Fcitx. Keep this setting out of login files and service
configuration. The [private asynchronous comparison](VERIFICATION.md#private-gtk-3-frontend-comparison)
is diagnostic only. Do not install its module.

## macOS (InputMethodKit)

Build on a Mac with Xcode command-line tools, CMake and Qt 6 Core:

```sh
cmake -S . -B build-native -DSCHNELLERTYPE_BUILD_APP=OFF \
  -DSCHNELLERTYPE_BUILD_MACOS_INPUT_METHOD=ON \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
```

The output is `schnellerTyp-e-input-method.app`. Follow
[the local installation guide](packaging/macos/input-method/README.md) to add it
to Input Sources. Distributing it to another Mac also requires bundling Qt Core
(for example with `macdeployqt`), Developer ID signing and notarization.
The native host builds in Actions. Registration and typing on an actual Mac
remain experimental. Its secure-input bypass relies on the system signal.

## Verification

The workflow in `.github/workflows/build.yml` runs core tests on all three
operating systems, builds the Linux and macOS input methods, and builds the
Windows desktop app and scratch probe with MSVC. The [verification
record](VERIFICATION.md) gives the candidate commit and its results.

For a dependency-free core check:

```sh
cmake -S . -B build-core -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_WERROR=ON
cmake --build build-core --config Release --parallel
ctest --test-dir build-core -C Release --output-on-failure
```

On Windows, `SCHNELLERTYPE_BUILD_INTERACTIVE_TESTS=ON` additionally builds
`schnellertype_hook_probe`. Run it only on an approved, isolated, unlocked
desktop with Caps Lock off and all modifiers released. Keep other applications
closed. It creates a scratch editor and binds the hook to that field. Each
synthetic chord uses one batch. The probe stops at the first mismatch or
detected focus loss and omits the field contents from the report. Windows
can change focus during a send. After a partial send the probe only releases
unmatched keys if it still owns focus. Check modifier state before resuming.
Use a US keyboard layout for the `--fr` and `--es` probes. Each option tests
its standalone mode, including compose, restoration, literal recovery and
technical tokens.
Automatic probe flags are `--auto-de-en`, `--auto-fr-en`, `--auto-es-en` and
`--auto-european`. The `--auto-multilingual` flag checks the explicit
experimental profile.

### Physical acceptance and approval

- **ThinkPad Omarchy.** Review the candidate package and checksum before
  authorizing installation. In the live Hyprland session, use a blank Qt
  Wayland scratch editor and a fresh Chromium XWayland scratch profile.
  Select French, Spanish and each stable Automatic profile. Check compose,
  conversion, Escape and undo, two independent fields, a synthetic password
  field, native status and app-mode persistence after login. Use the existing
  English (US) layout and existing Fcitx service.
  [Fcitx setup and rollback](packaging/linux/fcitx5/README.md),
  [typing samples](docs/TYPING.md)
- **TryOmarchy.** Independently build the candidate and run the private matrix.
  Follow it with the same physical scratch checks and record the session,
  Fcitx and browser versions.

  ```sh
  cmake -S . -B build-native -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_FCITX5=ON \
    -DSCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES=ON \
    -DSCHNELLERTYPE_WERROR=ON -DCMAKE_INSTALL_PREFIX=/usr
  cmake --build build-native --parallel 2
  ctest --test-dir build-native --output-on-failure
  python3 tools/verify-linux-desktop.py --build-dir build-native --browser chromium \
    --clients gtk-wayland qt-wayland qt-xwayland chromium-xwayland \
    --standalone --automatic-profiles --trace-input
  python3 tools/verify-linux-desktop.py --build-dir build-native --browser chromium \
    --clients gtk-wayland --standalone --automatic-profiles --trace-input --gtk-sync
  ```

- **Windows.** A native Qt/MinGW Release build compiled the scratch probe.
  Run it only in an owner-approved unlocked scratch session with the dedicated
  editor focused. Stop immediately if focus leaves the editor. Run it once
  without arguments and once for each of `--vi`, `--vni`, `--vi-en`,
  `--vi-en-vni`, `--fr`, `--es`, `--auto-de-en`, `--auto-fr-en`,
  `--auto-es-en` and `--auto-european`. Use the separate
  `--auto-multilingual` probe for the explicit experiment.
  From the current build directory with its matching runtime on PATH, run
  `.\schnellertype_hook_probe.exe --fr` for French.
  Run each command separately and stop on any failure or loss of focus.
  Check keypad and dedicated End and Enter, Caps Lock across a pause,
  and switching between two blank scratch targets with distinct rules.
  Verify the 820×740 and 640×560 windows, native tray close vs Quit and
  actual accessibility settings. Repeat the extracted no-hook portable
  smoke from a clean standard-user machine or VM without Qt tools.
  [Windows build and dependencies](BUILD.md#windows)
  [Portable verification](RELEASE.md#local-windows-070-candidate)
- **macOS.** Build and register the InputMethodKit bundle with owner approval.
  In blank text clients, select the saved French, Spanish and stable
  Automatic modes. Check marked text, caret editing, focus commits, current
  word Escape/undo and system secure-input bypass with a synthetic value.
  [InputMethodKit setup](packaging/macos/input-method/README.md)
- **Approval.** Review the stacked campaign PR and its verification.
  Authorize merge and any per-platform tag, signing or publication
  separately after the physical gates. [Release process](RELEASE.md)
