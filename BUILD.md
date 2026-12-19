# Building and using schnellerTyp-e

A cross-platform input method editor with Vietnamese (Telex/VNI), German,
French and Spanish typing modes. The desktop tray app uses a keyboard hook.
The native Linux and macOS adapters compose through their input-method
frameworks.

- [What you need everywhere](#what-you-need-everywhere)
- [Windows](#windows)
- [macOS](#macos)
- [Linux](#linux)
  - [Arch Linux and CachyOS](#arch-linux-and-cachyos)
  - [Debian and Ubuntu](#debian-and-ubuntu)
  - [Fedora](#fedora)
  - [Wayland](#wayland)
- [Using it](#using-it)
- [Extending it without a compiler](#extending-it-without-a-compiler)
- [Troubleshooting](#troubleshooting)

---

## What you need everywhere

| Dependency | Minimum | Notes |
|---|---|---|
| A C++20 compiler | MSVC 19.30 / Clang 14 / GCC 11 | |
| CMake | 3.21 | Ninja recommended |
| Qt | 6.4 | `Core Gui Qml Quick QuickControls2 Widgets` |
| libuiohook | 1.2 | Either the 1.2 or the 1.3 dispatch API; CMake detects which. **Not available in vcpkg — build from source.** |

The generic build, once the dependencies are in place, is the same on all three
platforms:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure     # runs the engine tests
```

The core suites replay deterministic synthetic typing and need no display
server or hook. A desktop build also enables native settings tests and
isolated Qt smoke. Set `SCHNELLERTYPE_BUILD_APP=OFF` for the Qt-independent
core build.

Useful options:

| Option | Default | Meaning |
|---|---|---|
| `-DSCHNELLERTYPE_BUILD_TESTS=OFF` | `ON` | Skip the test target |
| `-DSCHNELLERTYPE_WERROR=ON` | `OFF` | Warnings become errors |
| `-DUIOHOOK_ROOT=<prefix>` | — | Where to find libuiohook, if it is not on the default search path |

---

## Windows

Use matching x64 Qt, compiler and libuiohook ABIs in separate directories.
See the [MinGW](RELEASE.md#local-windows-070-candidate) and
[MSVC](RELEASE.md#separate-msvc-candidate) candidate procedures for a local
build, isolated package verification and rollback. The instructions below
cover MSVC development builds.

### 1. Prerequisites

Install **Visual Studio 2022 or newer** with the "Desktop development with C++"
workload, and Qt 6 from the official online installer
(<https://www.qt.io/download-qt-installer>) — pick **Qt 6.5 or newer → MSVC
64-bit** plus the *Qt Quick* modules.

**libuiohook is not in vcpkg.** There is no `uiohook` port, so build it from
source once. It needs nothing but the compiler on Windows (it links only
`Advapi32`):

```powershell
git clone --branch 1.2.2 https://github.com/kwhat/libuiohook.git C:\src\libuiohook
git -C C:\src\libuiohook rev-parse HEAD
cmake -S C:\src\libuiohook -B C:\src\libuiohook\build-x64 -A x64 `
      -DBUILD_SHARED_LIBS=ON -DCMAKE_INSTALL_PREFIX=C:\libs\uiohook
cmake --build C:\src\libuiohook\build-x64 --config Release
cmake --install C:\src\libuiohook\build-x64 --config Release
```

The campaign checks for source commit
`23acecfe207f8a8b5161bec97a8a6fd6ad0aea88`. That leaves
`C:\libs\uiohook\include\uiohook.h`, `lib\uiohook.lib` and
`bin\uiohook.dll`.

**Pass `-A x64` explicitly.** Otherwise the architecture depends on which
developer prompt is open and which generator CMake chose, and a 32-bit
libuiohook against a 64-bit app fails as four unresolved `hook_*` symbols with
one easily-missed `LNK4272` warning above them. Verify with
`dumpbin /headers C:\libs\uiohook\lib\uiohook.lib | findstr machine`; a
build tree cannot change platform in place, so use a fresh directory if you
need to redo it.

### 2. Configure and build

```powershell
cmake -S . -B build-msvc -G Ninja `
      -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64 `
      -DUIOHOOK_ROOT=C:/libs/uiohook
cmake --build build-msvc --parallel
ctest --test-dir build-msvc --output-on-failure
```

Run this from a **Developer PowerShell for VS** so the MSVC toolchain is on the
path. Ninja avoids pinning a Visual Studio generator version; if you prefer the
VS generator, note that `Visual Studio 18 2026` needs CMake 4.2 or newer.

The build copies `uiohook.dll` next to the executable automatically.

### 3. Make it runnable outside the build tree

```powershell
& 'C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe' --release --qmldir qml build-msvc\schnellerTyp-e.exe
```

Keep the executable and deployed DLLs, Qt plugins and QML modules together.
Test the extracted folder with no developer Qt on PATH before sharing it.

### 4. Permissions and platform notes

- **No permission prompt.** The low-level keyboard hook (`SetWindowsHookEx`
  with `WH_KEYBOARD_LL`) and `SendInput` both work for a normal user account.
- **Elevated windows and ambiguous targets.** The app checks foreground and
  focused control identity and delivers only at standard user integrity or
  lower. UIPI and the Windows secure desktop also restrict delivery.
- **Sensitive fields.** The hook bypasses native Edit and RichEdit controls
  marked with the password style. Custom browser and toolkit password fields can
  share the same native window as ordinary fields. Pause assistance before
  entering sensitive text in those apps.
- **Raw input and remote clients.** These clients can handle simulated input
  differently. Use dedicated scratch fields to verify any supported path.
- **Portable startup.** The ZIP is unsigned. Verify its checksum from your
  trusted copy and leave Windows protection enabled. Launch with
  `--no-hook --no-tray` to open the settings and practice without capture.
  Packaging does not add a startup entry.

---

## macOS

### 1. Prerequisites

```bash
brew install cmake ninja qt@6 libuiohook
```

### 2. Build

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)"
cmake --build build --parallel
```

The build produces `build/schnellerTyp-e.app` and ad-hoc signs it, because
macOS grants Accessibility to a *signed identity*, not to a path.

### 3. Grant Accessibility

The first launch pops the system dialog. If you miss it, or the button in the
app does nothing:

> System Settings → Privacy & Security → **Accessibility** → enable
> **schnellerTyp-e**

Then quit and relaunch the app — the entitlement is read at process start.

**The rebuild trap:** an ad-hoc signature (`codesign -s -`) produces a *new*
identity every time you rebuild, so macOS treats the rebuilt app as a different
program and the Accessibility switch silently stops applying. Symptoms: the
switch is on, the app says access is denied. The fix is to remove the entry with
the "−" button and add the app again. For anything beyond local development,
sign with a real Developer ID:

```bash
codesign --force --deep --options runtime \
  --entitlements packaging/macos/schnellerTyp-e.entitlements \
  --sign "Developer ID Application: Your Name (TEAMID)" build/schnellerTyp-e.app
xcrun notarytool submit ... && xcrun stapler staple build/schnellerTyp-e.app
```

### 4. Platform notes

- **No Dock icon.** `LSUIElement` is set in `Info.plist`, so the app lives in
  the menu bar only. Remove that key if you would rather have a Dock tile.
- **Not sandboxable.** A global keyboard hook is incompatible with the App
  Sandbox, so schnellerTyp-e cannot ship through the Mac App Store. Direct
  distribution with Developer ID + notarisation is the supported route.
- **Secure input.** While a password field has focus, macOS enables Secure Event
  Input and no event tap sees the keyboard — including this one. That is correct
  and desirable. Some apps (Terminal with "Secure Keyboard Entry", some password
  managers) leave it on longer than you expect; if the app seems dead
  everywhere, that is usually why.
- **Start at login:** System Settings → General → Login Items → add the app.

---

## Linux

Use the native Fcitx 5 adapter on Wayland, including Omarchy/Hyprland.
The legacy desktop keyboard hook requires an **X11 session**.

### Omarchy / native Fcitx 5

Install the native build prerequisites from the official repositories:

```bash
omarchy pkg add gcc cmake ninja fcitx5 qt6-base
cmake -S . -B build-native -G Ninja \
  -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_FCITX5=ON \
  -DSCHNELLERTYPE_WERROR=ON -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
```

This builds the native input method without libuiohook or Qt Quick. The tests
include an isolated in-memory Fcitx client; they do not send keys to your
desktop or change your input-method configuration.

To inspect the installation before changing the system:

```bash
DESTDIR="$PWD/build-native/stage" cmake --install build-native
```

For installation, upgrades and rollback on Omarchy, use the
[native Arch package](packaging/linux/fcitx5/README.md) rather than unmanaged
file installation. It also documents the supported GTK/Chromium launch
configuration and desktop verification. The raw `cmake --install` path remains
available for other distributions. Do not add another autostart if Fcitx is
already managed by your desktop.

### Arch Linux and CachyOS

libuiohook is in the AUR, everything else is in the official repositories.

```bash
sudo pacman -S --needed base-devel cmake ninja git \
                        qt6-base qt6-declarative \
                        libx11 libxtst libxi libxkbcommon libxkbcommon-x11

# libuiohook from the AUR — with an AUR helper:
paru -S libuiohook          # or: yay -S libuiohook

# ...or by hand:
git clone https://aur.archlinux.org/libuiohook.git
cd libuiohook && makepkg -si && cd ..
```

Then either build directly:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/schnellerTyp-e
```

or build a package, which also installs the desktop entry and an autostart file:

```bash
cd packaging/linux
makepkg -si
```

**CachyOS specifics.** CachyOS is Arch underneath, so the commands above are
unchanged. Two things are worth knowing:

- CachyOS ships several desktop flavours. The KDE Plasma and Xfce X11 sessions
  work as documented. If you installed the **Wayland** session (the default for
  the Plasma and GNOME editions), pick the *X11* session at the login screen —
  the session type is shown in the app's status pane, so you can check without
  guessing.
- If you use one of the CachyOS optimised repositories, `qt6-base` may come from
  `cachyos-v3` or `cachyos-v4`. That is fine; the CMake configuration does not
  care which repository Qt came from.

### Debian and Ubuntu

```bash
sudo apt install build-essential cmake ninja-build git \
                 qt6-base-dev qt6-declarative-dev \
                 qml6-module-qtquick qml6-module-qtquick-controls \
                 qml6-module-qtquick-layouts qml6-module-qtquick-templates \
                 qml6-module-qtqml-workerscript \
                 libx11-dev libxtst-dev libxi-dev \
                 libxkbcommon-dev libxkbcommon-x11-dev libx11-xcb-dev \
                 libxkbfile-dev libxt-dev
```

libuiohook is not packaged, so build it once:

```bash
git clone https://github.com/kwhat/libuiohook
cmake -S libuiohook -B libuiohook/build -DCMAKE_BUILD_TYPE=Release \
      -DBUILD_SHARED_LIBS=ON -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build libuiohook/build --parallel
sudo cmake --install libuiohook/build && sudo ldconfig
```

Then the generic build. Ubuntu 24.04 ships Qt 6.4, which is exactly why the
project's minimum is 6.4 rather than 6.5.

### Fedora

```bash
sudo dnf install gcc-c++ cmake ninja-build git \
                 qt6-qtbase-devel qt6-qtdeclarative-devel \
                 libX11-devel libXtst-devel libXi-devel \
                 libxkbcommon-devel libxkbcommon-x11-devel libxkbfile-devel
```

libuiohook is not in the Fedora repositories either; build it as shown above.

### Autostart

```bash
mkdir -p ~/.config/autostart
cp packaging/linux/schnellerTyp-e.desktop ~/.config/autostart/
```

### Wayland

The native Fcitx 5 adapter composes text through the input-method framework
instead of observing and replacing another application's keystrokes. Use the
[native build above](#omarchy--native-fcitx-5) on Omarchy/Hyprland. Toolkit and
application support determines whether Fcitx receives input in each field.

The legacy libuiohook/XTest backend cannot process native Wayland applications.
Its status pane reports this limitation. Running it alongside the native
adapter can process input twice; use only one backend for a typing session.

### The X11 limitation worth knowing about

The legacy X11 path uses `XRecord` to observe keystrokes the editor has
already received. A replacement needs an extra Backspace and can race the
next keystroke. Earlier X11 tests observed dropped characters at around
50 ms per keystroke. That measurement does not establish a safe input rate.

The Windows hook can suppress a handled key and queue the replacement.
Focus changes, modifiers, editor behavior and delivery errors still matter.
The native Linux adapter has a separate [GTK ordering issue](VERIFICATION.md#queued-gtk-shortcut-reproduction).
Core processing benchmarks exclude keyboard delivery on every platform.

---

## Using it

**The tray icon** shows the default profile badge or `OFF` when paused
or capture is stopped. A per-application override can differ from the badge.
Use **Typing** to preview French or Spanish. To change the default,
select the mode in **Languages** and choose **Use for typing**.
Use **Preferences** to change its compose prefix or disable lexical
restoration. The [typing guide](docs/TYPING.md) lists the keys.

| Action | Result |
|---|---|
| Left click | Open settings |
| Middle click | Next language |
| Ctrl + Shift | Next language, or Off (see below) |
| Double click | Open settings |
| Right click | Menu: capture status, settings, pause/resume, grouped modes, reload rules, config folder, quit |

Closing settings hides the window if the tray is available. The tray menu
and the Quit button exit the app. Without the tray, closing settings exits.

On Windows, **Applications** accepts exact executable names such as
`editor.exe`. Matching ignores case. A rule chooses a mode or passes input
through for that executable. An identified application without a rule uses
the default profile. With rules configured, capture leaves input unchanged
when the focused executable cannot be identified. Names are entered manually
and stored locally. Rules use basenames, so executables with the same basename
share a rule. Linux settings use Fcitx application IDs.

### The keyboard shortcut

**Tap Ctrl and Shift together and let go** — without pressing anything else —
to step through the profiles and Off:

```
Automatic  →  Automatic (Vietnamese + English)  →  Automatic (English + German)
  →  Automatic (English + French)  →  Automatic (English + Spanish)
  →  Automatic (European)  →  German  →  Vietnamese  →  French  →  Spanish  →  Off
```

Everything you have loaded is in the rotation, so a custom JSON rule set joins
it with no extra configuration. Coming back from Off always lands on the first
profile.

It fires on **release**, and any other key pressed while the modifiers are down
cancels it. That is what lets it coexist with the shortcuts you already use:
Ctrl+Shift+T reopens your browser tab exactly as before, because the `T`
stands the chord down on its way through. On Windows, use left Alt for
shortcuts. The hook reserves right Alt for AltGr.

Preferences → Shortcuts offers **Ctrl + Shift**, **Ctrl + Alt**, **Alt + Shift** or
**No shortcut**. On macOS these read Control, Option and Shift. Pick a different
one if something else on your system already claims a bare modifier tap — some
Windows installations use Ctrl+Shift to switch keyboard layouts, under
*Settings → Time & language → Typing → Advanced keyboard settings → Input
language hot keys*.

If the chord seems inactive, check capture status in Diagnostics and observe
the selected mode in the workbench. The local `schnellerTyp-e.log` records
startup stages, Qt warning levels and crash locations. It omits shortcut
activity, custom profile names and Qt message bodies. The diagnostic export
is a separate, redacted report. Keep local crash logs private.

### German

| Type | Get |
|---|---|
| `ae` `oe` `ue` | `ä` `ö` `ü` (`Ae` → `Ä`, `AE` → `Ä`) |
| `ss` | `ß` |

The interesting part is the words where those letter pairs are *not* an umlaut.
Three mechanisms, all optional, all independent of typing speed:

1. **Exception dictionary.** `dauer`, `duell`, `wasser`, `essen`, `aussehen`
   and friends stay literal. It is not a fixed decision: the transformation is
   held back only while what you have typed still matches a dictionary entry, so
   `duell` stays `duell` while `duester` becomes `düster`, and `aussehen` stays
   intact while `aussen` becomes `außen`.
2. **Double-key undo.** `ue` gives `ü`; press `e` once more and you get `ue`
   back, pinned. So `Dauer` can be typed `d a u e e r` even with the dictionary
   off. This is UniKey's convention, generalised.
3. **Escape key** (`\` by default). The next keystroke is literal and the
   backslash is never typed: `mu\esli` → `muesli`.

`ss → ß` is on by default because you asked for it, but it is the rule that
misfires most often in modern orthography (`Wasser`, `dass`, `Fluss` all keep
`ss`). It has its own switch in the settings window.

### Vietnamese

**Telex**

| Type | Get |
|---|---|
| `aa` `ee` `oo` | `â` `ê` `ô` |
| `aw` `ow` `uw` | `ă` `ơ` `ư` (`w` alone → `ư`) |
| `dd` | `đ` |
| `s f r x j` | sắc, huyền, hỏi, ngã, nặng |
| `z` | remove the tone |

**VNI**

| Type | Get |
|---|---|
| `6` `7` `8` `9` | circumflex, horn, breve, `đ` |
| `1 2 3 4 5` | the five tones |
| `0` | remove the tone |

Both methods support:

- **free tone marking** — `toans` and `toasn` both give `toán`;
- **correct tone placement**, including `qu` and `gi` as onset digraphs
  (`quá`, `giữ` — never `qùa`), and a switch between the traditional `hòa` and
  the modern `hoà`;
- **double-key undo** — `as` → `á`, `ass` → `as`; `aa` → `â`, `aaa` → `aa`;
- **spelling check** — a diacritic that would produce an impossible syllable is
  refused and the key is typed literally (`batf` stays `batf`);
- **auto-restore** — a finished word that turns out not to be Vietnamese is
  rewritten with your original keystrokes, so typing `away` in Telex leaves
  `away` and not `ăay`. This fires on a printable word separator (space,
  punctuation); Enter and Tab end the word without restoring it.

---

## Extending it without a compiler

Choose **Open config folder** under **Custom rules** in **Diagnostics**.
The folder contains the following items.

```
rules/       *.json  — extra languages and text expansions
layouts/     *.json  — keyboard layout overrides
german-exceptions.txt
```

A rule file becomes a new entry in the language selector, with its own tray
badge, as soon as you press **Reload**:

```json
{
  "id": "es",
  "displayName": "Spanish accents",
  "badge": "ES",
  "rules": [
    { "trigger": "n~", "replacement": "ñ" },
    { "trigger": "e'", "replacement": "é" },
    { "trigger": "btw", "replacement": "by the way", "smartCase": true }
  ]
}
```

`config/custom-rules.example.json` documents every field.

**Layout overrides.** The key mapper resolves characters from the libuiohook
virtual key code, and its built-in table is US QWERTY. On QWERTZ the physical Y
and Z keys are swapped, and on AZERTY most of the alphabet moves — which matters
because Telex's `z` and `w` are input-method keys. Drop a file in `layouts/`:

```json
{ "keys": {
    "VC_Y": { "plain": "z", "shift": "Z" },
    "VC_Z": { "plain": "y", "shift": "Y" }
} }
```

Files named `*.example.json` are treated as documentation and skipped.

**A new language in C++** means subclassing `LanguageRuleEngine`
(`src/core/LanguageRuleEngine.hpp`) and one `registerEngine()` call. Nothing in
the tray, the settings window or the persistence layer needs to know about it:
they all work from the engine descriptor and its string id.

---

## Troubleshooting

**Keyboard hook failed to start on Windows.** Check capture status in
Diagnostics. Quit duplicate instances, confirm the complete package is
extracted and retry as a standard user. A startup failure alone does not
identify a conflicting program. Keep Windows protections enabled.

**Nothing happens on macOS even though Accessibility is on.** Either you
rebuilt the app after granting it (see the rebuild trap above) or the focused
field has Secure Event Input on.

**Nothing happens on Linux.** On Wayland, use the native Fcitx 5 adapter and
check that Fcitx is running with **schnellerTyp-e** selected. The legacy hook
does not support native Wayland clients. On X11, if the hook failed, check for
the X server's `XRecord` extension (`xdpyinfo | grep RECORD`).

**Characters come out in the wrong case or the wrong letter** on a non-US
physical keyboard: add a layout override, as above.

**`ss` keeps turning into `ß` in words where it should not.** Add the word to
`german-exceptions.txt` under `ss:`, or turn the rule off. The list ships with
the common cases but no list is complete.

**It missed or repeated a keystroke.** Use the Typing laboratory to check the
mode with synthetic text. Windows delivery testing uses the dedicated hook
probe on a private scratch window. On Linux, use the private desktop
verification harness with `--trace-input`. The app does not trace your keys
or replacement text.
