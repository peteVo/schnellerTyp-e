# Development checkpoint log

## 2026-11-28 — handoff from GitHub consolidation
- Baseline integration/unified c7907cc8a23bd70df501433a9a9352e8073dd358 before these planning documents. PR #5 draft; master 76176b6 unchanged. All original branch history preserved.
- Verified GitHub Actions push run 46194320528 and PR run 46194325294 both concluded success. Historical code baseline evidence, not proof for future feature changes.
- ThinkPad local validation not started by owner. Native physical Omarchy, TryOmarchy, full Windows Qt/hook/portable and UI validation still outstanding.
- M00 is next. Read AGENTS.md, PLANS.md, GOAL.md, docs/ORCHESTRATOR.md, docs/MULTILINGUAL-SPEC.md and docs/CODEX-LOCAL.md. Fetch latest integration head (includes planning docs), run baseline build/tests, create feature branch as specified. Do not merge or publish.
- Product decisions: individual French and Spanish FIRST; M04 hard gate; then EN+DE, EN+FR, EN+ES; combined European and experimental all-language follow-ups. Preserve VI-first legacy modes. Proposed milestones/quality targets not yet implemented or measured.
- Missing old Windows commit 733fc63 remains unavailable; owner's chosen resolution is to use newer Linux implementation.

## 2026-11-28 22:58 UTC — M00 local baseline verified

- `git fetch origin`, `git status -sb`, `git branch -vv`, `git worktree list` and `git stash list` confirmed one clean worktree and no stashes. The pre-created `feat/multilingual-typing` branch, `origin/integration/unified` and draft PR #5 are all at `e519eca457de25bffe802791c8f7124fff30c930`. PR #5 still targets `master` at `76176b6d429d3d705040bf77efaafb681f7a0732`. No feature draft existed at inspection.
- [PR #5 CI](https://github.com/peteVo/schnellerTyp-e/actions/runs/46195864441) passed on this exact head. The five jobs cover Windows, Ubuntu and macOS core, the Linux addon with desktop probes, and compilation of the macOS adapter. The Linux job log reports 8/8 CTest suites. Its required desktop and rapid password comparison steps passed.
- The `docs/CODEX-LOCAL.md` Werror Release configure, `cmake --build ... --parallel 2` and CTest commands passed 5/5 core and 8/8 native suites on GCC 16.2.1, Qt 6.12.0 and Fcitx 5.1.23. The suites ran 186 engine checks, 183 Automatic corpus cases and 5 options, 126 Vietnamese regression cases, 42 Vietnamese-priority cases across both Automatic modes, 30,000 English audit entries, 17 native settings checks, 14 setup/privacy checks and 89 loaded Fcitx adapter checks. The existing German conversion, sharp S exceptions and bilingual German passthrough were exercised.
- `python tools/verify-linux-desktop.py --build-dir build-native --clients gtk-wayland qt-wayland qt-xwayland chromium-xwayland --browser chromium` initially failed before client execution because the sandbox denied the private D-Bus socket. The approved rerun passed 188/188 with the staged addon at 20 ms per generated character (GTK Wayland 44, Qt Wayland 47, Qt XWayland 47, Chromium XWayland 50). Sway 1.12 and Chromium 158.0.8127.88 Omarchy ran in isolated sessions. The evidence is `build-native/desktop-verification-unhaz45e/{results,context}.json`.
- `libuiohook` 1.2.2 (`23acecfe207f8a8b5161bec97a8a6fd6ad0aea88`) built under `build/deps`, and the full Qt/QML Release Werror build is running in `build-app`. For Phase 1 generation, `uv pip install --target build/wordfreq-tools wordfreq==3.1.1` populated the ignored directory with CPython 3.12 wheels. Use `python3.12 tools/generate-frequency-data.py` on this host, where `python` resolves to CPython 3.14.
- Owner gates include typing on the physical ThinkPad and TryOmarchy, native Windows interactive and portable startup checks, native macOS runtime and release approval. Use the scratch-client commands in `docs/UNIFIED-INTEGRATION.md` and `docs/CODEX-LOCAL.md` for local Linux checks and the Windows probe instructions in `PLATFORMS.md` on Windows.
- Next: publish the baseline checkpoint as a draft on `integration/unified` and start M01 on `feat/multilingual-typing`.

## Entry template (append actual evidence)
- Date/time, milestone, branch and exact commit:
- Changes and decisions:
- Commands and exact results (including failures/skips):
- CI link / PR:
- Pending gates/blockers:
- Next smallest actionable step:
