# Orchestrator contract — Windows-first Retro Workstation

## Roles
One persistent root thread owns goal, schedule, integration and remote PR. Use strongest appropriate available coding model at High reasoning for root, lower-cost capable agents for scoped tasks if available. Maximum three concurrent workers initially; no recursive delegation or two writers to same files/ref. Worker results are reviewed, not trusted blindly. If no subagents available work serially. Avoid hardcoded model aliases that may not be available.

| Role | Allowed lane (examples) | Evidence |
| --- | --- | --- |
| Lead | Shared contracts, CMake, settings migration, conflicts, integration, Git, goal | dependency decisions, commits, exact CI |
| UI implementation | QML components/pages or isolated Widgets view, assigned paths only | real app screenshots, interaction tests, file diff |
| Reliability worker | core/hook isolated bug, corpus/fixtures, or read-only Linux CI diagnosis | reproduction, regression, actual tests |
| Independent reviewer | accessibility, privacy, diff, package or CI review, read-only unless assigned | prioritized findings, exact paths, commands |

Lead assigns specific milestone, bounded path list, expected outcome/tests, no independent push. For multiple writable lanes use separate worktrees only if safe and clean; workers must not share build directories. UI worker must not rewrite engines, engine worker must not overwrite QML/settings. Serialize CMake/registry/controllers/theme schema changes. Start with 4 build threads; inspect RAM/CPU and avoid more concurrent large links. On Ryzen desktop 4–8 may be appropriate after measuring; do not exhaust 32 GB or interfere with owner desktop. Keep compiler/build caches, avoid repeated regeneration. Review user model preference if explicit; otherwise select available models.

## Execution loop
1. Fetch origin, inspect current local/ref status, upstream #8/#7, checkpoint. Resume existing campaign branch, not new fork. Confirm safe sandbox/network operations and actual session.
2. Read AGENTS, PLANS, GOAL, DESIGN, RETRO-ACCEPTANCE. Select earliest eligible task, write brief internal dependency plan, delegate only independent lanes. R01 bug diagnosis and R02 design can run independently; don't start release before gates.
3. Reproduce before fix; implement real functionality, targeted tests and negative cases; verify no hidden OS changes or sensitive input capture. For visual work inspect screenshots from actual executable (no-hook/no-tray, temp settings); for physical hooks stop if focus unsafe, use scratch only with owner-approved conditions.
4. Review diff, run required targeted and broad tests; inspect errors, fix root cause, retry only meaningfully. Capture exact SHA and actual evidence. Never weaken prior regression/safety assertions or rename a failing gate.
5. Update PLANS checkbox and DEVELOPMENT-LOG entry with actual commands/results, blocker class, next action. Stage explicit files, git diff --check, inspect staged diff, commit/push branch. Verify remote head; open/update draft PR against #8 while pending, retarget master only if #8 merged and ancestry verified. Do not close/merge other PRs.
6. Continue earliest ready task immediately after checkpoint, not stop after summary. Keep independent work running when CI queues or owner-only hardware blocks; no duplicate processes. If agent completion occurs at a milestone, root schedules next; if context compacts read log, status, next step. Do not repeatedly start over or rewrite working components.
7. Final review after R17: compare actual branch, PR diff, checklist, all tests and exact-head CI. Independent reviewer checks no fake UI, regression, unsafe hooks, misleading release claims. Repair findings before final. If required available gate fails, not complete. Optional R12 has bounded iteration and documented decision. If all remaining work requires owner, report exact action, not pretend done.

## Recovery
- Context reset: state is Git + log + plan, not chat memory. Read goal, run git status, check latest commit, verify next action. Do not reset dirty work; inspect and preserve.
- Usage-limit: native Goal may pause/stop. Resume supported session after reset using actual session ID; use installed unsnooze only if verified on this Windows environment, not to circumvent limits or create unapproved paid usage. No rapid polling or new accounts to bypass cap.
- CI: read exact job logs; identify flaky transport vs app defect with bounded experiments. Fix reproducible failures, rerun required gates, record remaining issues. Do not approve fork workflow or expose secrets. No automatic merge.
- Hardware/permission: owner approves real hook scratch conditions, system dependency install, package installation, signing, paid services and release. Continue core, UI no-hook, CI, docs while blocked. Never bypass Windows UIPI/secure desktop, Linux service isolation or macOS Gatekeeper.
- Long-running session: use workspace-write and approvals; never blanket unrestricted access. Keep PC awake if user permits, no automatic system setting changes. Goal and checkpoints reduce interruptions but cannot guarantee infinite work.
