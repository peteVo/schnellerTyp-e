# Campaign acceptance matrix — proposed gates

This is an execution contract, not results. Record exact candidate SHA, platform, toolchain, commands, totals, failures and artifacts in VERIFICATION.md. Do not equate unit suite count to individual cases, or CI compilation to runtime.

| Gate | Required evidence | Failure policy |
| --- | --- | --- |
| History | campaign includes 5a82ea1; no missing original work; clean draft PR | block integration |
| Core | existing suites, legacy policies/corpus, new tests, Release Werror on 3 OS | fix before completion |
| Windows Qt | matching native kit build, all CTest, no-hook UI smoke, real screenshots | fix before completion |
| Windows delivery | scratch probe compile/replay; owner-approved live hook checks for all modes, focus safety | no release if unrun or fail |
| Linux native | 20+ native suites, 14+ real-addon settings interactions, all prior 420 desktop scenarios and rapid dummy 15/15 each | investigate any failure, not retry-to-green |
| Linux physical | actual ThinkPad + independent TryOmarchy, Fcitx source/status, settings, live synthetic fields | owner gate; no runtime certification if unrun |
| macOS | adapter compile and 17+ CTest, registration issue documented; signed portable/runtime when approved hardware/identity | owner gate, no macOS release claim |
| UI accessibility | real Windows and available Linux screenshots, contrast, keyboard interactions, DPI, min size | fix material issues |
| Language | frozen legacy corpus; expanded independent pairwise quality; exact counts and misses | no silent threshold relaxation |
| Performance | matched baseline/current, per-key p95/p99, legacy regression, memory/startup/size | investigate measured regressions |
| Privacy | no network/telemetry, synthetic only, redaction canaries, safe focus/secure limitations | P0 blocker |
| Package | Windows portable ZIP candidate, sha256, clean extracted smoke; Arch candidate if feasible | no release if missing |
| Remote | exact-head all available CI green, milestone commits pushed, correct draft PR | do not mark complete with failing available gate |

## Visual and interaction checklist
At least Windows Light/Dark at 820×740 and 640×560, plus 125/150/200% effective DPI where available; capture actual runtime pages and representative dialog/errors. At 920×720 and larger, raw/result panes balanced; at minimum stack/compact navigation, visible focus, no clipping. Use synthetic isolated settings, no screenshot of real desktop/user documents/passwords; store previews in ignored build folder. Check every page with keyboard only and mouse, screen-reader names/roles via Qt accessibility if available. Normal contrast >=4.5:1, large and meaningful borders/focus >=3:1. Test selected/hover/pressed/disabled/readonly/invalid/busy and focus. Vietnamese tone stacks, French ligatures, Spanish marks and German umlauts display correctly. Verify actual service status (active/paused/error/unavailable) and saved choice; no fake menu/button. Appearance settings persist without changing OS. Real native titlebar/system window behavior. Explicit confirmation for reset/delete/repair. Tray mode and status readable at small sizes, close-to-tray vs Quit works.

## Functional checklist
Every stable mode selectable; custom IDs and hidden experiment preserved; same raw/composed sample through real core and UI; explicit compose and Escape/undo behavior; Telex/VNI and German context untouched; force Vietnamese only where enabled. Literal URLs, code, identifiers, numbers and preaccented Unicode; no cross-field/focus rewrite. Practice cannot be double-transformed; no clipboard read, copy only explicit; no history written. Settings roundtrip, migration, invalid values, duplicate literal, scoped reset, cancel, app override and unsupported fallback, error feedback, actual Fcitx write confirmation. Diagnostics redaction with canaries; setup repair backup/rollback, no automatic service restart. Windows elevated/secure unsupported paths documented, no unsafe injection. Test only scratch with owner-approved focus conditions.

## Expanded quality
Pairwise final independent target per language >=150 positives, >=150 English/technical literals, >=50 ambiguous valid raws, >=30 disabled/recovery; report counts, exact positives, false conversions, preservation, abstention and missed accents separately. >=95% high-confidence exact conversion, >=99% literal preservation, 100% curated safety/recovery/disabled-language. European separate meaningful mixed corpus; five-language experiment stays opt-in and hidden if quality poor; even passing results require owner approval to promote. Preserve fixed historical tests and legacy output checksums unless intentional documented safety correction. Freeze/hash held-out before tuning, use fresh set after tuning to avoid misleading "independent" claims. Avoid copying personal or unlicensed text. No overclaim beyond evaluated samples.

## Windows portable gate
Build exact SHA, matching x64 Qt/hook/ABI, all CTest; use existing script with verified flags. Verify archive contains correct runtime/plugin/QML/licenses, excludes debug/cache/secrets; SHA256SUMS, source/toolchain/test manifest. Extract into new directory (spaces/Unicode), launch with no developer Qt on PATH, no-hook startup and functional preview, settings window open/close. Native clean PC/VM without Qt is separate test when available. Never relabel an old binary. Do not upload candidate or publish release/tag. No auto install/upgrade. Document safe normal-user use, rollback and known hook limits.

## Final handoff
Record baseline and candidate SHA, branch, PR/base, remote status and CI links, exact tests run vs not run, package paths/checksums, screenshots reviewed, known misses and limitations, remaining owner actions. Include physical Windows focus/probe/portable, ThinkPad/TryOmarchy checks and macOS signing/registration. Distinguish implementation complete from release-ready. Retain original branches and historical releases. If a P0 safety/reliability issue persists, block release and identify minimal reproduction; don't hide it behind new design.
