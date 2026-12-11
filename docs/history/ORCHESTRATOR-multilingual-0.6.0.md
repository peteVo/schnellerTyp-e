# Codex orchestration and recovery

## Execution contract
Root Codex thread is lead/orchestrator; select a strong available coding model with High reasoning via /model. Use built-in subagents if available; otherwise perform tasks sequentially. Limit worker concurrency to 2 or 3 (ThinkPad CPU/RAM and subscription usage). Prefer a smaller capable model or Medium reasoning for bounded tests and reviews when available; the lead retains ownership. Do not hard-code model identifiers that may be unsupported on the account. No recursive delegation or multiple independent leads.

| Role | Scope | Output |
| --- | --- | --- |
| Lead | dependency ordering, shared architecture, integration, git, goal and CI | accepted commits, checkpoints, draft PR |
| French worker | French-only engine/corpus and later French pairwise tests when assigned | disjoint diff or findings, exact commands |
| Spanish worker | Spanish-only engine/corpus and later Spanish pairwise tests when assigned | disjoint diff or findings, exact commands |
| Reviewer/tester | read-only conflict, safety, adapters, fixtures, CI analysis | actionable findings and evidence |

Give each worker the milestone, allowed paths, expected outputs and tests; no independent push, no editing shared registry/config/CMake unless explicitly assigned alone, no new features outside phase. Workers may research/test in parallel; lead integrates serialized shared changes. Do not start Automatic implementation until the standalone gate passes. Assign only disjoint writable paths; if shared mutable state cannot be isolated use read-only review or serial work. Separate temporary builds and use low parallelism.

## Loop
1. Inspect checkpoint and exact local/remote state; reconcile safely.
2. Select earliest incomplete milestone whose dependencies are satisfied; convert its checklist to concrete tasks.
3. Delegate disjoint work only if useful; implement; run targeted tests.
4. Review diffs, run regression gates, diagnose and repair failures. Keep safety assertions intact.
5. Update PLANS.md, log exact tests and next action, stage selectively, commit and push feature branch. Update draft PR. Do not treat commit or progress message as a stop signal.
6. Continue the next eligible milestone. Before completion, independently audit goal, checklist, exact final commit, CI and evidence.
7. For blocked items, record failed commands, attempts, blocker and specific owner action; continue unblocked tasks. Owner-only physical tests remain pending release gates. Stop only when no safe next action exists or goal's automated completion condition is met. Do not claim completion for pending required work.

## Recoveries
- Context compaction/new turns: checkpoint files and Git, not chat memory, are authoritative. Re-read AGENTS.md and GOAL.md before proceeding.
- Rate-limit: use unsnooze only to resume after supported usage reset, not to circumvent limits or create new paid usage. Check status and exact session ID; never launch a duplicate root in the same checkout.
- Approval/credentials/system packages: report smallest manual action; do not change permissions or disable sandbox automatically.
- Dirty tree/conflict: inspect, preserve, do not reset/force-push; only lead resolves and publishes integration.
- CI: read logs, fix real failures, rerun. CI queue delays do not justify inventing results. Finish independent tasks while pending.
- Physical UI: never send keys to user's actual apps or real passwords. Use scratch clients only; package without installing.

Native Goals controls continuation between idle turns; unsnooze addresses a different problem (usage-limit stops). Neither guarantees indefinite execution. Keep the laptop awake and connected; review the process periodically.
