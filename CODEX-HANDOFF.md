# Codex CLI Handoff

> Historical handoff from November 7, 2026. For the unified 0.5.0 candidate, use [AGENTS.md](AGENTS.md) and [docs/UNIFIED-INTEGRATION.md](docs/UNIFIED-INTEGRATION.md). The OS-specific branch instructions below are historical, not the current development workflow.

**Date:** 2026-11-07  
**Repository:** https://github.com/peteVo/schnellerTyp-e

## Latest status (2026-11-07)

This section supersedes the older Git snapshot and verification notes below.
Root `master` is `7d75be3`, docs-only OS download/channel guidance. GitHub
branches `codex/windows` (`ac32c73b462be6b3d132c857f52f0c5ccbb48d85`) and
`codex/linux` (`bc9af9078e62997eb16f5148536140fde0451eed`) share a core-fix
ancestor. The Windows worktree at
`E:/Projects/schnellerTyp-e/.worktrees/windows-remote-validation` is clean on
`codex/windows`.

Windows `windows-v0.4.0` is published at
https://github.com/peteVo/schnellerTyp-e/releases/tag/windows-v0.4.0. Five
CTest suites and 77 real generated-hook checks passed; all five GitHub jobs
passed on both OS branches. The ZIP checksum is
`7bb3f66c9aa9112fcd62e86734fb0263f786c0d25d1b6440f27153754402b371`.
Windows validation is documented in `docs/WINDOWS-VALIDATION-0.4.0.md`.
Linux `v0.2.2` remains the Omarchy release with unchanged assets; future Linux
tags use `linux-vX.Y.Z`. No Linux 0.4.0 binary was made and no application code
was merged to master. Terminal-UI branch `644e6fa` and the legacy-file stash remain
unchanged.

## Current scope

This is a handoff of prior work and observations, not an active bug report or a request to merge branches. The user prioritizes Windows, then Omarchy 4 with Hyprland/Wayland, with macOS later. Use plain language, avoid unnecessary confirmation requests, and prefer simple, native solutions. For small tasks use Luna when available. For UI work, use native Qt/QML and the Impeccable/Ponytail guidance; avoid dependencies for changes that need only a few lines.

## Git state last verified

- `master` at `371b7ca` (`v0.2.2`), the repository root.
- Linked worktree `E:/Projects/schnellerTyp-e/.worktrees/windows-auto-typing`, branch `codex/terminal-ui`, commit `644e6facd5162367ac1d7b5e22488805b8b0c40a` (`v0.3.1`), clean.
- Old branch `codex/windows-auto-typing` at `1d1b34e` (`v0.2.1`) was integrated through PR #1 / merge `e063f91`.
- Root has untracked `.worktrees/` and `schnellerTyp-e/` legacy build directories. Do not delete them.
- `stash@{0}` (`codex-preserve-legacy-visual-studio-before-pull-2026-11-04`) preserves changes to seven legacy Visual Studio files from when root was at `272bb59`. `master` removed that legacy project, so these changes were intentionally not reapplied. Never hard-reset, clean, or pop this stash blindly.
- Remote was last fetched Nov 4. `origin/codex/omarchy-production-gates` at `38b24bf` adds commits `8f38ae7`, `4a8796f`, `38b24bf` from `371b7ca`.
- PR #2 (https://github.com/peteVo/schnellerTyp-e/pull/2) was last observed unmerged. Fetch and inspect current state before making claims about it.

The Linux `master` build was based on old baseline `e063f91`; it does not include terminal UI commit `644e6fac` or Vietnamese-priority work. These branches split; neither is a revert of the other. Version numbers conflict (`v0.2.2` vs `v0.3.1`). If integration is requested, reconcile deliberately, preserve Vietnamese-priority tests/UI and Linux fixes, and do not blindly choose ours/theirs.

## Product and implementation notes

Shared engines are C++20 German, Vietnamese, and Auto. Windows uses a native global hook with tagged injected input. Linux uses Fcitx5 preedit and a shared composition session. macOS InputMethodKit support is unverified on a desktop.

The `644e6fac` Vietnamese policy prioritizes attested valid Vietnamese before English, without a frequency floor or English-context veto; established German context is retained. Unlisted valid Vietnamese syllables may also compose when the raw keys have no known English/German match. Escape, personal literals, and explicit-modifier undo remain protected. Examples include `heens` → `hến`, `nuawx` → `nữa`, `ww` → `w`, `thuowr` → `thuở`, `huow` → `huơ`, `huowu` → `hươu`; `teen` → `tên` and `queen` → `quên` are intentional English changes; `New York` remains unchanged. This is not a guarantee of flawless intent detection.

Read `PLATFORMS.md`, `BUILD.md`, `VERIFICATION.md`, `README.md`, `DESIGN.md`, and `CMakeLists.txt`. Shared typing code is in `src/core/auto/AutoRuleEngine.cpp` and `src/core/vietnamese/VietnameseRuleEngine.cpp`. The priority corpus `tests/vietnamese_priority_tests.cpp` exists on the UI branch. Linux work is in `src/platform/fcitx5/`, `packaging/linux/fcitx5/`, `tools/verify-linux-desktop.py`, and `tools/verify-omarchy-installed.py`; those probe tools are on the Linux/master track. The production branch adds `docs/PRODUCTION-READINESS.md`.

## Verification reported previously

These are historical reports, not reruns on Nov 7:

- `v0.3.1`: all six CTest tests passed; 4,063 accented canonical lexicon syllables and 32,504 Telex/VNI checks; fresh/Hello live checks and Space; 30,000 English Escape/literal protections; 82 real Windows checks (51 Auto Telex, 16 Auto VNI, 15 manual), including 20-line/0-ms stress. The Vietnamese typo `đuợc` was excluded.
- GitHub Windows, Ubuntu, and Mac core/Fcitx/IMK build checks passed Oct 31; these do not establish full app compatibility.
- `master` `v0.2.2` added native Fcitx settings for built-in Telex/VNI and German rules, literal handling, duplicate focus-commit fix, cursor offset correction, commit-before-clear, and client-disable/password/sensitive-field bypass. Packaging guides are in the repo.
- Omarchy production-gates report (Nov 3): native Chromium Wayland intermittently dropped input during password-field transitions at **5 milliseconds per character**, even with plain Fcitx (one failure in 100 transitions in each comparison). Recommended workaround was XWayland Chromium: `--ozone-platform=x11 --gtk-version=4`, with `QT_IM_MODULE=fcitx GTK_IM_MODULE=fcitx`; do not combine with `--enable-wayland-ime`. Native GTK text-input-v3 was experimental. Qt and Chromium XWayland physical-keyboard checks passed. Logout/reboot and long-session checks remained pending.

## Build and artifact details

Windows tools previously used: CMake `C:/Qt/Tools/CMake_64/bin/cmake.exe`; Qt `C:/Qt/6.11.2/mingw_64`; compiler `C:/Qt/Tools/mingw1310_64/bin`; Ninja `C:/Qt/Tools/Ninja`. An existing `build/app-mingw` is in the linked worktree. MSVC had a prior PDB mismatch; portable MinGW was used instead.

Native Linux configuration, when setup/development is requested:

```sh
cmake -S . -B build-native -DSCHNELLERTYPE_BUILD_APP=OFF \
  -DSCHNELLERTYPE_BUILD_FCITX5=ON -DSCHNELLERTYPE_WERROR=ON \
  -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
```

Install only when requested, using the documented package/install workflow and the existing Omarchy Fcitx service. Avoid a second autostart or global hook. An optional desktop settings panel must use `--no-hook` with Fcitx.

Portable Windows `v0.3.1` archive: `E:/Projects/schnellerTyp-e/.worktrees/windows-auto-typing/dist/vietnamese-priority/schnellerTyp-e-0.3.1-windows-x64-mingw.zip`  
SHA-256: `64861E537B7BB34010640D8D042CA3FF21442FC4D3CCF0A1D942DBD73279A5B5`

Last GUI observation (Oct 31): packaged `v0.3.1` showed Auto on after a French profile was found. Do not assume the app is still running or that those settings remain current.
