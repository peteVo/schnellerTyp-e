# ThinkPad Omarchy — Codex local autonomous workflow

## One-time environment
Check `codex --version`, `gh auth status`, `node --version`, `npm --version`, `tmux -V`. Use existing tools if present. Install missing prerequisites yourself (not autonomous sudo). Arch is rolling release, avoid partial upgrades. Review transaction:
```sh
sudo pacman -Syu --needed base-devel git github-cli cmake ninja gcc python python-pip qt6-base qt6-declarative fcitx5 gtk3 wayland wayland-protocols libxkbcommon sway xorg-xwayland wl-clipboard python-websocket tmux nodejs npm
```
Check exact dependencies/package names on local system. Use existing browser and Fcitx GTK/Qt frontends; install missing packages after consulting packaging/linux/fcitx5/README.md. Do not change the existing Fcitx service or desktop configuration just for tests. Use Python venv or generator's build/wordfreq-tools target for new data, not global pip.

## Codex and unsnooze
Codex Goals requires CLI >=0.128.0 per https://developers.openai.com/cookbook/examples/codex/using_goals_in_codex . Use existing install method to update; for a user-owned npm prefix on Arch, set once (adapt if already using a node version manager):
```sh
mkdir -p "$HOME/.local/bin"
npm config set prefix "$HOME/.local"
export PATH="$HOME/.local/bin:$PATH"
npm install -g @openai/codex@latest unsnooze
codex --version
unsnooze setup
```
Persist PATH in shell config if needed (bash: export PATH in ~/.bashrc; fish: fish_add_path ~/.local/bin). Open new terminal after setup, check `type -a codex` to avoid stale shims/duplicate installations. Use `codex login` if needed and `gh auth status` / `gh auth login --web` / `gh auth setup-git` for Git if needed. No tokens in files.

unsnooze is third party; requires Node >=20.12, tmux >=3.2 recommended. Read https://unsnooze.dev/docs/ and https://unsnooze.dev/docs/settings/ . In setup select Codex, tmux wrapper and user daemon if desired. Disable features you don't need (other agents, credit priming). Open new shell, then:
```sh
unsnooze config set multiplexer tmux
unsnooze doctor
unsnooze status
```
Launch Codex through the wrapper in a trusted project, not a bypassing absolute binary. unsnooze can detect eligible rate-limit stops and resume after reset; it cannot guarantee recovery from laptop suspend, approvals, a completed/paused goal, authentication or network failure. Review shell/user service changes and privacy; never use it to bypass provider limits. Keep laptop plugged in, lid open and automatic suspend disabled for long runs. Use `unsnooze status` / `unsnooze doctor` to inspect. To detach an actual tmux session use Ctrl-b d; reattach using session name from status or `tmux ls`. Do not launch duplicates.

## First local checkout (no existing work overwritten)
```sh
cd ~/Projects/schnellerTyp-e
git status -sb
git fetch origin
git worktree add -b feat/multilingual-typing ../schnellerTyp-e-multilingual origin/integration/unified
cd ../schnellerTyp-e-multilingual
git status -sb
```
Only use origin/integration/unified while #5 remains draft. If #5 merged, fetch and branch from origin/master instead. If branch/worktree already exists, inspect it and resume rather than creating duplicate; do not delete/reset. This creates a feature worktree for baseline testing without changing your old checkout. No local installation.

## Start the orchestrator
From the new worktree:
```sh
codex --sandbox workspace-write --ask-for-approval on-request
```
Select model/reasoning via /model (strong coding model with High reasoning). Accept workspace trust only after reviewing repository. Keep workspace sandbox; allow specific necessary Git/network operations after reviewing prompt, not blanket unrestricted execution. In Codex paste the one-line /goal command from GOAL.md. Read AGENTS.md and PLANS.md. The root thread is the lead; docs/ORCHESTRATOR.md defines worker roles, checkpoint loop and completion gate. Do not use plan-only mode for execution. /goal shows status; /goal pause and /goal resume control it. If interrupted, use `codex resume <session-id>` with actual ID, then /goal. If unsupported, update CLI; use GOAL.md as ordinary prompt only as fallback. No user approval bypass or promise of indefinite autonomous completion.

## Automated baseline and later validation
```sh
cmake -S . -B build-core -G Ninja -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_WERROR=ON
cmake --build build-core --parallel 2
ctest --test-dir build-core --output-on-failure

cmake -S . -B build-native -G Ninja -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_FCITX5=ON -DSCHNELLERTYPE_WERROR=ON -DSCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES=ON -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-native --parallel 2
ctest --test-dir build-native --output-on-failure
python tools/verify-linux-desktop.py --build-dir build-native --clients gtk-wayland qt-wayland qt-xwayland chromium-xwayland --browser chromium
```
Check tool --help and available browser; use actual binary (chromium/google-chrome etc.). Tests use isolated clients; no installation. Build native package via makepkg without -i after tests. If prior desktop verification requires missing deps or genuine physical input, record exact blocker. The owner will review installation and physical tests separately. GitHub CI does not validate physical keyboard.
