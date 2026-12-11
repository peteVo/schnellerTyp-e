# Windows build reference — Retro Workstation

The active AI launch guide is docs/OPENCODE-WINDOWS.md. The owner now uses OpenCode with RWTHgpt Astra, one agent only. The Codex-specific launch steps below have been retired; this file retains the checkout and build instructions. docs/CODEX-LOCAL.md remains the earlier Omarchy environment guide. For historical context, docs/CODEX-LOCAL.md remains the earlier Omarchy environment guide (its old branch/goal are historical). Use the existing repository if clean or add a new worktree; do not delete/reset old files. The campaign planning commit starts from PR #8, not master.

## 1. Get the branch
From the existing repository (historical location E:\Projects\schnellerTyp-e; verify your actual location):
```powershell
Set-Location 'E:\Projects\schnellerTyp-e'
git status -sb
git remote -v
git worktree list
git fetch origin
git worktree add -b feat/retro-workstation '..\schnellerTyp-e-retro' origin/feat/retro-workstation
Set-Location '..\schnellerTyp-e-retro'
git status -sb
git log -1 --oneline
Get-Item AGENTS.md, PLANS.md, GOAL.md, DESIGN.md
```
If branch or worktree already exists, inspect git branch -vv and git worktree list, resume existing directory; don't create another or force checkout. If existing path is not a repo, use a fresh distinct clone instead:
```powershell
git clone --branch feat/retro-workstation https://github.com/peteVo/schnellerTyp-e.git E:\Projects\schnellerTyp-e-retro
Set-Location E:\Projects\schnellerTyp-e-retro
```
Do not run clone into an existing directory. Check upstream tracking; for worktree created from remote branch, set tracking only if absent: git branch --set-upstream-to=origin/feat/retro-workstation. Keep other worktrees and branches.

## 2. Verify toolchain and authentication
```powershell
git --version
gh auth status
opencode --version
Get-Command opencode, cmake, ninja, g++, cl, python -ErrorAction SilentlyContinue
Get-ChildItem C:\Qt -ErrorAction SilentlyContinue
```
Previously reported Qt MinGW kit C:/Qt/6.11.2/mingw_64, MinGW C:/Qt/Tools/mingw1310_64/bin, CMake C:/Qt/Tools/CMake_64/bin, Ninja C:/Qt/Tools/Ninja. Treat as clues, not assumptions. Check actual versions, Qt kit architecture and matching libuiohook install. Do not mix MinGW .a/.dll with MSVC .lib/.dll. Use existing tools, consult BUILD.md and current CI workflow for pin and dependency setup; owner installs missing dependencies. Don't install/update system tools or add persistent PATH automatically. Keep the existing OpenCode installation and provider configuration. Do not expose keys or modify credentials. See active OpenCode guide.

## 3. Start OpenCode

Use docs/OPENCODE-WINDOWS.md. No Codex native /goal or subagents for this campaign. Use existing RWTHgpt Astra provider and the normal prompt in GOAL.md. Keep the existing approval settings and no AI delegation. Resume only after quota permits.

## 4. Core and full app build
Core (from suitable compiler shell; choose explicit kit if needed):
```powershell
cmake -S . -B build-core-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_WERROR=ON
cmake --build build-core-win --parallel 4
ctest --test-dir build-core-win --output-on-failure
```
Full native MinGW example, replace paths with verified actual installed Qt and matching uiohook prefix. Use separate build dir from core or MSVC. Set process-local PATH to matching compiler and Ninja, not system PATH.
```powershell
$qt = 'C:/Qt/6.11.2/mingw_64'
$hook = '<actual matching MinGW libuiohook prefix>'
cmake -S . -B build-retro-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$qt" "-DUIOHOOK_ROOT=$hook" -DSCHNELLERTYPE_BUILD_APP=ON -DSCHNELLERTYPE_BUILD_INTERACTIVE_TESTS=ON -DSCHNELLERTYPE_WERROR=ON
cmake --build build-retro-mingw --parallel 4
ctest --test-dir build-retro-mingw --output-on-failure
```
For MSVC use Developer PowerShell x64, matching MSVC Qt/uiohook and separate build directory, follow current workflow and BUILD.md. Do not use cmd caret (^) continuation in PowerShell; use single lines or backticks without trailing whitespace. Verify exact app/probe path and --no-hook/--no-tray flags in source/help. UI smoke must disable capture/tray and use isolated config, never type into the user's real desktop. Interactive hook probes only with owner approval and verified dedicated scratch focus; build/replay otherwise. See PLANS R09 and PLATFORMS.

## 5. Packaging and cross-platform
Inspect tools/package-windows-mingw.ps1 and tools/package-windows.ps1 parameters and current release instructions before running. Build local ZIP from exact candidate, no upload/install. Check output with Get-FileHash -Algorithm SHA256 and extract to a fresh temp directory; smoke with no developer Qt PATH and capture disabled. Test a clean machine separately. Use GitHub Actions for Linux native/macOS compile and desktop harness; no WSL claim of actual Hyprland validation. Owner handles native Linux and macOS physical tests. Update plan/log and remote branch every milestone; do not tag/publish/merge.
