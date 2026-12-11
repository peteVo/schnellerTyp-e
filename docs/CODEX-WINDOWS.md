# Local Codex campaign — Windows PowerShell

This is the active Windows launch guide; docs/CODEX-LOCAL.md remains the earlier Omarchy environment guide (its old branch/goal are historical). Use the existing repository if clean or add a new worktree; do not delete/reset old files. The campaign planning commit starts from PR #8, not master.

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
codex --version
codex login status
Get-Command codex, cmake, ninja, g++, cl, python -ErrorAction SilentlyContinue
Get-ChildItem C:\Qt -ErrorAction SilentlyContinue
```
Previously reported Qt MinGW kit C:/Qt/6.11.2/mingw_64, MinGW C:/Qt/Tools/mingw1310_64/bin, CMake C:/Qt/Tools/CMake_64/bin, Ninja C:/Qt/Tools/Ninja. Treat as clues, not assumptions. Check actual versions, Qt kit architecture and matching libuiohook install. Do not mix MinGW .a/.dll with MSVC .lib/.dll. Use existing tools, consult BUILD.md and current CI workflow for pin and dependency setup; owner installs missing dependencies. Don't install/update system tools or add persistent PATH automatically. Use current Codex install method; if npm-managed and update needed, owner may run npm install -g @openai/codex@latest. If account status stale, exit old sessions and use supported login/daemon commands shown by installed codex --help; do not delete ~/.codex.

## 3. Start native Windows Codex
```powershell
codex --sandbox workspace-write --ask-for-approval on-request
```
Inside Codex use /status to verify correct account, repo directory and AGENTS.md. /model choose strong available coding model with High reasoning (root), smaller available workers if supported. Use native /goal command in GOAL.md; paste its single line into a new root thread. If goals unavailable, inspect CLI help/update and use ordinary goal prompt temporarily. No need to ask for a new prompt at each milestone. Approve only specific needed operations after review, never disable sandbox/approval to force overnight execution. User can authorize normal git push/network commands within intended branch. No merge or release authorization in this guide.

To resume use codex resume with actual session ID and /goal status/resume if supported. Do not run duplicate leads on same checkout. Keep PC awake/connected for long tasks using your normal OS settings (do not have agent change power/registry). On Windows, unsnooze is optional: inspect installed unsnooze --help, unsnooze doctor/status and official docs for native Windows support/wrapper; don't blindly reuse Linux tmux/systemd setup or install unsupported integration. If not supported, rely on native Goal, checkpoint and manual session resume after provider reset. WSL is not a native Windows hook test environment. No limit bypass, account switching to circumvent limits or unexpected paid usage.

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
