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

## Draft 10 source audit at 0948a43

Reviewed against [the design contract](../DESIGN.md) and the
[Debian evidence](../VERIFICATION.md#disposable-debian-desktop-from-ead0d6e).
No open non-PR issue appeared in the repository issue listing at review.
Priority describes the impact of a failure. Coverage is scoped to the
test surface in each row.

| Gate | Exercised in isolation | Remaining acceptance |
| --- | --- | --- |
| R01 P0 delivery | Private GTK on both pins preserved the destination through disconnect and appended after returning. One interrupted press lost and release canceled. | Installed ordering remains a release blocker. Require ordered delivery and a defined transport failure outcome before an Omarchy trial. |
| R01 P1 lifecycle | src/main.cpp claims a lock and local endpoint. tests/qt_smoke.cpp launches the second process on a temporary key, checks reveal, invalid profile recovery, retry after failed save and close or Quit. Linux Xt teardown requires a display even with capture stopped. | Check normal Windows startup, simultaneous launch and clean exit from an extracted portable ZIP. Verify hashes and clean-machine dependencies. |
| R04 P1 status | Main.qml and TrayController label the default separately. Active badge requires enabled and running. Detached menus and simulated status exercise pause, retry, grouped modes and checked actions without starting capture. | Verify actual notification area, shell restart, hardware shortcuts and service transition timing on Windows. A checked default cannot verify the effective mode in another app. |
| R07 P0 targeting | AppController validates executable names and case-equivalent duplicates. Settings stages changes and retries only edited keys. Native settings and composition tests exercise exact overrides, literal bypass, other applications and invalid maps. Live private controller confirms writes and source changes. | Verify Windows focus changes and guarded fields only in the approved dummy editor. Verify actual Fcitx application IDs and default fallback on the ThinkPad and TryOmarchy. |
| R13 P2 presentation | Qt Quick tested 640×560 through 1024×768 with rendered frames, keyboard navigation, focus scrolling, palette contrast, large text and error states. Widgets checked Tab and a 256-character rule description. | Check Windows screen reader announcements, physical monitor transitions, native high contrast and tray legibility. Check actual Omarchy fonts and compositor scaling. |

For a no-hook replay use the isolated environment described in verification.
Run `ctest --test-dir build-app --output-on-failure` and
`ctest --test-dir build-native --output-on-failure`. In a disposable
native job run `python3 tools/verify-linux-desktop.py --build-dir build-native --clients gtk-wayland --verify-settings`.
Follow [the GTK procedure](GTK-DISPATCH.md) for disconnect-only verification.
Keep strict R11, installed delivery, package and physical gates independent.
No release certification follows from smoke tests.

### R06/R07/R13 draft lifetime

Stage a literal word and start another entry. Switch preference sections,
navigate away and reopen settings. Both edits should survive. Repeat with
an executable on Windows. Opening a different rule must preserve unfinished
input. Closing to a tray should hide without prompting. With no tray, close
or choose Quit from the footer. With a tray, try Quit while hidden. Cancel
or Escape should retain edits. Discard and quit should exit without saving
the drafts. Clean Quit should exit directly. On native Fcitx settings, edit
a saved ID and close before leaving the cell. Cancel must preserve the edit
and leave the controller value untouched. Session shutdown is excluded
from these ordinary exit prompts. Physical OS shutdown remains untested.
