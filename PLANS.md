# Execution plan — individual French/Spanish, then multilingual Automatic

Status: standalone French and Spanish integrated. M04 acceptance is in progress. Owner goal: Linux-first development on ThinkPad. The owner explicitly requested individual French and Spanish typing first; new Automatic modes come second. Proposed next development target v0.6.0; no release authorization. Read AGENTS.md, GOAL.md and docs/MULTILINGUAL-SPEC.md. Update checkboxes and docs/DEVELOPMENT-LOG.md as work proceeds.

| ID | Deliverable | Dependencies | State |
| --- | --- | --- | --- |
| M00 | Validate unified v0.5.0 baseline locally | PR #5 | Passed |
| M01 | Standalone accent-entry architecture and rules | M00 | Passed |
| M02 | Individual French typing (fr) | M01 | Passed in shared engine |
| M03 | Individual Spanish typing (es) | M01 | Passed in shared engine |
| M04 | Both individual modes end-to-end and checkpoint | M02–M03 | Integrated, acceptance in progress |
| M05 | Automatic profile/selector refactor | M04 | Blocked until Phase 1 |
| M06 | Automatic English + German | M05 | Pending |
| M07 | Automatic English + French | M05–M06 | Pending |
| M08 | Automatic English + Spanish | M05–M07 | Pending |
| M09 | Combined European and optional experimental all-five modes | M06–M08 | Pending |
| M10 | Quality, integration, CI and release candidate | M09 | Pending |

### M00 — clean baseline
- [x] Fetch and inspect #5, latest SHA/CI and all local changes/branches/worktrees/stashes. Integrated code commit c7907cc passed all CI jobs; rerun against checked out current integration head. Do not merge #5.
- [x] Configure build-core and build-native, build with Werror and run every CTest. Execute isolated desktop matrix using detected Chromium binary; record dependencies and counts. Check historical German regressions and both Vietnamese Automatic modes.
- [x] If actual native UI/physical keyboard/Windows/TryOmarchy gates need owner, log them and give short instructions; proceed on a separate branch after automated baseline is green. Repair reproducible baseline failures first on an isolated feature/fix branch; do not change #5's code unilaterally.
- [x] Start feat/multilingual-typing from current origin/master only if #5 is merged; otherwise base on current origin/integration/unified. Create draft feature PR and record base SHA. No feature changes on #5.

## Phase 1 — standalone typing only

### M01 — explicit accent entry and single-language candidates
- [x] Audit existing German/Vietnamese engines, custom rule sets, Unicode utilities, composition and adapters. Design reusable dependency-free accent transformation primitives with reliable reversible explicit key sequences. Choose and document sensible configurable mappings (prefer a dedicated compose prefix with escaping over stealing apostrophes, OS chords or AltGr); do not change system keyboard layout. See spec for proposed defaults. Preserve typed punctuation and existing Unicode.
- [x] Build a deterministic per-language accent-folded reverse index from licensed/pinned frequency data (do not handwrite a giant table or enumerate combinatorial variants). Extend generator with separate French/Spanish tables, source hashes, notices and deterministic fixture tests. No network at runtime. Single-language restoration compares only candidates of the selected language; keep raw when ambiguous.
- [x] Characterize existing modes before changes. Add tests for cancellation, repeated keys, case, undo, backspace, focus and literal safety. Limit current composition to bounded input, never rewrite committed text. This milestone is not an Automatic profile refactor. Record design trade-offs; commit.

### M02 — individual French
- [x] Implement selectable fr engine under src/core/french (or equivalent shared accent engine), not a mixed-language mode. Support reliable explicit entry of é è ê ë à â ä î ï ô ö ù û ü ÿ ç and œ/æ (including uppercase). Use deterministic mappings, literal escape, already-accented input and ordinary apostrophes/punctuation. Provide easy-to-read mapping guide and practice examples.
- [x] Support high-confidence French-only accent restoration (ca -> ça, etudiant -> étudiant, tres -> très, interessant -> intéressant); investigate wordfreq ligatures/elisions and document limitations. Ambiguous ou/où, a/à, du/dû, sur/sûr remain raw absent strong evidence; explicit accent entry can select either. Never rewrite preceding committed text or insert punctuation unsolicited. No Vietnamese/German/Spanish selection.
- [x] Test explicit inventory, words and sentences, capitalization, punctuation/elision, literal text, undo/backspace, focus reset, long/invalid input and Unicode. Run full legacy regressions; commit/push.

### M03 — individual Spanish
- [x] Implement selectable es engine using shared accent infrastructure, not mixed-language detection. Support explicit á é í ó ú ü ñ, uppercase and explicit ¿ ¡. Provide mappings and examples including mañana, español, también, corazón, días, pingüino.
- [x] Support conservative Spanish-only restoration of high-confidence unaccented words; si/sí, el/él, tu/tú, te/té, mas/más, solo/sólo remain raw absent strong evidence, follow modern orthographic conventions. Handle literal punctuation, ambiguous key sequences, already-accented input and reversible editing. No French/German/Vietnamese transforms.
- [x] Test character inventory, sentences, punctuation, case, technical literals, undo, focus and regressions. Commit/push.

### M04 — standalone modes end-to-end (hard Phase 1 gate)
- [x] Register stable fr and es IDs, display names/badges, preferences, tray cycling, native Fcitx config/status/menu, per-app override validation, QML settings and practice, Windows/macOS adapters; keep existing IDs/default.
- [ ] Verify manual French and Spanish in native Fcitx synthetic clients and isolated desktop matrix, core tests, Unicode cursor behavior, literal escape, modifiers, sensitive bypass, application switches and settings persistence. Extend Windows scratch probes for both modes; compile full Qt/QML app where possible and test CI.
- [ ] Document key maps and manual usage in README/typing guide, update BUILD/PLATFORMS and log results. Commit/push a clearly identified Phase 1 checkpoint; update draft feature PR. Do not publish a release.
- [ ] **Do not begin M05 until both standalone modes are selectable and pass automated acceptance and legacy regression gates.** Missing owner-only physical checks remain explicit release blockers; do not misrepresent them or wait indefinitely when automated gates pass.

## Phase 2 — Automatic modes, only after M04

### M05 — profile/selector refactor
- [ ] Audit AutoRuleEngine, CompositionSession, RuleEngineRegistry, settings, Fcitx actions, QML, Windows hook/probe and macOS adapter; enumerate hard-coded mode IDs and capabilities. Characterize both legacy modes, context, undo, modifier and caret behavior.
- [ ] Replace germanEnabled-only selector with typed profile descriptor/registry (stable ID, label, badge, enabled languages, policy/capabilities). Preserve legacy constructor/migration shim if needed. Separate language candidates from arbitration; bounded raw word/candidate count and deterministic results. Do not activate unselected languages. Keep existing APIs/IDs and settings readable.
- [ ] Reuse Phase 1 French/Spanish candidate infrastructure; separate normalization from output, Unicode NFC/case, finite candidate sets and conservative tie-breaking. Existing core and Fcitx suites must pass unchanged except intentional new profile assertions.

### M06 — Automatic English + German
- [ ] Add stable auto-de-en profile with Vietnamese entirely disabled; retain existing German engine, umlaut, sharp S exceptions and contextual arbitration. No unconditional ss -> ß; preserve common English words, names, compounds and literals.
- [ ] Test moechte -> möchte, Strasse -> Straße, fuer -> für, Wasser/Kuss/Masse unchanged, English coffee/street/address and English gross/fuss context, German/English transitions, case and disabled Vietnamese samples. Verify direct preedit/separator commits. Wire native/UI profile, commit/push.

### M07 — Automatic English + French
- [ ] Reuse French provider and wordfreq data. Add auto-fr-en comparing raw English/French against accent candidates, lightweight bounded prior-word context, no cross-word rewrites. Preserve ambiguous words unless strong evidence. Handle elisions without breaking technical tokens.
- [ ] Test mixed prose, diacritics/case, names, English literals, URLs, ambiguity/abstention, Escape/undo, disabled German/Vietnamese/Spanish; verify native/UI mode and held-out corpus. Commit/push.

### M08 — Automatic English + Spanish
- [ ] Reuse Spanish provider; add auto-es-en with conservative English/Spanish arbitration. Preserve punctuation, unmarked homographs and already-accented words. Evaluate neutral common Spanish; document regional variants.
- [ ] Test bilingual switching, capitalization, technical literals, ambiguity/abstention and disabled other languages. Verify native/UI mode, core and held-out corpus; commit/push.

### M09 — combined profiles (secondary; after pairwise modes)
- [ ] Add auto-european (EN/DE/FR/ES), conservative arbitration across enabled languages. Context decays/resets at boundaries, focus change, shortcuts. Test collisions resume/résumé, cafe/café, solo, die, gross.
- [ ] Evaluate opt-in experimental auto-multilingual (VI/EN/DE/FR/ES), preserving Vietnamese-first policy when VI enabled, German context and literal overrides. Never replace existing auto. If quality inadequate, keep experimental/hidden and document why; do not advertise as stable.
- [ ] Check each profile end-to-end: registry, native settings/Fcitx per-app override, menu/status, QML practice and language-specific options, tray, Windows and macOS adapter. Force-Vietnamese only when VI enabled; undo/literal recovery across Automatic profiles. Validate migration and focus/cursor/sensitive handling. Commit/push.

### M10 — quality and final candidate
- [ ] Run all core/native CTest, generator reproducibility, Python checks, relevant sanitizers, isolated desktop verification, cross-platform Actions on exact candidate. Fix failures and rerun. No green by weakening old gates.
- [ ] Benchmark fixed mixed corpus Release build on ThinkPad; provisional targets p95 <= 2 ms and p99 <= 5 ms/key for bounded ordinary words, <=20% legacy regression vs baseline on same machine. Report measured memory/startup/data sizes and deviations.
- [ ] Independent fixed development and held-out corpora with labeled positive conversions, literal English/code, ambiguous abstentions and explicit recovery. Target >=95% high-confidence positive exact match per new bilingual mode; >=99% literal English/technical tokens preserved and 100% curated sensitive/literal/escape/disabled-language cases. These are engineering goals, not measured claims; keep corpus sizes, numerator/denominator and failures. Do not relax gates to hide failure.
- [ ] Build candidate Arch package without installing; full desktop compile if available; prepare physical ThinkPad, TryOmarchy, Windows native probes/UI/portable startup and macOS runtime handoff. Report unavailable hardware gates honestly.
- [ ] Update version metadata consistently for proposed 0.6.0 candidate, release notes, change log and actual evidence. Final feature draft PR targets master once #5 approved/merged; otherwise stack on integration/unified. No release, tag, branch deletion or master merge. Owner reviews and authorizes separately.

## Checkpoints
At each milestone record actual SHA, command, status, test count, remaining failure, next actionable step and unresolved human gate in docs/DEVELOPMENT-LOG.md. If interrupted, inspect git status and recover from last passing checkpoint; do not restart completed work. If data license/dependency/spec blocked, work on independent milestones and document precise owner action. Commit validated changes, push feature branch, maintain draft PR.

## Decision record
- Individual French and Spanish first; no new Automatic work before M04.
- English+German/French/Spanish pairwise modes second; combined European and opt-in all-five are proposed follow-ups, existing Vietnamese modes stay unchanged.
- Single-language high-confidence restoration plus explicit compose fallback chosen as practical implementation; no cloud inference. European modes conservative when ambiguous.
- Primary dev environment Omarchy. Existing release tags unchanged. User authorized draft PR work, not master merge/release.
