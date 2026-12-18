# Fcitx 5 adapter on Omarchy

The native addon composes English, Vietnamese, German, French and Spanish
text through Fcitx 5.
It needs Fcitx 5 and Qt 6 at runtime; libuiohook, XTest, Qt Quick and the
legacy tray app are not required. The normal settings interface is Fcitx's
configuration tool.

## Build the Arch package

With GCC, CMake, Ninja, Qt 6 Base and Fcitx 5 available, run from the
repository root.

```sh
cd packaging/linux/fcitx5
makepkg --noconfirm --nosign
```

The local working-tree build runs the native test suites before packaging.
On x86_64 the campaign checkout creates
`schnellertype-e-fcitx5-0.7.0-1-x86_64.pkg.tar.zst` for local verification.
Use the matching architecture filename on aarch64.

## Install the package

Download the package and `SHA256SUMS` from the Linux 0.6.1 release, or
use your local build. From the download directory, verify the checksum
before installing.
[Linux 0.6.1 downloads](https://github.com/peteVo/schnellerTyp-e/releases/tag/linux-v0.6.1)

```sh
sha256sum --ignore-missing -c SHA256SUMS
sudo pacman -U ./schnellertype-e-fcitx5-0.6.1-1-x86_64.pkg.tar.zst
```

Use `fcitx5-gtk` and `fcitx5-qt` integration packages for the toolkits you
use. The Fcitx package is the native Wayland input method.

Finish the current word before restarting the existing input-method service:

```sh
systemctl --user restart omarchy-fcitx5.service
schnellertype-setup
```

Open **schnellerTyp-e** from the app launcher or run `schnellertype-setup`.
If needed, click **Add schnellerTyp-e**. Select **schnellerTyp-e** in
**Input source** and click **Switch source**. Select **English (US)** there
to return to ordinary typing. **Typing mode** changes the saved built-in
mode immediately. **Preferences** controls Telex/VNI, German rules,
standalone compose prefixes and literal words. **Automatic**
includes Vietnamese, English and German. **Automatic (Vietnamese + English)**
uses the same Vietnamese input and literal-word settings and keeps spellings
such as `Strasse` unchanged.
The English + German, English + French, English + Spanish and European
Automatic profiles use their named languages.
Select **French** or **Spanish** for standalone accent restoration and
explicit compose. The configuration lists a prefix and restoration switch
for each language. See the [typing guide](../../../docs/TYPING.md).
Fcitx's configured activation shortcut pauses/resumes the source. For the
supported app launch configuration, set `GTK_IM_MODULE=fcitx` in the user
environment (for example `~/.config/environment.d/20-schnellertype.conf`) and
set `--ozone-platform=x11 --gtk-version=4` in `~/.config/chromium-flags.conf`. Do not combine it
with `--enable-wayland-ime`; the native protocol route remains experimental.
Back up existing files, preserve unrelated flags, and start new app processes
to apply the change. The current Omarchy installation was configured this way.
No second Fcitx autostart or global keyboard hook is needed.

The addon settings share `~/.config/schnellerTyp-e/schnellerTyp-e.conf` with the
legacy application. Applying settings commits pending ordinary composition
before replacing the engine and takes effect in existing fields. Sensitive
composition is discarded. Settings are also read on activation. Custom JSON
profiles and the legacy app's mode-cycling shortcut are not native-addon
features. The native addon offers the stable Automatic profiles and standalone
German, Vietnamese, French and Spanish.

## Native controls and setup

With schnellerTyp-e selected, open the Fcitx status menu. It shows the active
mode, **Paused**, **Literal for this application**, or a sensitive-field or
unsupported-profile message. **Enable typing assistance** changes the saved
global preference; Fcitx's activation shortcut also pauses the input source.
The app's header shows the source from the most recent Fcitx text field.

In any Automatic mode, while the current word is still underlined, press
**Ctrl+Alt+L** or choose **Keep current word literal**. The raw spelling is
committed once and added to Automatic's personal literal words. This action
only learns the active word made of letters, never previous text, clipboard
contents, punctuation, or a password/sensitive field. It is unavailable after
the word has been committed.
Use **LiteralWords** in native settings to edit or remove learned spellings.

### Correct an unfinished word

Automatic mode converts as you type. Weak short English dictionary matches
such as `nos` and `af` can become `nó` and `à`, including after English text.
Common English words and longer English dictionary matches retain their
existing protection. A rare short abbreviation may therefore convert; press
Escape to restore its literal spelling for this occurrence.

- **Ctrl+Alt+V** or **Vietnamese for this word** composes the active word directly
  with the configured Telex/VNI method, without frequency, spelling or personal
  literal-list vetoes. The override is available in profiles with Vietnamese
  enabled and ends with the word.
- **Ctrl+Alt+Z** or **Undo current-word edit** reverses the last keystroke,
  conversion or temporary override. The last 128 current-word actions are
  available; committing, switching focus, or entering a sensitive field clears
  them. No history is written to disk.
- Plain **Left/Right/Home/End** move within Automatic's unfinished word.
  **Backspace/Delete** edit at that caret. Edges are clamped to the composition;
  Space, punctuation, Enter and Tab finish it. Other navigation and application
  shortcuts finish the word and pass through to the application.
- Once the word has become Vietnamese, tone changes remain live even if the
  resulting valid spelling is uncommon. For example `nos` → `nó`, then `f` →
  `nò`, then `z` → `no`.

Right Alt/AltGr is excluded from the composition shortcuts. Ordinary Ctrl+Z
continues to belong to the application. Learning a raw literal spelling is
available for unedited letter-only words; after a caret edit or deletion, undo
can restore the original raw word and its learning eligibility.

For app preferences, read **Client ID for app preferences** in the native
status action's details, then enter exact pairs in **App preferences** in the
Fcitx configuration dialog. For example:

```text
org.example.Editor=literal; example-chat=vi; example-mail=auto
```

The dedicated **Applications** page edits the same rules as a table.
To reuse the last eligible Fcitx client ID, focus a text field in that app
before opening schnellerTyp-e and choose **Use previous app**.

In the 0.7.0 candidate, keep at most 128 rules and 256 UTF-16 units per ID.
The formatted list, including separators and mode IDs, must fit in 64 KiB
of UTF-8. IDs cannot contain whitespace, control characters, `=` or `;`.
If the saved rules cannot be displayed safely, the editor prevents writes.
Back up the private settings and restore a known-good configuration before
choosing **Reload rules**. Changing another preference preserves the rules.

Modes are `auto` (Vietnamese + English + German), `auto-vi-en`
(Vietnamese + English), `auto-de-en`, `auto-fr-en`, `auto-es-en`,
`auto-european`, `de`, `vi`, `fr`, `es` and `literal`.
Matching is exact and case-sensitive. Unlisted apps use the global mode.
A client ID comes from the toolkit, so two
windows that report the same ID share one preference. Empty/unknown IDs cannot
be distinguished reliably. Duplicate IDs or malformed pairs are rejected
without replacing saved preferences. Global pause overrides every app mode.
Custom JSON profiles are preserved in preferences but explicitly unsupported
by the native adapter: input stays literal until a built-in mode is selected
(or an app has a built-in override).

Open **Setup** in the **schnellerTyp-e** app. Select a check to see its recovery instructions.
**Repair setup files** sets the Qt/GTK input modules and Chromium's supported
XWayland flags in your user configuration, preserving unrelated lines and
creating `.bak.<unique-id>` copies first. Review the two changes before
confirming. The tool checks the backup and reads each saved file back. It
refuses managed symlinks and files larger than 1 MiB. If the second write
fails, it attempts to restore the first file and reports any rollback failure.

**Undo repair** can restore the last changed files until you close Settings.
Undo verifies the current files and backups before replacing anything. It
removes files that the repair created. If you edit a file afterwards, compare
it with the adjacent backup before restoring anything manually. The matching
backup suffix identifies files from the same repair. Sign in again and reopen
applications to apply environment changes. Neither action creates a startup
service or restarts your desktop.

**Export diagnostic report** includes app/Qt/OS versions and classified setup
results. It excludes typed text, personal words, app IDs, file paths, raw
environment values, process arguments and logs. Headless export is available:

```sh
schnellertype-setup --json
schnellertype-setup --export ./schnellertype-diagnostics.json
```

## Upgrade, rollback and remove

Rebuild with `makepkg -f`, install the new package with `pacman -U`, then restart
the existing Fcitx service. Pacman owns the addon, descriptors and licenses.
The package does not create startup services or overwrite user preferences.

To roll back, switch to your previous input source and install your previous
package with `sudo pacman -U /path/to/previous.pkg.tar.zst`, then restart Fcitx.
To remove this addon, select another input source, remove schnellerTyp-e from
Fcitx's list, run `sudo pacman -R schnellertype-e-fcitx5`, and restart Fcitx.
User preferences remain available for a later reinstall.

## Repeatable desktop verification

**Open GTK 3 issue.** Under heavy load on Wayland, Ctrl+A or Backspace
can take effect after later text has entered preedit. This can lose or
duplicate text. Confirm selection or deletion before typing a replacement.
The [focused tests](../../../VERIFICATION.md#queued-gtk-shortcut-reproduction)
compare toolkit delivery modes in isolated sessions. Leave the host service
and environment unchanged during verification.

The optional helpers are development tools, not installed by the package:

```sh
omarchy pkg add sway wl-clipboard python-websocket-client chromium gtk3 wayland libxkbcommon
cmake -S . -B build-native -G Ninja -DCMAKE_INSTALL_PREFIX=/usr \
  -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_FCITX5=ON \
  -DSCHNELLERTYPE_WERROR=ON -DSCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES=ON
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
python tools/verify-linux-desktop.py --build-dir build-native
```

Run these commands from the repository root. The harness uses a separate
headless Sway compositor, private D-Bus session, temporary settings, standard
US/German-layout virtual keyboard, virtual pointer and scratch documents. It tests Qt Wayland, GTK
Wayland, Qt XWayland, and Chromium Wayland/XWayland at 20 ms per character. It does not send input to
the active desktop. Logs and observed synthetic text are retained under
`build-native/desktop-verification-*`; failures exit nonzero. See
[VERIFICATION.md](../../../VERIFICATION.md) for actual results and limits.

The expanded matrix covers selection replacement, Unicode paste, subsequent
composition, mouse caret placement with pending preedit, held-key repetition,
Caps Lock and German-layout AltGr. Undo/redo of a selection deletion is checked
in Qt and Chromium;
GTK 3 Entry has no built-in undo stack. The helper and private clipboard are
test tools and are never installed in the package.

Password bypass depends on client reporting. In GTK 3, hiding a `GtkEntry` by
itself can still advertise a free-form field; applications must set the
password/PIN purpose or sensitivity hints. A field that hides text without
reporting sensitivity cannot be identified reliably by this addon. Pause
Fcitx for such applications. The supported Chromium route uses `GTK_IM_MODULE=fcitx` with
`--ozone-platform=x11 --gtk-version=4` on the Wayland desktop. Native Chromium
Wayland reproduced password-input loss even with plain Fcitx and is experimental. The optional `--native-wayland-protocol` test mode
exercises native text-input-v3, which failed rapid typing diagnostics and is
not part of the supported configuration. Application/toolkit versions remain part of the
compatibility contract.

The test-only virtual keyboard protocol XML is vendored from
[swaywm/wlroots](https://github.com/swaywm/wlroots/blob/master/protocol/virtual-keyboard-unstable-v1.xml),
with its MIT license retained in the file. The virtual-pointer XML is from
wlr-protocols (`unstable/wlr-virtual-pointer-unstable-v1.xml`), with its MIT
license retained as well. The adapter follows the
[Fcitx input-method API](https://www.fcitx-im.org/wiki/Develop_an_simple_input_method).

To check the installed package rather than the staged build, add `--installed`
to the desktop harness command. To run a subset, use e.g.
`--clients chromium-wayland chromium-xwayland`.

The separate `python tools/verify-omarchy-installed.py build-native` probe opens
a visible scratch window on the active Hyprland 0.56 Lua desktop. It uses
window-targeted key dispatch, checks focus, and restores Fcitx configuration
afterward. It requires Python GObject bindings and an idle keyboard while the
scratch window is open. Unlike the private desktop matrix, this is an explicit
interactive check; do not run it during normal typing.

[Readiness audit and comparison results](../../../docs/PRODUCTION-READINESS.md)
describe the current support boundary and pending login/reboot checks.

For physical-keyboard verification, `python tools/verify-omarchy-installed.py
build-native --manual` waits for the operator to type the displayed examples
and sends no synthetic events. Add `--browser` to use a fresh Chromium
XWayland scratch profile. Add `--automatic-mode auto-vi-en` or
`--automatic-mode auto` to verify the corresponding Telex sample with the
mode already selected in the addon settings. Both clients restore Fcitx configuration afterward;
coordinate an idle window before running them.

`python tools/verify-arch-lifecycle.py --old OLD.pkg.tar.zst --new NEW.pkg.tar.zst`
tests install, upgrade, reinstall, rollback and removal in a separate pacman
root under the build directory. The tool requests privilege only for those
isolated transactions; it does not change host packages.
