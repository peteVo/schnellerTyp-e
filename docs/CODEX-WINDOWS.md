# Native Codex on Windows — active Retro Workstation guide

The owner switched from OpenCode/RWTHgpt to local Codex on December 14, 2026. Preserve the no-subagent rule, all 18 milestones and existing code. OpenCode and the earlier Omarchy Codex guide are historical for this campaign. Local means the client works on the Windows filesystem; the OpenAI model normally still uses the service.

## 1. Recover the existing checkout
The last session worked in E:\Projects\schnellerTyp-e on feat/retro-workstation. It pushed b93af62 and opened draft PR #9. There may be later **uncommitted local theme changes**. Do not clone, reset, clean, switch away from that branch, overwrite dirty files or blindly stash/pop.

```powershell
Set-Location 'E:\Projects\schnellerTyp-e'
git status -sb
git branch --show-current
git worktree list
git diff --stat
git diff --cached --stat
git fetch origin
git log -1 --oneline origin/feat/retro-workstation
```

Use the actual existing campaign directory if it differs. If the branch is feat/retro-workstation and history is not divergent, try `git merge --ff-only origin/feat/retro-workstation`. Git should refuse if updating would overwrite local modifications; do not force it. If Git refuses or history diverges, preserve changes, ask Codex to inspect and reconcile the upstream documentation-only handoff before coding. Inspect any untracked files too. Do not discard the previous session's partial implementation or existing linked worktrees/stashes. Review the diff and retain the saved R00 tests; do not blindly rebuild everything before inspecting existing evidence.

## 2. Verify Codex, account and Git
```powershell
Get-Command codex -All
codex --version
codex login status
gh auth status
```

Use an existing working Codex installation; if npm-managed and missing/outdated, the owner can run `npm install -g @openai/codex@latest` and check path/version again. If more than one executable resolves, inspect which one is launched rather than repeatedly reinstalling. If not signed in, run `codex login` and select the intended ChatGPT account; do not change a working login. Do not paste credentials or modify ~/.codex wholesale. If the model provider/account or stale daemon differs, inspect supported CLI commands in codex --help and resolve with owner; avoid deleting old sessions. GitHub authentication is separate from Codex. The project already has a verified Qt/MinGW toolchain; no reinstall is needed unless diagnostics show a missing dependency.

Native Goals documentation: https://developers.openai.com/cookbook/examples/codex/using_goals_in_codex .

## 3. Start one primary Codex session
From the existing campaign checkout:
```powershell
codex --sandbox workspace-write --ask-for-approval on-request
```

Use /status to confirm the correct directory, AGENTS.md, authenticated OpenAI provider/account and selected model. Select the coding model and High reasoning in /model, using the installed client's actual available options. No subagents. If the installed current CLI supports these settings, the owner may optionally launch with `-c 'agents.enabled=false' -c 'features.multi_agent_v2=false'` to additionally disable delegation tools; verify version/config support before using. The Markdown prohibition applies regardless. Do not change global config or install plugins for this purpose.

Use normal implementation mode (not a plan-only mode), paste the single native /goal line from GOAL.md into Codex. If /goal is unavailable, update supported CLI or paste the same objective without /goal; don't assume an unsupported plugin. When requested, approve specific Git/network/build operations within this repo; do not grant full-system access, change UAC or disable security. Stop the old OpenCode session before launching Codex so both clients do not edit simultaneously.

## 4. Continuation
Check goal with /goal; /goal pause, /goal resume, /goal clear manage lifecycle on supported CLI. If you exit, use `codex resume <actual-session-id>` from the same directory (or the CLI's resume picker); resume paused goal rather than create duplicate work. Git + PLANS.md + DEVELOPMENT-LOG.md are durable. Keep PC awake using owner-controlled settings. When usage quota is exhausted resume after provider allowance returns; native Goals do not bypass quotas. No automated retry loops or unsupported unsnooze setup. If you already use a supported Windows resume tool, verify its documentation separately. Do not leave physical keyboard-hook probes running unattended.

## 5. Build reference
Existing tested environment: Qt 6.11.2 MinGW x64, MinGW GCC 13.1.0, CMake 3.30.5, Ninja 1.12.1, Python 3.11.9, pinned libuiohook 1.2.2 built under ignored build/uiohook-retro-install. Verify current local paths and caches; do not mix MSVC and MinGW. Prior baseline used build-retro-core and build-retro-mingw. Use existing build directories where correct, after checking CMakeCache and ABI. The previous session's PATH selected Qt tools explicitly to avoid Strawberry compiler. Example process-local PATH (adjust actual installed locations):
```powershell
$env:PATH = 'C:\Qt\6.11.2\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;C:\Qt\Tools\CMake_64\bin;' + $env:PATH
cmake --build build-retro-core --parallel 4
ctest --test-dir build-retro-core --output-on-failure
cmake --build build-retro-mingw --parallel 4
ctest --test-dir build-retro-mingw --output-on-failure
```

If configure needed, inspect current source/options first and use separate kit directories; full app uses -DSCHNELLERTYPE_BUILD_APP=ON -DSCHNELLERTYPE_BUILD_INTERACTIVE_TESTS=ON -DSCHNELLERTYPE_WERROR=ON and matching Qt/libuiohook prefix. R00 baseline recorded 16/16 core, 17/17 full app and 19/19 after adding isolated smoke tests. That evidence is not proof of the uncommitted theme build. Run existing isolated test-only --smoke-test with --no-hook --no-tray and temp settings according to source/test flags; never launch global hook on user's active desktop. Live scratch hook tests require owner approval and verified focus. Use actual screenshots from isolated app and inspect visually. Continue R01 Linux regression investigation with CI and R02/R03 design/theme work. See PLANS.md and RETRO-ACCEPTANCE.md for full requirements.

## 6. Packaging and remote
Follow existing tools/package-windows-mingw.ps1 and tools/package-windows.ps1 parameters and RELEASE.md, candidate only, no install/upload. Push reviewed validated milestone commits to feat/retro-workstation, update PR #9 (base feat/omarchy-settings while #8 pending), inspect exact CI results. No master merge or tags/releases without explicit owner approval. Continue all unblocked tasks and record actual evidence.