# Persistent Codex objective

Use the following as a single native Codex /goal command (requires a CLI with Goals). This file defines the objective; simply committing it does not activate a Goal in a local Codex thread.

```text
/goal Execute PLANS.md M00-M10 in order under AGENTS.md and docs/ORCHESTRATOR.md: deliver tested standalone French and Spanish typing FIRST (M04 gate), then all three English+German/French/Spanish Automatic modes and evaluate combined modes, preserve legacy behavior, fix regressions, push milestone commits and a draft PR with actual test evidence. Persist checkpoints in docs/DEVELOPMENT-LOG.md and continue the first incomplete unblocked task after every turn, failure or resume. Complete only after auditing every milestone and passing all available automated gates; explicitly list owner-only hardware/release gates. Never merge master, publish releases, install system packages, bypass approval or discard work. If all remaining work is genuinely blocked, record exact evidence and the smallest owner action; do not mark blocked work complete.
```

The root agent is the orchestrator. It owns this objective, integration branch, milestone ordering, regression policy and completion audit. Subagents do not independently decide that the goal is complete. A passing build or completing one milestone is not completion. Do not repeat work just to consume budget. If an experimental combined profile fails its quality gate, document the evidence and keep it experimental/hidden; pairwise profiles remain required.

Resume the same thread by exact session ID (codex resume ID). Use /goal to inspect, /goal resume if paused. If a new thread is genuinely needed, read AGENTS.md and the log and reapply the same objective. Goals persist in thread state, not globally in the repo. Budget, interruptions, system failures or approvals may still stop work.
