# Historical setup — OpenCode + RWTHgpt Astra

**Superseded on December 14, 2026.** The current campaign uses native local Codex, see [CODEX-WINDOWS.md](CODEX-WINDOWS.md), AGENTS.md and GOAL.md. The following is retained only as historical reference; do not use its provider/model/launch policy for current development.

# Windows OpenCode + RWTHgpt Astra — single-agent campaign

The owner already configured RWTHgpt Astra and reports ten messages daily. Use that exact existing provider/model; no subagents, no other AI model, no test API calls, no Codex goal plugin. The whole 18-milestone roadmap still applies. OpenCode is a local client calling the RWTH service, not an offline Astra model.

## Start or resume
Use the existing campaign worktree; see docs/CODEX-WINDOWS.md for checkout and build commands. If not yet created, from the existing repository:
```powershell
git status -sb
git fetch origin
git worktree list
git worktree add -b feat/retro-workstation ..\schnellerTyp-e-retro origin/feat/retro-workstation
Set-Location ..\schnellerTyp-e-retro
```
If already on the campaign branch with no local modifications and no divergent commits, use git pull --ff-only origin feat/retro-workstation; otherwise inspect and preserve local changes first. Do not create duplicate worktrees. If no local repo, clone the branch into a fresh path. Check version without calling model:
```powershell
opencode --version
git status -sb
git log -1 --oneline
opencode
```
Select existing RWTHgpt Astra and normal Build mode. Paste the normal prompt in GOAL.md. Do not enter Codex /goal. Keep existing provider config and permissions.

## Optional local hard deny (no model test needed)
OpenCode V1 and V2 use different permission syntax. Check version and merge only the applicable fragment into the existing local/project configuration without overwriting provider, auth, plugin or approval settings. No project opencode.json is imposed by this repository because installed version and local configuration are unknown.

V1 fragment:
```json
{
  "permission": {
    "task": {
      "*": "deny"
    }
  }
}
```
V2 hard policy fragment (append to existing policies, not replace existing entries):
```json
{
  "policies": [
    { "action": "tool.use", "resource": "subagent:*", "effect": "deny" }
  ]
}
```
Reference: https://opencode.ai/docs/permissions/ and https://opencode.ai/docs/policies/ and https://opencode.ai/docs/migrate-v1 . For V1 ensure existing per-agent rules do not override the deny. Avoid plugins/commands launching AI sessions; no rule edits by the agent. These are configuration-level measures, not proof your local version has loaded them. The repository instructions prohibit AI delegation regardless. Do not waste Astra quota trying to spawn a test agent.

## Continuing after interruptions
A normal prompt can trigger several API requests. Use the same session when possible (installed CLI help or session picker; supported CLI versions accept opencode --continue or opencode -c). Keep one active primary session. Once the service permits requests again, prompt:
"Continue GOAL.md from the latest docs/DEVELOPMENT-LOG.md checkpoint and first incomplete eligible PLANS.md task. One Astra agent only; do not delegate."
OpenCode has no guarantee that one prompt finishes 18 milestones or auto-resumes after quota exhaustion. No retry loop or account/model switching. Frequent commits/checkpoints make progress durable between permitted sessions; compile/test parallelism remains allowed. No paid upgrade, agent plugin or automation required. Do not give the agent blanket access or allow unsafe live typing tests.
