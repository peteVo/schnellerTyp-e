# Unified v0.5.0 integration candidate

## Source inventory

- master 76176b6: preserve corrective ignore rules and original handoff.
- Linux 526b6db: preserve bilingual Automatic, Fcitx integration and probes.
- Windows ac32c73: preserve held-modifier injection fixes and portable packaging.
- Terminal UI 644e6fa: restore QML theme, Vietnamese-first selection, vowel fixes and regression suites.
- Older stacked branches are ancestors of the OS lines, so no separate duplicate merges.
- The referenced 733fc63 handoff commit is not available on GitHub. User chose the Linux implementation as the foundation.

## Required validation before master merge

- All GitHub Actions jobs on the integrated commit (Windows/Linux/macOS core, Linux addon/desktop, macOS adapter).
- Native ThinkPad Omarchy: build with Werror and test all enabled CTest suites; execute private GTK Wayland, Qt Wayland, Qt XWayland, Chromium XWayland matrix. Check both Automatic modes, Escape, undo/override, learning and app preferences. Native Chromium Wayland remains experimental.
- Native Windows: full Qt/MinGW build, hook scratch probes, both Automatic modes, portable startup and visual UI review at 820x740 and 640x560.
- Secondary TryOmarchy: independent Fcitx/Hyprland verification. Preserve actual user settings and existing service. No real passwords or documents used.
- Compare published release tags and candidate artifacts. Do not publish or merge until owner review and validation.

## Omarchy workflow

From a clean checkout of this integration branch:
```sh
cmake -S . -B build-native -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_FCITX5=ON -DSCHNELLERTYPE_WERROR=ON -DSCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES=ON -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
python tools/verify-linux-desktop.py --build-dir build-native --clients gtk-wayland qt-wayland qt-xwayland chromium-xwayland
```
Do not install or restart the user's input service until the candidate passes the isolated tests and installation is requested.

Windows scratch probes support the default Automatic Telex mode, `--vni`, `--vi` (manual Vietnamese), `--vi-en` and `--vi-en-vni`. The bilingual probes explicitly check that German conversion is disabled while Vietnamese priority and per-word commands remain available. These probes are opt-in and require a focused scratch window on native Windows.
