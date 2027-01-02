# schnellerTyp-e 0.7.0 campaign candidate

- The Windows workbench includes Typing, Languages, Preferences, Applications,
  Diagnostics and About. Try a mode independently in the offline typing
  laboratory. Light, dark and system colors use shared appearance settings.
- Optional Windows per-application rules match a manually entered executable
  basename. Queued edits require the same focused window and control. Native
  password-style controls and higher-integrity targets are bypassed. See the
  compatibility limits for browser and other toolkit fields.
- The native Linux Fcitx settings surface retains its source, setup and
  per-application controls. The experimental five-language profile stays hidden.

This is the proposed version for local verification. See [verification](VERIFICATION.md)
and the [Windows upgrade and rollback steps](RELEASE.md#upgrade-from-windows-040).

### Release blockers

- Asynchronous GTK 3 input on Wayland can apply a shortcut after replacement
  text has started. Private tests lost the start of an email address and
  duplicated words. Wait for selection or deletion to finish before typing.
  Check the text before committing any important change.
- German, French, Spanish and European Automatic profiles miss the
  independent 95% conversion target. Spanish also changed one French word.
  Escape restores the current word before commit. Choose a literal rule for
  an application where changes would be risky.
- Windows live scratch, taskbar, assistive technology and clean-machine
  testing, two physical Linux sessions and macOS registration remain open.

## Published Linux 0.6.1

The Arch and Omarchy package now opens a dedicated **schnellerTyp-e** app
from the application launcher.

- Switch between English (US) and schnellerTyp-e, pause assistance, and
  pick an Automatic or standalone language from one window.
- Try a mode with a sample or your own raw keystrokes in Practice.
- Set language options, personal literal words and per-app typing modes.
- Check Fcitx setup, repair supported integration files and export a
  diagnostic report with versions and check results.

Download the x86_64 package and checksum from this release. After upgrading,
restart the existing Fcitx service and open **schnellerTyp-e** from the
launcher. [Setup and rollback](packaging/linux/fcitx5/README.md)

## Previous Linux release 0.6.0

- Standalone French and Spanish provide offline accent restoration and
  explicit compose for letters, French ligatures and Spanish inverted marks.
- Automatic English + German, English + French, English + Spanish and
  European are selectable in Qt and native Fcitx settings. The original
  Vietnamese-first modes retain their saved IDs and typing behavior.
- European arbitration considers only enabled languages and protects literal
  and technical input. Escape and current-word undo remain available.
- The five-language experiment requires explicit opt-in. It missed its
  accuracy targets, including literal preservation in ordinary English.

## Install on Arch / Omarchy x86_64

Download `schnellertype-e-fcitx5-0.6.0-1-x86_64.pkg.tar.zst` and
`SHA256SUMS`. The debug package is optional.

```sh
sha256sum --ignore-missing -c SHA256SUMS
sudo pacman -U ./schnellertype-e-fcitx5-0.6.0-1-x86_64.pkg.tar.zst
```

Select **schnellerTyp-e** in Fcitx and choose a typing mode. The verified
Chromium path uses XWayland and the Fcitx GTK module. The native Wayland
route remains experimental.

## Verification

The pairwise profiles met their fixed corpus gates. Version 0.6.0 passed
all 420 isolated desktop checks and all six hosted jobs. Physical Omarchy
and TryOmarchy checks remain pending. The 0.6.0 download is the Linux Fcitx
package. Windows and macOS have separate platform acceptance gates.

[Fcitx setup and rollback](packaging/linux/fcitx5/README.md),
[typing guide](docs/TYPING.md), [platform gates](PLATFORMS.md),
[verification record](VERIFICATION.md)

## Previous Linux release 0.4.0

This Linux release updates the Fcitx 5 typing assistant for mixing English,
Vietnamese and German within one word stream. It runs locally and keeps the
existing physical keyboard layout independent from text conversion.

### Changes

- Automatic mode can correct live Vietnamese tones, edit unfinished words at
  the caret, and restore the last 128 current-word edits with **Ctrl+Alt+Z**.
- **Ctrl+Alt+V** temporarily composes the current word as Vietnamese, including
  when spelling or personal literal rules would otherwise keep it unchanged.
- **Ctrl+Alt+L** commits the unfinished word literally and remembers that
  spelling. Learned words can be reviewed in Fcitx settings.
- Fcitx provides native mode controls, Telex/VNI and German options, exact
  application-specific mode preferences, and the Status & Setup diagnostics
  tool.
- The package uses the native Fcitx adapter and does not install the legacy
  keyboard hook or a second startup service.

### Install on Omarchy / Arch x86_64

Download `schnellertype-e-fcitx5-0.4.0-1-x86_64.pkg.tar.zst` and `SHA256SUMS`.
The debug-symbol package is optional.

```sh
sha256sum --ignore-missing -c SHA256SUMS
sudo pacman -U ./schnellertype-e-fcitx5-0.4.0-1-x86_64.pkg.tar.zst
```

Install `fcitx5-gtk` and `fcitx5-qt` for the toolkits you use. Add
**schnellerTyp-e** in `fcitx5-configtool`, select Automatic, and keep your
English (US) physical layout. For Chromium use the Fcitx GTK module with
`--ozone-platform=x11 --gtk-version=4`; do not combine it with
`--enable-wayland-ime`. See the [Omarchy setup and rollback guide](packaging/linux/fcitx5/README.md).

### Verification and limits

- All seven native CTest suites passed with compiler warnings treated as
  errors.
- The installed package passed 140 checks at 20 ms per generated character
  across GTK Wayland, Qt Wayland, Qt XWayland and Chromium XWayland.
- Physical-keyboard checks passed in the actual Hyprland session using Qt
  Wayland and Chromium XWayland, including mixed-language text, field changes
  and literal input in a synthetic password field. The post-login service,
  input environment, Chromium flags and English (US) keyboard layout persisted.
- A separate Chromium native Wayland run dropped a character in the synthetic
  password sample (`hoom nuawx` appeared as `hom nuawx`). That route remains
  experimental; Chromium XWayland is the supported path.
- Automatic interpretation uses offline frequency data and context. Ambiguous
  short words can still need Escape or a personal literal entry. Password
  bypass depends on the application reporting sensitive fields correctly.

The package is Linux x86_64. The Windows `windows-v0.4.0` release is a separate
build and does not establish Linux compatibility.
