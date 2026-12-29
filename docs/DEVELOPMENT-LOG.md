# Development checkpoint log

## Campaign branch after December 22

### 2026-12-29 — R01, R11 and R15

- Parent `63444752d79518337434f600f1745b10f1487e21`, feat/retro-workstation. Fetched origin, checked draft #9 targeting open #8 and reviewed the separate #10 follow-up without merging. Both backup stashes, unrelated ignore edit and untracked file preserved.
- At 32fce91 and 6344475 each push and PR passed 7/8 jobs. Ubuntu failed with replacement preedit before selection or clear. At 6344475 inspected the [four private traces and installed failures](../VERIFICATION.md#round-thirty-three-results), 60 ordered Qt transitions, 424/424 per Ubuntu run. Updated #9. No change to the installed GTK frontend.
- At 6344475 core 16/16 and both Windows kits 29/29. Each passed 25 repeated synthetic delivery runs, 427 checks per stage and extraction, capture stopped, 18 simulated checks per scale. Verified 78 and 82 PE images, identical 204 PNGs and 54 strict reports. Strict exit 1, 13/54 files passed.
- MinGW ZIP 45,456,543 bytes SHA-256 `eb0a11d4d20afb9ec2791457291c69f972910d1f4aeaab71808fbdd0880646f6`. MSVC ZIP 50,672,674 bytes SHA-256 `b51738a5cb1a4c0f66a54f4ffd7f4f81c8bbdddde835058c602e22a26f750777`.
- Round thirty-four changed AutoRuleEngine and test_core. Four initial conversion failures, two additional separator failures. [Development comparison and limits](../VERIFICATION.md#round-thirty-four-development). MinGW Release Werror 513/513 engine checks, CTest 16/16, Python discovery 40/40. Three benchmark pairs per mode against R00, highest median p99 9.8 µs and the same nine matching checksums. French/English and European remain different from R00.
- Next replay both locked evaluations, check native packages and remote CI. Installed GTK delivery and language quality remain open. No live hooks, physical acceptance, merge or publication.

### 2026-12-29 — R11 round thirty-five and R01 follow-up

- Parent `e00552be1257661e3a969da9e961813ece0d1749`. [Round thirty-four results](../VERIFICATION.md#round-thirty-four-results). Push 7/8 and PR 6/8. Installed GTK lost and duplicated text. Ubuntu push stopped on Qt Wayland exit -6 after pause. Updated draft #9. Stashes and unrelated files unchanged.
- Parent core 16/16, MinGW and MSVC 29/29 each. Per kit 25 repeated queue tests, 427 checks per stage and extraction, 18 simulated checks per scale. Verified 78 and 82 PE images, identical 204 PNGs and all 54 reports. Strict exit 1, 13/54.
- MinGW ZIP 45,459,091 bytes SHA-256 `f7c6303f65c1bbc276ae682186309ba0cb32c68046581b5bca369ef00baf224f`. MSVC ZIP 50,673,910 bytes SHA-256 `cb14d092fdab8e27c8cdc314200716882b4a5e601beee8eacf597049de61ddce`.
- [Round thirty-five](../VERIFICATION.md#round-thirty-five-development) changes AutoRuleEngine and the German context generator. Four initial name failures. Added ten engine checks and a synthetic generator test. Verified both generator modes byte for byte. Release Werror MinGW 523/523, CTest 16/16, Python discovery 41/41. Three R00 benchmark pairs per mode, highest median p99 9.5 µs, nine matching checksums. French/English and European remain different.
- Next replay locked evaluations, check the two Windows packages and hosted jobs, isolate the repeated Qt failure after pause. GTK and quality gates open. No live hooks, physical checks, merge or publication.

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
- Next, publish the baseline checkpoint as a draft on `integration/unified` and start M01 on `feat/multilingual-typing`.

## 2026-11-28 23:01 UTC — M00 draft published

- The full Qt/QML Release Werror build completed with `cmake --build build-app --parallel 2`, and `ctest --test-dir build-app --output-on-failure` passed 6/6. This is compile and core/settings test evidence for the desktop build.
- The first push was rejected with GitHub GH007. The unpublished checkpoint was amended with the verified GitHub noreply address already used by the baseline. `git push --set-upstream origin feat/multilingual-typing` succeeded at checkpoint `890e33257cc66240f61be2fe4ffb3e8321278a26`.
- [Draft PR #6](https://github.com/peteVo/schnellerTyp-e/pull/6) is open at the checkpoint and targets `integration/unified`. Its description includes exact baseline test evidence. M01 now owns the shared standalone accent core.

## 2026-11-28 23:08 UTC — M01 standalone accent core

- Branch `feat/multilingual-typing`, based on M00 checkpoint `890e33257cc66240f61be2fe4ffb3e8321278a26`. The shared accent engine keeps visible pending keys and edits only its current token. Its default prefix is backtick. Tilde is an alternate prefix, doubling either prefix enters it literally, and `g` is the French grave mnemonic. For Spanish ñ with the tilde prefix, use `~nn`. Escape and Ctrl+Alt+Z recover raw keys. Standalone lexical restoration can be disabled while retaining explicit compose.
- A lookup considers one selected dictionary at a time, with a 32-letter folded key limit and a 64-key token edit limit. Restoration requires a Zipf score of at least 3.25 and leads both the raw spelling and runner-up by at least 0.85. Case is reapplied to the attested NFC spelling. Dot and colon stay pending so extending a token into a domain, path or identifier can recover its ASCII spelling. Existing unsupported grapheme sequences and long tokens leave further deletions to the client.
- `python3.12 tools/generate-frequency-data.py --check` verified the exact committed-format bytes for both files. The accent include contains 34,750 French and 33,612 Spanish entries in 2,213,179 bytes, SHA-256 `07c532de0df24c56b051a35f4b6f6e87ef95d8f2de97b97e38ad5eb427251232`. The legacy SHA-256 remains `35c2d9275d0ec549582e9b0911cf11c326e49db3a3f07ebecd998d45f804fa1d`. `python tests/test_generate_frequency_data.py` passed 2/2 with system Python 3.14. The wordfreq license notices record upstream attribution, the pinned source digests and the filtering rules.
- `cmake --build build-core --parallel 2` and `ctest --test-dir build-core --output-on-failure` passed 6/6 suites. `cmake --build build-native --parallel 2` and `ctest --test-dir build-native --output-on-failure` passed 9/9 suites. The new suite ran 30 checks. Review probes drove regression tests for combining marks, AltGr, Shift+Escape, long-token Backspace and punctuation inside identifiers. Clang C++20 syntax checking with Werror passed for the new accent code after generating sized string-view literals.
- Next, register French in M02 and verify its profile, then register Spanish in M03. Native selection and client acceptance are M04. The combined-mode work remains gated there.

## 2026-11-28 23:10 UTC — M02 French shared engine

- Branch `feat/multilingual-typing`, parent `2fec438b944e6934da7091f5e7c045882a3acc5d` (pushed to draft PR #6). Registered standalone `fr` / **French** / **FR** and tested selection by ID. Added the French compose and practice guide in `docs/TYPING.md`.
- French restored the required words in sentences and preserved mixed case, punctuation, existing Unicode and ambiguous plain forms. The closed elision list preserves both ASCII and curly apostrophes. The source data assigns nearly equal scores to `coeur`/`cœur` and `oeuf`/`œuf`, so those pairs stay raw during lexical restoration. Both ligatures and the complete lowercase and uppercase inventory passed explicit compose checks.
- `cmake --build build-core --parallel 2` and `ctest --test-dir build-core --output-on-failure` passed 6/6. `cmake --build build-native --parallel 2` and `ctest --test-dir build-native --output-on-failure` passed 9/9. The accent suite now reports 40 checks and zero failures. All legacy suites passed.
- Next, register standalone Spanish and validate its inventory, words and ambiguity in M03. Native global selection and per-app preferences remain M04 work.

## 2026-11-28 23:12 UTC — M03 Spanish shared engine

- Branch `feat/multilingual-typing`, parent `06ed41937896ebbcc778f4c18648fc980798ac8b` (pushed to draft PR #6). Registered standalone `es` / **Spanish** / **ES** and added the Spanish key map and practice in `docs/TYPING.md`.
- The Spanish-only dictionary restored `días`, `mañana`, `también`, `español`, `corazón` and `pingüino`. Homographs including `mas` and `solo` remained raw. Typed or explicitly composed `¿` and `¡` keep their spelling and allow lexical restoration of the following word. Tests covered uppercase and lowercase compose, unchanged technical tokens and existing Unicode, Ctrl+Alt+Z, Backspace and focus reset.
- `cmake --build build-core --parallel 2` and `ctest --test-dir build-core --output-on-failure` passed 6/6. `cmake --build build-native --parallel 2` and `ctest --test-dir build-native --output-on-failure` passed 9/9. The accent suite reports 51 checks and zero failures. All legacy suites passed.
- Next, wire and validate the native and Qt entry points in M04 before starting new Automatic profiles.

## 2026-11-28 23:21 UTC — M04 standalone integration candidate

- Branch `feat/multilingual-typing`, parent `5d51899dd5311e67d6423b288033f91f48fd0b60`. The M01–M03 push and PR Actions runs passed. The exact PR run IDs are 46200186758, 46200320778 and 46200501176. A prior baseline draft run (46199506756) failed at Chromium startup before any browser assertions. The downloaded browser log reported an X connection error before publishing its DevTools port. PR #5 and baseline push CI passed. The isolated harness now checks process exit during startup, allows a live process up to 30 seconds and records the relevant browser log on failure.
- French and Spanish are selectable in the Qt Typing page, tray, and native Fcitx configuration, including per-app overrides. The shared native loader gives InputMethodKit access to both saved modes. Each mode has independent prefix and accent restoration settings. Documentation and the Fcitx status and undo menu cover both modes.
- `cmake --build build-native --parallel 2` and `ctest --test-dir build-native --output-on-failure` passed 9/9 suites, including 51 shared accent checks, 23 native settings checks and 123 Fcitx adapter checks. New cases cover UTF-8 cursor offsets, sensitive transitions, AltGr and literal addresses. Fcitx key normalization drops Mod5 from printable keys, so the adapter reads AltGr from the raw event.
- `cmake --build build-app --parallel 2` built the full Qt/QML desktop app with Werror and `ctest --test-dir build-app --output-on-failure` passed 7/7. The private offscreen Qt smoke test passed 21 checks for both practice views, preferences, case, tray cycling, custom profiles and the existing Automatic default. The actual app initialized in the isolated session with `--no-hook --no-tray`. Logs are in `build/qt-standalone-smoke/run.nvlpprfr/`.
- The initial private desktop run with `--standalone` passed 300 checks, including 112 standalone checks across four clients. Report directory `build-native/desktop-verification-cqt8dskd`. The follow-up matrix adds actual AltGr address input on each client. The full follow-up matrix and exact-head CI are still due.
- The new `--fr` and `--es` Windows scratch probes each supply 11 cases. All 22 case sequences passed against the shared engine on Linux. The new hosted desktop job is set up to compile the Qt app and scratch probe with MSVC, Qt 6.8.3 and pinned libuiohook 1.2.2. Real hook delivery and portable startup require native Windows. Physical ThinkPad, TryOmarchy and macOS runtime remain owner gates.
- Next, check the follow-up desktop matrix and Actions results on the integration candidate. M05 begins after the M04 acceptance checkpoint.

## 2026-11-28 23:26 UTC — M04 local acceptance verified

- On standalone candidate `a285c5340a1d764d35624dfad7d1245e86d28572`, `python tools/verify-linux-desktop.py --build-dir build-native --standalone --clients gtk-wayland qt-wayland qt-xwayland chromium-xwayland --browser chromium` passed 308/308. The report `build-native/desktop-verification-neixuttf/results.json` records GTK Wayland 74, Qt Wayland 77, Qt XWayland 77 and Chromium XWayland 80. The 120 standalone checks include eight addresses typed using German-layout AltGr. The context report confirms the staged addon and 20 ms toolkit input.
- The exact-source core, native and desktop Werror CTest runs passed 6/6, 9/9 and 7/7 suites respectively. The standalone accent suite also passed with AddressSanitizer and UBSan. The ordinary sandbox run reached LeakSanitizer's process-inspection denial. The approved rerun of `ctest --test-dir build-phase1-sanitized -R '^accent-composition$' --output-on-failure` passed.
- Draft PR [#6](https://github.com/peteVo/schnellerTyp-e/pull/6) includes the Phase 1 results. In [run 46201248913](https://github.com/peteVo/schnellerTyp-e/actions/runs/46201248913), the new Windows desktop job failed before the app build because the pinned libuiohook CMake project failed to find the Windows SDK library `Advapi32` through `find_library`. The hosted build now supplies the SDK import-library name and gives each configure, build and test command its own failure status. The focused Windows job log is retained locally in `build/checkpoints/windows-desktop-141153712258.log`.
- Next, publish the workflow fix and verify the exact new Actions run before opening M05.

## 2026-11-29 03:34 UTC — M04 hosted Windows dependency diagnosis

- Resumed from the standalone runtime candidate and pushed workflow fix `3019162ce7c167f566b9b65542a63c66e6999a4b`. PR #5 is still draft at `e519eca457de25bffe802791c8f7124fff30c930`, and draft PR #6 still targets `integration/unified`.
- Local Chromium XWayland rapid password checks passed 15/15 with the staged addon and 15/15 with plain Fcitx at 5 ms. Reports are `build-native/desktop-verification-dr4t9yg_/results.json` and `build-native/desktop-verification-a90utvzr/results.json`.
- [Run 46201248913](https://github.com/peteVo/schnellerTyp-e/actions/runs/46201248913) passed the Windows, Linux and macOS core suites, macOS adapter, and Linux desktop and rapid-password tests. In [run 46220761338](https://github.com/peteVo/schnellerTyp-e/actions/runs/46220761338), pinned libuiohook configured but the VS linker interpreted the untyped SDK library name as a path to `Advapi32.obj`. CI now resolves the installed x64 SDK import library and passes its absolute path as a typed CMake cache entry.
- Next, verify the Windows app/probe compile and the full CI result after publishing the revised workflow. Standalone acceptance and M05 ordering are unchanged.

## 2026-11-29 03:40 UTC — Windows scratch probe built on the hosted compiler

- In [run 46221011012](https://github.com/peteVo/schnellerTyp-e/actions/runs/46221011012) at `4f79f68c4cb86a7db17affe4f5c6779b8ed89ec5`, the absolute SDK path fixed the libuiohook build. MSVC 19.52 built and linked `schnellertype_hook_probe.exe` with Werror. The optional full desktop compile reached Qt's generated QML code and failed on C4702 emitted by Qt 6.8.3 headers. The job now pairs that Qt distribution with Visual Studio 2022, while the Windows core job continues on `windows-latest`. Werror remains enabled.

## 2026-11-29 03:41 UTC — M04 Phase 1 gate passed

- The exact standalone application and test source is `a285c5340a1d764d35624dfad7d1245e86d28572`. All five required hosted jobs passed on [that source commit](https://github.com/peteVo/schnellerTyp-e/actions/runs/46201248913), including the hosted standalone desktop matrix and rapid password comparison. Local acceptance adds 308/308 desktop checks, 120 standalone cases, 6/6 core, 9/9 native and 7/7 full Qt app CTest suites, 21/21 offscreen Qt checks, and the targeted sanitizer run.
- `git diff --exit-code a285c53 6fbd4b6 -- CMakeLists.txt src qml tests tools packaging` confirmed identical runtime and test sources through the workflow fixes. The hosted Windows job built the actual scratch probe on `4f79f68`. The full Qt/QML app compiled locally. The separate Windows desktop Qt job's VS 2022 configuration is still being evaluated, and final hosted validation remains an M10 requirement.
- Draft [PR #6](https://github.com/peteVo/schnellerTyp-e/pull/6) targets draft PR #5's integration branch. The Phase 1 key maps and owner-gate directions are in `docs/TYPING.md` and `PLATFORMS.md`. Physical ThinkPad, TryOmarchy, Windows hook/portable startup, macOS runtime and release approval remain owner gates.
- Next, begin M05 with the typed Automatic profile descriptor and preserve both legacy policies before adding any pairwise mode.

## 2026-11-29 03:47 UTC — M05 Automatic profiles and candidate arbitration

- Branch `feat/multilingual-typing`, parent Phase 1 checkpoint `7ac7d244f0adc7ff1e2b11b801b6f2b2e740c939`. Audited the core registry, native composition and chooser, preference loader, Fcitx actions, Qt flags, Windows registry-driven hook probe and InputMethodKit loader. The descriptor carries the same saved IDs, labels and badges for the two Vietnamese-first profiles. The compatibility constructor maps to the descriptors.
- Extracted the existing German candidate provider and isolated the Vietnamese-first policy. The European arbitration seam uses a bounded word and up to four enabled-language evidence sources. It reuses the standalone French/Spanish NFC and case-aware index. Low-confidence or competing spellings preserve the raw word. The test fixture exercises the seam without registering a pairwise mode.
- Qt and Fcitx derive labels, options and actions from profile capabilities. Native settings read only enabled-language preferences in addition to the shared Automatic literal group. Fcitx force Vietnamese is conditional on Vietnamese support. Both old modes keep their Vietnamese behavior, literal learning and undo.
- `cmake --build build-core --parallel 2` and `ctest --test-dir build-core --output-on-failure` passed 6/6. The corresponding native commands passed 9/9 including 193 engine checks, 123 Fcitx checks and the complete legacy English/Vietnamese suites. The full Qt app build and CTest passed 7/7. The private Qt smoke ran 30/30, including the two legacy profiles and standalone controls. Logs are in `build/qt-profile-smoke/run.l1pzv7w7/`.
- Next, secure the European token and modifier boundaries before exposing English + German in M06. The review reproduced filename, identifier, grapheme and AltGr cases that need the new policy's current-token handling. Owner hardware gates remain as recorded in M04.

## 2026-11-29 03:52 UTC — M06 Automatic English + German

- Branch `feat/multilingual-typing`, parent `f496dae943ab0e5777696805e182c649b5aed95a`. An independent legacy differential harness compared the M05 code with the Phase 1 checkpoint across 50,432 keystrokes and eight profile/option combinations. Edit results, current text, literal state and Vietnamese override matched.
- Registered `auto-de-en` with German and English evidence and the unchanged German spelling provider. Config, status, app overrides, Qt practice and language preferences use the new profile. Force Vietnamese stays inactive. Existing Automatic settings continue to supply personal literal words.
- European preedit keeps ambiguous periods and colons pending for filenames and domains. Technical characters, opaque Unicode graphemes and overflow preserve current-token literal input. Native AltGr address punctuation restores prior raw text before forwarding the actual chord. Attached delimiters and Shift+Escape have focused regression coverage.
- Core and native Release Werror builds passed CTest 6/6 and 9/9. The core suite reports 206 checks. Native tests cover UTF-8 cursor, separator commit, undo, learning, exact app overrides and disabled Vietnamese. The full Qt build passed 7/7 CTest suites and a private 37/37 check smoke run for practice, language options and startup. Logs are in `build/qt-de-en-smoke/run.mev_iy0n/`.
- The hosted Windows Qt 6.8.3 job reproduced Qt-header C4702 under Visual Studio 2022. The optional full app compile needs a compatible Qt kit or a narrowly scoped toolchain resolution for the final gate. The separately built scratch probe and physical Windows owner gates remain documented in M04.
- Next, add English + French in M07 and run the independent French quality cases.

## 2026-11-29 08:37 UTC — M07 Automatic English + French

- Branch `feat/multilingual-typing`, parent `7b665d5fccc225c3d6da63247474a78ec2ec9391`. Registered `auto-fr-en` for Qt and Fcitx including exact app overrides. The shared mode uses French elisions, immediate prior-word context, English name protection and literal code-delimiter regions. Standalone compose settings stay scoped to standalone French.
- Development cases passed with 20/20 positive, 22/22 literal, 9/9 ambiguous, 4/4 disabled-language and 4/4 recovery. The independently authored 132-row French corpus initially yielded 30/36 positive, 53/56 literal and 15/16 ambiguity. With the corpus unchanged after policy corrections, results were 35/36 positive, 56/56 literal, 16/16 ambiguous, 16/16 disabled-language and 8/8 recovery. The remaining miss is `au marche`, where the raw French spelling and `marché` have nearly equal frequencies. This corpus remains a regression set after tuning. A separately fixed final audit is due in M10.
- The pinned wordfreq generator now includes a bounded accented-only supplement below the ordinary vocabulary selection cutoff. `python3.12 tools/generate-frequency-data.py --check` verified both files. French has 39,217 rows, Spanish has 39,143. The new accent SHA-256 is `b8f063e0df22e2b1421357946f96ede9b3ab23328e54d81463e767507b0367c6`. The three generator fixtures passed, and the legacy dictionary digest remains the Phase 1 digest.
- Core, native and full app Werror CTest passed 8/8, 11/11 and 9/9. Native coverage comprises 148 Fcitx and 32 settings checks. An initial native run exposed uppercase `TRES` being treated as an English name. The calibrated capitalization rule passed the native and quality suites. The private Qt smoke passed 43/43 with logs in `build/qt-fr-en-smoke/run.v1q3qnup/`.
- The Windows Release desktop target now handles the reproduced Qt 6.8.3 C4702 diagnostic with a single kit-specific option. Other diagnostics and the core, native and probe test gates continue to use Werror. Hosted verification remains due.
- Next, expose English + Spanish in M08 and evaluate its fixed development and independent Spanish cases.

## 2026-11-29 08:41 UTC — M08 Automatic English + Spanish

- Branch `feat/multilingual-typing`, parent `3d9ff8183720aa08000b49dced91ff965b1d73d4`. Registered `auto-es-en` in Qt and Fcitx with app overrides and shared Automatic literal settings. Spanish regional forms, explicit punctuation and homographs are covered in the typing guide and tests.
- Development set passed 22/22 positive, 22/22 literal, 8/8 ambiguous, 4/4 disabled-language and 4/4 recovery. On the first evaluation of the independently authored 151-row Spanish corpus, results were 43/45 positive, 60/60 literal, 20/20 ambiguous, 16/16 disabled-language and 10/10 recovery. Exact conversion precision was 43/43. Remaining misses were `verguenza` and `aguila`. Both sets passed the stated thresholds.
- Core, native and desktop Werror CTest passed 10/10, 13/13 and 11/11. Native coverage includes 158 Fcitx and 36 settings checks. The private Qt smoke passed 49/49 and the Release app initialized with capture and tray disabled. Evidence is in `build/qt-es-en-smoke/run.bgwh1heh/`.
- Next, add the European combination and evaluate the five-language opt-in behind explicit experimental selection.

## 2026-11-29 08:49 UTC — M09 combined profiles

- Branch `feat/multilingual-typing`, parent `b25aec844c761ca6c5b9cf37d93e3c4d7955cd2e`. Registered `auto-european` for EN/DE/FR/ES, with a separate explicit experimental `auto-multilingual` ID for all five. The latter uses Vietnamese-first selection and European fallback and is absent from normal mode lists and cycles.
- European passed all 41 evaluation rows, including 13 positive, 15 literal, eight ambiguous, two disabled-language and three recovery. The initial evaluation exposed `fuss` and fresh `cafe` conversions. The fixed corpus passed after protecting fresh English cognates and retaining existing context when the next word supplies supporting evidence.
- The all-five evaluation yielded 8/10 positive, 3/10 literal, 4/4 ambiguous, 1/2 unsupported-language and 4/4 recovery. Vietnamese priority changed ordinary English such as `teen`, `queen` and `is`. It also left `ca` plain and altered `suis` in French prose. The profile stays experimental and requires an explicit saved or per-app ID. Its report-only test is restricted to descriptors marked experimental. Core tests enforce scoped force, Telex/VNI, punctuation and personal literals.
- Core, native and Qt app Werror CTest passed 12/12, 15/15 and 13/13. Native coverage includes 169 Fcitx and 41 settings checks. Qt passed 62 UI checks plus four saved-experimental startup checks, including accurate active labels, practice, options and tray badge sizing. The actual app initialized with capture and tray disabled. Logs are in `build/qt-combined-smoke/run.01dtodbz/`.
- The Windows probe has five Automatic profile flags and five cases per profile. The exact 25 Automatic and 22 standalone fixtures passed shared-engine replay. Native hook delivery remains an owner gate. [French checkpoint CI](https://github.com/peteVo/schnellerTyp-e/actions/runs/46243481514) passed all six jobs, including the Windows desktop build after the targeted Qt workaround.
- The full private Linux matrix now covers all four stable new Automatic profiles alongside standalone and legacy tests. It is running with `--standalone --automatic-profiles` and logs under `build-native/desktop-verification-aa52m0r3`. M10 owns the final candidate matrix and exact-head CI.
- Next, finish the independent quality audit, benchmarks, sanitizer checks, candidate package, version and release documentation in M10.

## 2026-11-29 13:39 UTC — M10 quality and candidate source

- Branch `feat/multilingual-typing`, parent `f68198682b059d06efc198dd70c5aa1551de1c5f`. The M09 private matrix finished 420/420 at 20 ms per key. In [M09 PR CI](https://github.com/peteVo/schnellerTyp-e/actions/runs/46244420092), five jobs passed. Ubuntu's package download timed out fetching `libfcitx5utils-dev`, and the unconditional comparison then reported missing Sway. The M10 workflow retries transient download failures and runs the plain Fcitx comparison whenever the addon comparison executes.
- Registered the German development set and three independently authored final corpora. First evaluations (positive, literal, ambiguous) were German 38/38, 49/51, 9/12, French 32/34, 46/50, 13/14, and Spanish 42/43, 52/53, 15/17. Final fixtures stayed fixed. European arbitration now protects likely names in English context, preserves competing valid spellings, and retains prior-word context across a comma followed by Space. These changes apply to European selection.
- Release Werror core CTest passed 16/16. The final German set passed 38/38 positive, 51/51 literal, 12/12 ambiguous, 10/10 disabled and 7/7 recovery. French passed 33/34, 50/50, 14/14, 10/10 and 7/7. Spanish passed 42/43, 53/53, 17/17, 10/10 and 7/7. The remaining positive misses are `Repetez` and `increible`. Prior independent French and Spanish fixtures stayed at 35/36 and 43/45 positive, with all other categories passing. European passed 41/41. Five-language experimental results stayed at 8/10 positive and 3/10 literal, with the other misses recorded in M09.
- Proposed version 0.6.0 in CMake and Arch package metadata. Added a fixed mixed typing benchmark. A preliminary comparison of M09 `f6819868` and baseline `e519eca4` on the same ThinkPad passed the latency and legacy regression targets. The measured candidate SHA, final native and Qt builds, sanitizer, desktop matrix, package and hosted CI are still due. Physical desktop and release gates remain owner work.

## 2026-11-29 13:49 UTC — M10 candidate verification and owner handoff

- Branch `feat/multilingual-typing`, runtime and package source `a3eba30841563bbedaaef95c220e565ff5c2d524`. M00–M10 automated evidence is complete for this source. The M04 standalone checkpoint predates the M05–M09 Automatic commits. [Draft PR #6](https://github.com/peteVo/schnellerTyp-e/pull/6) stays stacked on `integration/unified` at `e519eca457de25bffe802791c8f7124fff30c930` while #5 remains draft.
- Rebuilt `build-core`, `build-native` and `build-app` with `cmake --build <dir> --parallel 2` using Release and Werror. Each `ctest --test-dir <dir> --output-on-failure` passed, respectively 16/16, 19/19 and 17/17. Native composition loaded the actual module and passed 169 checks, plus 41 native settings checks. The private offscreen Qt UI ran 66/66 checks and launched the 0.6.0 app with `--no-hook --no-tray`. All 47 Windows fixture sequences passed shared-engine replay. Logs are under `build/checkpoints/m10-*` and `build/qt-combined-smoke/run.5kt6wvfl/`.
- Six Python files passed Python 3.12 `py_compile`, all 3 generator fixtures passed, and `python3.12 tools/generate-frequency-data.py --check` reproduced both tables. The legacy table SHA-256 is `35c2d9275d0ec549582e9b0911cf11c326e49db3a3f07ebecd998d45f804fa1d`. The French/Spanish index SHA-256 is `b8f063e0df22e2b1421357946f96ede9b3ab23328e54d81463e767507b0367c6`, with 39,217 French and 39,143 Spanish rows.
- A Debug core Werror build with `-fsanitize=address,undefined -fno-omit-frame-pointer` passed 16/16 with `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --test-dir build-phase1-sanitized --parallel 1 --output-on-failure`. The full run took 539.73 s and reported no sanitizer diagnostics. The 30,000-word English audit passed all recovery and edit-safety checks. Detailed results are in `build-phase1-sanitized/m10-sanitizer-full.log` and `build-phase1-sanitized/Testing/Temporary/LastTest.log`.
- `python tools/verify-linux-desktop.py --build-dir build-native --browser chromium --clients gtk-wayland qt-wayland qt-xwayland chromium-xwayland --standalone --automatic-profiles` passed 420/420 at 20 ms per key (102 GTK Wayland, 105 Qt Wayland, 105 Qt XWayland, 108 Chromium XWayland). `build-native/desktop-verification-o8k6134c/` contains the report. Separate `--clients chromium-xwayland --engine <addon|keyboard> --key-delay-ms 5 --password-repeats 15` runs passed 15/15 each. Report directories are `desktop-verification-r9jep3jw` and `desktop-verification-_fx95ila`.
- Both [PR Actions](https://github.com/peteVo/schnellerTyp-e/actions/runs/46268622504) and [push Actions](https://github.com/peteVo/schnellerTyp-e/actions/runs/46268617829) passed 6/6 jobs on the exact source. Ubuntu and both other OSes ran the full core suite. Hosted Linux ran native checks, the matrix and rapid comparisons. Windows compiled the Qt/MSVC app and scratch probe. macOS compiled the InputMethodKit adapter against Qt.
- Release benchmark against the exact baseline passed all 11 latency gates and all four legacy median/checksum gates over 18,813,600 timed keys. The largest legacy median increase was 2.5%. The experimental profile had the highest candidate p95/p99 at 12.994/15.970 µs. Startup, memory, read-only data, binary sizes and timing variation are in [VERIFICATION.md](../VERIFICATION.md). Local raw measurements and build commands are under `build/checkpoints/performance/a3eba308-*`.
- Exported the runtime commit with `git archive` and ran `makepkg --noconfirm --nosign` from its `packaging/linux/fcitx5` directory with `PKGDEST=dist/0.6.0` resolved to the workspace output directory. All 19 native suites passed and package inspection verified metadata and payload. The main archive is `schnellertype-e-fcitx5-0.6.0-1-x86_64.pkg.tar.zst`, SHA-256 `258ea219bf7d712b604a56c487c81cd9f4f0a72d9f0f72a4ab36605e2d372fb5`. `sha256sum -c SHA256SUMS` verified the main and debug archives in `dist/0.6.0/`. Package installation and live-session testing are owner gates.
- Owner gates are physical ThinkPad Omarchy and independent TryOmarchy, native Windows MinGW CTest/hook/UI/portable startup, macOS InputMethodKit runtime and explicit merge/release approval. The [platform handoff](../PLATFORMS.md#060-physical-acceptance-and-approval) details each. The final audit verifies the evidence-only PR head after this checkpoint.

## 2026-12-04 — 0.6.0 release preparation

- The owner authorized merging both outstanding PRs and publishing 0.6.0.
  [Consolidation PR #5](https://github.com/peteVo/schnellerTyp-e/pull/5) merged
  into the default branch `master` at `ece3e5591d3ef0acade768283fc0363182262e03`.
  [Multilingual PR #6](https://github.com/peteVo/schnellerTyp-e/pull/6) now
  targets `master`. The branch history preserves both development stages.
- The Linux x86_64 Fcitx package is the 0.6.0 release artifact. Build and
  verify the archive from the final merged source, then publish using
  `linux-v0.6.0` after hosted checks pass. The release notes record the
  remaining physical checks and separate Windows and macOS gates.

## 2026-12-04 — 0.6.1 native Arch settings

- Branch `feat/omarchy-settings`, baseline `7c17a2238358c30872439980aaac07e77bbdb36c`.
  The native package’s launcher now opens the integrated settings window.
  The existing addon and launcher binary names keep working.
- Typing includes input-source setup and switching, the assistance toggle,
  built-in modes and practice. Preferences and Applications write changes
  through the active Fcitx controller. Setup keeps diagnostics, backup-based
  repair, the Fcitx settings shortcut and private report export.
- Release Werror CTest passed 20/20 for the native build and 17/17 for
  the legacy desktop build. The new private D-Bus tests verify source
  addition, switching, settings round trips and write confirmation.
  Ten isolated Qt checks used the actual built Fcitx addon for first-run
  source addition, mode and preference writes, practice and per-app rules.
- The owner requested a remote push and Linux 0.6.1 release. Verify the
  merged commit’s hosted jobs and rebuild the Arch package from that exact
  commit before tagging.

## Entry template (append actual evidence)
- Date/time, milestone, branch and exact commit:
- Changes and decisions:
- Commands and exact results (including failures/skips):
- CI link / PR:
- Pending gates/blockers:
- Next smallest actionable step:

## 2026-12-11 — Windows-first Retro Workstation campaign handoff

- Owner requested substantial retro redesign and recommended improvements, with long-running local Codex on Windows. New active R00–R17 plan, DESIGN, GOAL and Windows guide replace previous active M00–M10 plan (archived verbatim under docs/history). No runtime implementation performed by this planning commit.
- Base 5a82ea16ae25f5ed75dd17c74c5b7cd398ad7e8e (feat/omarchy-settings, exact published linux-v0.6.1 code); master 7c17a2238358c30872439980aaac07e77bbdb36c includes merged #5/#6. #8 remains draft and is the planned stacked PR base until merged. #7 external macOS documentation remains separate. No previous branch/tag altered.
- Known blocker: identical 0.6.1 source passed branch push 47365269768 and PR 47365281551, but tag run 47366939084 job 145159171821 timed out in supported desktop clients after 20/20 native tests; cause not established. R01/R10/R16 must investigate and preserve failure evidence. #7 Apple Silicon build passed 17/17 but input source not discoverable; signing/notarization suspected not proven, Qt dependency unbundled. R16 owner/hardware/signing gate.
- Proposed design late-1990s editorial/workstation, light/dark, real QML and Widgets semantic alignment, no framework rewrite; Windows portable distribution, safety, broader independent quality, bounded optional experimental tuning. Version 0.7.0 proposed, no merge/release approval. No local builds/tests/screenshots performed by planner.
- Next: R00 inspect Windows checkout/toolchain, establish baseline and draft campaign PR, start persistent Goal. Use docs/CODEX-WINDOWS.md. Continue all implementable milestones; preserve exact evidence and owner gates.

## 2026-12-11 — owner changed execution client and model policy

- Use Windows OpenCode with existing RWTHgpt Astra configuration; owner reports 10 messages/day. Explicitly zero subagents, secondary model calls or AI delegation. All R00–R17 product milestones unchanged; separate review passes are self-review, not other agents. Use durable checkpoints and resume after provider allowance resets; no quota bypass, retry loops or test model calls.
- GOAL.md is now an ordinary OpenCode prompt, docs/OPENCODE-WINDOWS.md is the active launch guide, Codex-specific launch retired for this campaign. V1/V2 optional local deny examples are documented; no provider/model ID or version-dependent project config imposed. No credentials accessed, no model requests, no code implemented. Next R00 remains unchanged.

## 2026-12-11 — R00 local baseline and isolated desktop proof

- Campaign `feat/retro-workstation` checks out origin head `c7b6a67fa8a0d0ebed99ade2a5401ad288408d54`, descending from published Linux 0.6.1 source `5a82ea16ae25f5ed75dd17c74c5b7cd398ad7e8e`. #8 is still a draft targeting master; this campaign must target #8's `feat/omarchy-settings` branch. PR #7 is an external fork's documentation-only Mac report; no fork actions approved or files changed. The original root master has five local-only planning/Linux commits relative to origin/master; other linked worktrees are clean and their local-only commits and old stash remain intact. No upstream integration was needed.
- Windows 11 Pro 64-bit build 26300; CMake 3.30.5, Ninja 1.12.1, Qt 6.11.2 MinGW x64 and installed MSVC Qt x64, MinGW GCC 13.1.0, Python 3.11.9. Available C/E disk: 126.5/338.6 GiB. Historical cached hook was different revision and older MinGW path; built pinned libuiohook 1.2.2 `23acecfe207f8a8b5161bec97a8a6fd6ad0aea88` fresh as x86-64 MinGW DLL/import library in ignored `build/uiohook-retro-install` using local `libadvapi32.a` (first configure without explicit `ADVAPI32` failed; corrected without OS install). No MSVC full local build yet; hosted Windows job passed previously.
- At unchanged campaign baseline, core Release Werror Ninja CTest passed **16/16** in `build-retro-core`. Full Qt/MinGW Release Werror with interactive probe compiled and passed **17/17** in `build-retro-mingw`; app executable 12,566,574 bytes. Only scratch probe *compiled*; never executed; no live hook, registry changes or OS installs. `--no-hook --no-tray` verified in `src/main.cpp`, but normal app still reads registry settings: no direct live launch. Added test-only `--smoke-test` with temporary INI/config/log profile, process-specific IPC key, forced no-hook/no-tray and non-starting permission retry; test app verifies settings/modes and actual C++ preview. Initial UI test had a mistaken exact-mode count (11 includes intentional custom example) and missing fonts in Qt offscreen; corrected by asserting ten stable IDs and selecting installed Windows fonts. Test suite now **19/19** including 58 synthetic checks each in light and dark and window-only screenshots at 820×740 and 640×560. Screenshots reviewed: existing monochrome monospace UI looks like terminal, horizontal three-tab header, no retro palette; dark preferences at minimum relies on scroll, status claims closing keeps tray even with --no-tray. R02/R03/R04 redesign and status fix pending. Evidence: ignored `build/retro-evidence/{core,app}-*.log`, `build-retro-mingw/smoke-{light,dark}`. Offscreen screenshot proof is real Qt runtime but not a native-GPU/physical-DPI acceptance claim.
- Remote #8 source push run 47365269768 and PR run 47365281551 each passed 6/6 at exact 5a82ea1. The Linux 0.6.1 tag run 47366939084 is **not green** (5/6); it passed 20/20 native CTest, then its GTK Wayland scratch client's `Spanish standalone technical tokens and literal keys` timed out. Artifact `results.json` has 22 prior passing GTK assertions and actual `na@example.org https://manana.test /tmp/espanol.md pinguino_2 manana42 si el tu te mas solo ` `+ ` versus expected beginning `manana@example.org` — the first four synthetic characters are missing. Second field `e étudiant ` is from the previous French scenario, not evidence of cross-field overwrite; focus was `normal`, preedit empty. UTF-8 ASCII bytes expected prefix `6d 61 6e 61 6e 61`, actual `6e 61`; other literal technical content matched. Full original logs and artifact under ignored `build/retro-evidence/linux-tag-failure*`. Both passing 5a82ea1 runs used the same workflow/source; tag event or timing/transport/harness difference not yet proven. Linux release blocker stays open; no blind retries.
- Triage: P0 dropped initial synthetic keys in GTK trace (transport/addon/harness unresolved); P1 UI test isolation and capture-disabled retry (now guarded and covered); P2 existing terminal-style UI, fonts, inaccurate no-tray close footer (R02–R04). Owner gates: approved dedicated-focus Windows live hook probe, physical Linux/Omarchy and Mac registration/signing. Next: publish draft stacked PR and checkpoint; add deterministic Linux input/clear trace and bounded private-matrix reproduction, continue R02/R03 independent design work.

## 2026-12-11 — R00 remote checkpoint, R02 design review

- `b93af629d2b09bfaed7f3206fe8881e0a208c092` pushed explicitly to `origin/feat/retro-workstation` and confirmed with `git ls-remote`. [Draft PR #9](https://github.com/peteVo/schnellerTyp-e/pull/9) targets `feat/omarchy-settings` (PR #8 source 5a82ea1); no master merge, tags, releases or other refs modified. The previous exact source campaign push run 48853379556 passed six jobs; **new b93af62 Actions pending inspection**, not counted passed. Full source/CI evidence is in the preceding checkpoint.
- Separate R02 visual self-review of actual isolated screenshots recorded in `DESIGN.md`: monochrome monospace, wasted wide layout, missing IA and inaccurate no-tray footer. No native-GPU/physical DPI claim. Next eligible: diagnose synthetic Linux GTK missing prefix; implement common retro tokens and actual UI rather than stop at wireframes. R00 marked complete, R01/R02 in progress.

## 2026-12-14 — native Codex handoff

- Owner chose local Codex instead of RWTHgpt/OpenCode after both Astra and Sol quotas stopped the previous session. Existing single-agent/no-delegation rule retained. Reactivated native Codex Goal and Windows launch guide; OpenCode guide marked historical. Product scope, all R00–R17 checkboxes, release gates and branch policy unchanged.
- Remote checkpoint verified: b93af629d2b09bfaed7f3206fe8881e0a208c092, draft PR #9 targeting feat/omarchy-settings. R00 local tests/evidence above preserved. The last user-supplied OpenCode log reported partial shared palette work, a QPalette include issue and quota stop during subsequent edits. Local uncommitted status and final theme build are not verified remotely.
- Next: use existing E:\Projects\schnellerTyp-e campaign checkout, preserve local edits/untracked files, safely reconcile this docs-only handoff, check PR #9/CI, validate partial theme implementation with isolated no-hook tests/screenshots, continue earliest unfinished R01/R02/R03 and all ready tasks. No new runtime tests/code or machine setup performed by this planning commit. No merge or release authorization.

## 2026-12-14 — restored desktop palette and R01 evidence

- Reconciled the development log on parent `cd24127296dc935e46e6f149c9eb6dd3cabfb8cd` and preserved the OpenCode stash `74fb837f245c39bc3dab4a033d43ae18da8a31d0`. Reviewed the staged changes and both untracked files. The palette header is source. The local `tash list` file contains a captured Git log and stays outside the commit.
- The previous theme build log failed on the deprecated `QGuiApplication::paletteChanged` signal under Werror. Its subsequent CTest log could have used the prior executable. The restored code includes QPalette and watches ApplicationPaletteChange. Fresh Qt 6.11.2 MinGW Release Werror build and CTest passed 19/19, including 69/69 checks per isolated theme run after fixing clipped combo text. Smoke now verifies System at startup, live application palette change, fixed Light/Dark, invalid choice, persistence, no capture, and the no-tray footer. The header and footer use one capture-state label. Close behavior uses the tray controller's availability.
- Reviewed light Typing and dark minimum Preferences after the dropdown fix and the earlier light minimum Setup capture. Text now fits in the mode/method controls. The 12 window-only PNGs and reports are under ignored `build-retro-mingw/smoke-{light,dark}`. Preferences and Setup still scroll at minimum size. Native Widgets palette integration, reusable control states, keyboard/DPI/accessibility audit and shell redesign remain open.
- Origin confirmed draft PR #9 targeting pending PR #8 at `5a82ea1`. Baseline `cd24127` passed both six-job runs [49243023678](https://github.com/peteVo/schnellerTyp-e/actions/runs/49243023678) and [49243031091](https://github.com/peteVo/schnellerTyp-e/actions/runs/49243031091). Earlier `b93af62` passed the push run [48855662047](https://github.com/peteVo/schnellerTyp-e/actions/runs/48855662047) and failed the PR run [48855699376](https://github.com/peteVo/schnellerTyp-e/actions/runs/48855699376). The failing Linux log shows GTK Wayland preedit `trasse` instead of `Straße` in the Automatic European scenario, while the normal field retained focus. This is a second observed missing prefix distinct from the 0.6.1 tag failure. GitHub's open issue list was empty.
- Next R01 step is to trace synthetic input around clear and first keys in the private Linux matrix. The two failures establish a symptom. The source of the missing input is still open. Windows live hook and physical platform checks remain owner-gated.

## 2026-12-14 — R01 private GTK input trace

- Theme checkpoint `83f7801e78e08c4875984c668fa344b000976117` is on draft PR #9. Branch and PR builds [49247745478](https://github.com/peteVo/schnellerTyp-e/actions/runs/49247745478) and [49247751654](https://github.com/peteVo/schnellerTyp-e/actions/runs/49247751654) were running when this trace was prepared. The local `linux-v0.6.1` tag still resolves to `5a82ea16ae25f5ed75dd17c74c5b7cd398ad7e8e`.
- The existing harness now optionally records monotonic send/acknowledgment timing, clear boundaries and observation metadata. The GTK scratch probe records incoming press/release events before tracing passes them to normal GTK dispatch and redacts identities outside the two normal scratch fields. CI runs the existing four-client matrix and one independent GTK Wayland pass in a fresh private session. A failure from either pass remains a failure.
- Local `python -m py_compile tools/verify-linux-desktop.py`, CLI help and `git diff --check` passed. Windows `wsl --list --quiet` returned `Wsl/E_ACCESSDENIED`. GTK compile and runtime are pending hosted Ubuntu checks. Reproduction command on a suitable Linux build host is `python3 tools/verify-linux-desktop.py --build-dir build --browser google-chrome --clients gtk-wayland --standalone --automatic-profiles --trace-input`. Compare `input-trace.json`, `gtk-wayland.log` and `results.json` in the same private session. The root cause and Linux release gate remain open.

## 2026-12-14 — R02 route inventory and R03 shared controls

- On parent `8c7c8c2bf7b02d66cde7a4ce9e7e811faea1e6a0`, completed the control-to-route inventory and updated the old terminal-style design brief. The desktop now uses reusable Qt Quick buttons, fields, switches, combos and bevels. The Widgets surface uses the same semantic palette with native controls. Both offer System colors as an accessibility override. Fcitx settings remain a separate source of truth.
- Windows Qt 6.11.2 MinGW Release Werror build and CTest passed 19/19, including 100/100 isolated light and dark checks each. Added contrast checks for normal text, metadata, selected text, control borders and focus. Dark control borders and light metadata were adjusted to meet the thresholds on raised surfaces. Smoke also verified keyboard activation, current page selection, editable practice focus traversal and read-only result. Reviewed dark Typing at 820×740 and light Preferences at 640×560, including focus and bevel rendering.
- Hosted native Windows and macOS passed at `83f7801`. Its push Linux job [151509828723](https://github.com/peteVo/schnellerTyp-e/actions/runs/49247745478/job/151509828723) timed out in GTK Spanish Backspace. The expected `é` appeared in the committed field and preedit was empty. Independent traced runs [49247979213](https://github.com/peteVo/schnellerTyp-e/actions/runs/49247979213) and [49247987269](https://github.com/peteVo/schnellerTyp-e/actions/runs/49247987269) are pending inspection. Linux Widgets preview capture now runs on Ubuntu with the existing snapshot command in a private environment.
- R03 remaining work includes more component states, icon and status reuse, and scaling evidence. R01 remains open while the private traces are collected and reviewed. R04 startup review found the single-instance path could ignore a listen failure and start another app instance. The next increment will test and harden startup before the shell and tray changes.

## 2026-12-14 — R01/R04 startup and duplicate launch

- On parent `055e250`, guarded primary startup with a per-user process lock and checked that the local server actually listened. A duplicate waits briefly for the current primary and requests its settings window. An unclaimed endpoint now returns an error before app controller or hook startup. Unix stale endpoint recovery runs under the lock. The smoke application derives its socket and lock from the private output path.
- Windows Qt MinGW Release Werror build and CTest passed 19/19. Both smoke runs launched a second no-hook/no-tray process and observed it exit and reveal the primary. Closing the primary exited before the smoke watchdog. No global hook or tray was launched during the smoke.
- The traced commit `8c7c8c2` passed the first full four-client matrix in both [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/49247979213) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49247987269) runs. GTK repeats and rapid-input comparisons were still running or queued. A passing run records that sequence only. It does not explain the earlier missing prefixes.

## 2026-12-14 — R04 responsive shell and R01 trace results

- On parent `fd0ffc08e66e5ffae64b255c1470a8c6091d8ab1`, moved Typing, Preferences and Diagnostics into separate QML files. A compact horizontal selector replaces the left rail below 820 logical pixels. The shell and grouped native tray use the same capture status. The tray uses a prebuilt menu structure and opens settings on left click. All custom modes remain available in Settings and in the mode cycle. Windows diagnostics now describe the standard-user hook's elevation boundary.
- Qt 6.11.2 MinGW Release Werror build and CTest passed 22/22 after moving the navigation assertion to the rendered frame following resize. Initially all smoke runs failed that assertion because window geometry had not settled. Smoke verifies invalid saved mode recovery to `auto`, private second-launch behavior, pause independent of capture, rendered dimensions, focus and exit. Reviewed 125% wide Typing, 150% minimum Preferences and badge raster previews. These are offscreen captures. The tray behavior and physical DPI still need native desktop review.
- Both `8c7c8c2` runs completed 6/6. Downloaded private artifacts show 420/420 four-client checks per run (GTK 102, Qt Wayland 105, Qt XWayland 105, Chromium XWayland 108), 102/102 in each independent GTK pass, and 15/15 each in rapid addon and plain Fcitx comparisons. GTK traces include over 8,200 deliveries per pass. The earlier losses did not recur in those runs. Keep the trace gate and the reliability issue open.
- Verified the published Linux 0.6.1 tag and release manifest both resolve to `5a82ea16ae25f5ed75dd17c74c5b7cd398ad7e8e`. Hosted checks at `055e250` and `fd0ffc0` showed Windows, core and macOS green and native Ubuntu settings previews generated while the Linux runtime jobs continued.
- Next R04/R05 increment is the Languages route and independent preview profile. Diagnostics still needs a verified capture recovery path, and Applications and About need their real workflows.

## 2026-12-14 — R05 language finder and typing laboratory

- On parent `ba43adf26ef62e973bcb2e8f60c0675f285b8947`, added a searchable Languages route. Try in Typing selects a local preview profile, and Use for typing updates the active and saved mode. The shared engine still produces the preview. Practice preserves edited raw text on profile changes, confirms sample replacement, allows explicit copy and clear, and truncates long replay without splitting a UTF-16 surrogate pair.
- Windows Qt MinGW Release Werror snapshot passed CTest 22/22, with 161/161 checks in each of five isolated light/dark and scaling runs. Initial filter assertion missed the shipped custom French example. The keyboard test also needed to locate repeater delegates through their visual item tree. Reviewed the normal language list and wide side-by-side practice at 920×720. Smoke verifies filtering, keyboard selection, independent replay, persisted live selection, draft confirmation, clear and adaptive layout. Clipboard copy was reviewed in source, and the smoke did not write the system clipboard.
- Retrieved 16 native Widgets renders from [49249112022](https://github.com/peteVo/schnellerTyp-e/actions/runs/49249112022). Light Typing rendered with the service disconnected. Dark Applications rendered headings and idle tabs with dark-on-dark text and showed a checked disabled assistance box despite the missing service. This increment applies text colors explicitly and leaves the box unchecked when preferences are unavailable. The revised Widgets render awaits hosted review.
- Both `055e250` and `fd0ffc0` passed all six checks on branch and PR, with native Linux previews and four-client verification. Draft PR #9 was confirmed on `ba43adf` targeting pending PR #8, with Windows, macOS and all core jobs passed while Linux continued. Next steps are scoped language preferences, literal drafts and Windows delivery triage.

## 2026-12-14 — R06 scoped preferences and literal drafts

- On parent `68b3bf6fbf344b4431ccf360c2d998936011683c`, grouped preferences by task, linked language settings from the finder and made French and Spanish options independently editable without switching capture. Reset confirms before changing the selected accent options. The literal editor supports filtering, staging, duplicate detection, undo and confirmed removals. The shortcut reference distinguishes native Fcitx learning from the Windows editor.
- Qt 6.11.2 MinGW Release Werror build and CTest passed 22/22, with 172/172 checks in each of five DPI and theme runs. Tests verify scoped preferences, invalid shortcut rejection, Unicode literal save, draft discard and actual preview changes. The native settings suite forces write failure through a file in a private settings directory and verifies rollback. The first UI run failed because QML's final `baseline` property was shadowed. Renaming the property and enabling stderr capture restored startup and exposed direct runtime diagnostics to CTest.
- Shell commit `ba43adf` completed all six branch and PR jobs, including scaled Windows rendering and private Linux repeats. At `68b3bf6`, the Windows, macOS and core jobs passed in both runs while Linux continued. Next work is the Windows focus and sensitive-field audit. No live hook or password tests were run on the Windows desktop.

## 2026-12-14 — R09 guarded Windows delivery and privacy

| Priority | Finding | Checkpoint |
| --- | --- | --- |
| P0 | A legacy hook debug option printed key identities and edit text. | Removed the input trace path and its troubleshooting instruction. GTK traces remain in the private synthetic test harness. |
| P0 | An unavailable Windows focused control could fall back to the outer HWND. Replacement parts were sent in separate calls. | Capture and queued edits now require a stable window, actual focused control, thread and process. Delivery excludes higher-integrity targets and known native password controls. Backspace and UTF-16 replacement use one tagged batch. |
| P0 | GTK private desktop previously dropped or committed input unexpectedly. | Bounded traced runs since `8c7c8c2` passed. The earlier losses are still unexplained. |
| P1 | Windows stop could post before libuiohook's message queue was ready. A failed hook could keep ownership on retry. | The Windows hook creates its message queue before publishing its thread ID. Stop invalidates pending edits and only clears its own ownership. |

- On parent `af9004f69bee76be2cd0a1133434f6cfa933af3e`, MinGW Release Werror build and CTest passed 23/23, including the new Windows synthetic delivery suite. It creates hidden native edit controls, tests password styles and integrity policy, records one fake SendInput batch with tagged UTF-16 surrogate pairs, and forces a partial result. The interactive probe compiled. No Windows hook or real SendInput ran. The final confirmation dialog layout was rechecked with the light smoke and synthetic delivery tests, 2/2, without the prior binding loop.
- Draft PR #9 incremental native run [49252078731](https://github.com/peteVo/schnellerTyp-e/actions/runs/49252078731) and its PR run passed 6/6. Reviewed the corrected dark Widgets Applications and Preferences renders. Disabled disconnected controls and readable headings now match the intended palette. Wrote the TSF feasibility note in `docs/WINDOWS-TSF.md`.
- Live scratch delivery and native Windows focus checks still require owner approval. Browser or toolkit password widgets can lack native password-style metadata. The next ready product work is Diagnostics/About with a redacted report and Windows per-app capability assessment.

## 2026-12-14 — R08 diagnostics, About and window restoration

- On parent `1a2e3f232c11437363655fc4bd63e247f086d13d`, added an explicit local JSON report with version/source, platform, adapter and readiness only. The About view reports the configured source revision, identifies dirty tracked source at configure time and opens repository resources only on click. Diagnostics offers capture actions only when the launch permits them. The workbench persists the last page and accepts saved geometry only if a current screen contains it.
- Qt 6.11.2 MinGW Release Werror build and CTest passed 23/23, with 189/189 checks per isolated theme/scaling run. Verified stale geometry and page fallback, guarded no-hook start, local report serialization, literal-word and path redaction and non-local export rejection. Reviewed wide dark About and minimum light Diagnostics. File chooser and online links were reviewed without opening native external UI or contacting the links during smoke.
- PR #9 remains draft on `feat/omarchy-settings`. Prior preference checkpoint `af9004f` completed all six branch and PR checks. The guarded delivery commit was queued in both exact-head workflow runs when the About increment was tested. The PR description now reflects the implemented work and owner gates. Next is the application override path and remaining release validation.

## 2026-12-14 — R07 exact Windows application rules

- On parent `89743b752e73960b011b8178d6f8282c9ffa0140`, added opt-in rules using a manually entered executable basename and the standard-user focus and integrity guard. Exact case-insensitive matches choose a configured mode or pass through. Unknown focused identity with rules configured passes through. Pending edits still carry a specific focus target. The runtime keeps only the current identity and does not export app IDs. Fcitx's existing exact client ID configuration is separate.
- MinGW Release Werror build and CTest passed 23/23, with 202/202 isolated UI checks per theme and scaling run. Synthetic Windows tests validate same-name matching, default and override precedence, literal and unknown-target bypass, duplicate rules, and ordinary vs protected focus metadata. Smoke verifies staged save, rejected duplicate/path/unknown modes, first-launch defaults and diagnostic redaction of the rule name. Reviewed minimum dark Applications. The live two-window focus probe remains owner-gated.
- The Applications route completes the six-page shell. Native Linux settings interactions, quality expansion, accessibility review and package verification remain open. No Windows application was inspected through the live hook during testing.

## 2026-12-14 — R10 private native settings verification

- On parent `3a7eb2f`, reused the real Qt Widgets settings window in a test-only probe. The private Sway/D-Bus harness starts the actual Fcitx addon and one GTK client. An offscreen Widgets probe then exercises source switching, mode and assistance readback, real practice, draft settings, appearance, per-app validation and settings recovery. It restores the private config and saves a compact runtime snapshot. The user session, service and installed package are outside the harness.
- Python syntax checks and the Qt C++ syntax check for the probe passed locally. The first standalone C++ invocation passed its PowerShell include paths incorrectly and failed to locate QSettings. Passing the include arguments as an array succeeded. Compile/link and real-addon widget verification are pending exact-head Ubuntu CI.
- Reproducing the new test on a suitable native build host uses `python3 tools/verify-linux-desktop.py --build-dir build --browser google-chrome --clients gtk-wayland --verify-settings`. The build needs the existing Linux desktop probe flags and CTest enabled. No physical Omarchy runtime, install or host restart has been attempted.

## 2026-12-14 — R01 GTK transport evidence, R10 verification and R11 baseline

- Exact `3c60600059de99366a11b65a29678ae0d621f5c4` passed six jobs on both [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/49257789713) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49257802316). The downloaded push artifact confirms 19/19 checks on the actual native settings surface with a private addon. Removed a Qt 6.4 stylesheet property warning identified in the widget log.
- Failed [89743b7 push](https://github.com/peteVo/schnellerTyp-e/actions/runs/49256102193) delivered all original GTK events for `manana@manana `, but the second delivery of AltGr + @ carried the Fcitx ignored bit and arrived after the final space. The result was `mananamanana @`. Failed [3a7eb2f PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49257324814) shows Ctrl+A replayed after the first `h` of the replacement, leaving `ôm `. Both traces rule out loss of those original events on the compositor-to-GTK path.
- The scratch harness now waits for GTK's actual clear and selection state before independent scenarios. The asynchronous matrix, original assertions and rapid-input checks remain in place. A separate bounded `--gtk-sync` comparison exercises the same GTK suites under the toolkit module's synchronous setting. No host configuration changes. This compares the transport modes and does not resolve the general async ordering failure. [Fcitx GTK3 filter and forwarding source](https://github.com/fcitx/fcitx5-gtk/blob/master/gtk3/fcitximcontext.cpp)
- R11 core Release Werror baseline passed 16/16 with the original fixtures. Final positives were German 38/38, French 33/34, Spanish 42/43 and European 13/13. Pairwise final literals were 154/154 and European overall was 41/41. The English audit covered 30,000 words with zero Escape or personal-literal failures. Confirmed the historical `Repetez` and `increible` misses. The five-language experiment remained below target at 8/10 positive, 3/10 literal, 4/4 ambiguous, 1/2 disabled and 4/4 recovery.

## 2026-12-14 — R11 expanded corpus freeze

- On parent `bec5503`, froze four UTF-8 corpora before evaluating the first expanded results. The three pairwise files each meet the size gates with 151–157 positives, 162 literal cases, 50 ambiguous cases, 32 disabled-language cases and 32 Escape cases. The separate European file has 105 positives, 162 literals and 54 ambiguous cases. Authored prose, quoted case variants and common literal fixtures are documented with exact SHA-256 digests in `tests/quality/README.md`.
- Verified the documented hashes, three-column format, unique category/input pairs and expected-output invariants. No data rows from the historical suites or language behavior changed. Next run the strict quality executable against the frozen expansion and classify misses before making any policy change.

## 2026-12-14 — R01 selection fixture and R11 bounded replay

- At `26e181ef80e212f21ddc576782b6169a30456cf5`, the [PR run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49374368406) passed five of six jobs. Its three GTK typing steps all selected the entire displayed `replace thí ` (12 characters). The harness waited for 13 because it counted the raw keys. The legacy Vietnamese-first behavior also appears in the core suite. Replaced the fixture with a numeric marker and added an exact commit assertion before testing Ctrl+A. Python syntax validation passed. The earlier async replay incidents remain open.
- Froze the new suites at `26e181e` and evaluated three targeted rounds. Preserving language context through an opening guillemet and an option's immediate argument as literal raised exact positives to 147/151 DE, 131/152 FR, 137/157 ES and 91/105 European. The pairwise veto for every conflicting French/Spanish dictionary entry improved abstention but caused historical Spanish held-out to fail at 42/45. Rejected it. Kept an explicit abstention for the English/French/Spanish collision `reunion`; the raw prefix `La reunion ` cannot establish a language before commit.
- The final replay passed all literal, ambiguity, disabled-language and recovery categories. German reached 147/151. French 129/152, Spanish 135/157 and European 91/105 miss the 95% positive target. The unchanged historical CTest suite passed 16/16, including targeted option, focus reset, quote and cross-language regressions. Legacy Automatic and experimental policy were left as before. Detailed counts and the strict invocation are in `VERIFICATION.md`. The expanded fixtures now serve as regressions for decisions they informed. Further qualification needs independent material. Explicit accent input and current-word Escape remain available.
- The matched R00 source at `b93af62` was exported into ignored scratch storage and built locally in the same Qt 6.11.2 MinGW Release Werror kit for the upcoming performance measurements.

## 2026-12-14 — R12 measured opt-in decision

- On parent `de3e41c`, evaluated the historical five-language corpus, 54 fresh synthetic transition and safety rows, and the frozen European corpus as a stress test. The new corpus SHA-256 is `fb50f1532f6a2fd4e7b347271cf6ddeaebb069a949e0359307909f19a946b5e6` for the UTF-8 LF file.
- One MinGW Release Werror scratch comparison added a prior-language and literal-frequency gate only to experimental Vietnamese arbitration. On the fresh rows positives rose from 17/20 to 20/20 and literal preservation from 8/18 to 17/18. Ambiguity was 4/6, other-language preservation 3/4 and Escape 6/6. The positive gain still leaves the literal and safety gates open. The dedicated report in `VERIFICATION.md` records all counts. The experimental ID remains explicit and hidden with its existing behavior. Next is the large-text and keyboard review.

## 2026-12-14 — R13 Windows text scaling and keyboard review

- On parent `6b1564b`, tied custom Qt Quick text sizes to the application font independently of display DPI. Enlarged navigation and stacked practice editors when space requires it. Scaled application list rows now keep their complete border visible. Confirmation dialogs use the shared control styles and focus Cancel on open.
- Windows MinGW Release Werror passed all 24 CTest suites before the additional 1024×768 screenshot pass. With that pass enabled, all six smoke profiles passed again, five with 226/226 checks and the 14-point dark profile with 250/250. Each captured all six routes at four window sizes and a real confirmation overlay. Verified keyboard focus scroll at minimum size, Escape preserving the edited draft and keyboard confirmation loading the replacement. Reviewed the dark modal's focus border, Applications row edges, light 1024×768 Typing, dark 150% Diagnostics and 14-point minimum Preferences. Contrast and glyph checks pass in smoke.
- Actual Windows and Linux assistive technology, native screen/titlebar behavior across display moves and the real desktop tray remain owner hardware checks. No global hook or real desktop input ran.

## 2026-12-14 — R01 snapshot race, R14 performance and R16 hosted gates

- Both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49375999208) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49376012450) checks were 6/6 at `de3e41c`, including all three GTK transport sessions after the numeric fixture fix. On the [next PR run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49376996379), Qt Wayland reached the mouse-reposition scenario and the harness read an empty JSON file during a probe's truncate/write window. The probe now atomically replaces changed snapshots in Qt and GTK. The test assertions and private input timing remain in place. Earlier GTK async replay issues are still open release evidence.
- The matched MinGW 13.1 Release replay used 139,360 keys per mode per run, three pairs, on the same host. All eleven output checksums matched; current p95 and p99 maxima were 8.3 µs and 12.0 µs. Isolated no-hook first-render peak RSS was 17.9% higher, with no CPU ticks observed during the short idle samples. Tables, commands and limitations are in `VERIFICATION.md`.
- Reviewed shared palette and engine ownership, bounded synthetic replay, diagnostics allowlist and explicit external-link controls. The desktop has no background network caller or raw hook tracing. MinGW packaging pins the tested hook ABI and includes Qt, libuiohook and word-data notices. Added a hosted Clang ASan/UBSan core lane and an Arch native package build with checksum and layout evidence. The macOS hosted job now checks bundle metadata and link targets. Inspected external PR #7 as docs only and recorded the approved-host procedure in the native Mac guide.

## 2026-12-14 — R15 portable 0.7.0 packaging preflight

- On parent `7235fb7`, set the proposed source and working-tree package version to 0.7.0. CMake records checkout revision, configuration and compiler/Qt versions. The MinGW packaging path checks the executable resource, build ABI, libuiohook hash and pinned dependency revision for candidates. It records the candidate's CTest count, sources and archive checksum. The extraction verifier checks packaged hashes, x64 file headers and disabled capture in the launched build.
- MinGW Release Werror compiled while the source changes were still under review. The development preflight archive contained the Qt Quick imports, Windows and offscreen platform plugins, runtime DLLs and notices. This archive was marked as a working-tree build. A fresh exact-commit build, CTest JUnit report and sanitized extraction check are next. No release upload, install or hook launch occurred.

## 2026-12-14 — R15 extracted candidate and R17 audit checkpoint

- Built exact source `e6a9d34d73352dcf56868409b491aee6a068eece` in a fresh MinGW x64 Qt 6.11.2 Release Werror directory and passed 24/24 CTest suites. The packaged build passed 226/226 checks after extraction into a path with spaces and Unicode. Capture was stopped and disabled for the full check. The local ZIP is `build/rc-e6a9d34/schnellerTyp-e-0.7.0-windows-x64-mingw.zip`, 44,942,196 bytes, SHA-256 `e2cd45e4c514a40d6298a9041a23a246d4511dfbb99fb870f4d38db197dfa6ba`. A 78-image PE scan found no missing imports on this Windows host. It is unsigned. No package was uploaded.
- The hosted [1465e74 PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49378266279) and branch passed all six checks. The first new [7235fb7 PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49379999225) exposed an Ubuntu Clang constexpr step limit on the static German table and a Git ownership check when reading the Arch container mount. Raised only the sanitizer lane's constexpr budget and used a command-local safe.directory for the one verified checkout inside the ephemeral container. No compiler warnings or tests were disabled.
- Updated Windows-first guidance, published version distinctions, portability, proof limits and owner scratch procedures. The known open gates are the expanded positive scores, async GTK ordering, Windows live focus and clean-machine inputs, physical Omarchy/TryOmarchy and macOS registration. Draft #9 continues to target the open PR #8 source. The 0.6.1 source is an ancestor and originally linked worktrees and backup stashes are intact.

## 2026-12-14 — R14 runtime notices and R16 native build evidence

- On the exact [aabdc16 branch run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49381665354), Clang ASan/UBSan passed 16/16 and the Arch makepkg job passed 20/20 tests. Package evidence identifies the versioned native addon, launcher and license files. The 0.7.0-1 package checksum and size are recorded in `VERIFICATION.md`. The macOS 17/17 bundle job confirmed the source and mode IDs and a runner deployment target of 26.0. No native runtime installation or registration occurred.
- Compared runtime-only Windows archives using the same Qt/MinGW deployment flags and support DLLs. Baseline 36,942,634 bytes, workbench 44,744,223 bytes. Confirmed the historical generated language data and notices match the baseline in Git. The toolchain kit carries GPL and GCC exception texts and a separate winpthreads license. The portable script now includes them and checks that the MinGW compiler version and target match the candidate build. The extracted verifier checks the added notices.

## 2026-12-14 — R17 exact portable and native runtime evidence

- The refreshed exact candidate `91551a01adf9606797654f50dc227e3d62b15925` passed 24/24 MinGW Release Werror suites. The packaged build again passed 226/226 isolated checks, with x64 headers, license files and capture-disabled state verified. The ZIP is `build/rc-91551a0/schnellerTyp-e-0.7.0-windows-x64-mingw.zip`, 44,959,888 bytes, SHA-256 `4deb04658d4c851667b5a80959412d91f55f329b096d34f9c720ea3a9809b1be`. The 0.4.0 settings writer, current reader and 0.4.0 rollback reader passed sequentially on a private Unicode-path INI fixture. No Windows registry values were read or changed by that test.
- Downloaded the [e6a9d34 Linux artifact](https://github.com/peteVo/schnellerTyp-e/actions/runs/49380220320). The four-client matrix passed 424/424 with 103/103 for each separate GTK transport mode, 19/19 settings checks and 15/15 rapid dummy password samples for each engine configuration. Older traces still document async reordering; green isolated runs do not close that issue.
- Verified origin master `7c17a22`, PR #8 source and the peeled Linux 0.6.1 tag at `5a82ea1`, and the Windows 0.4.0 tag at `ac32c73`. No release, live hook test, physical Linux run or signing was performed. The exact expanded replay still returns failure for French, Spanish and European positive cases. The campaign remains open for those measurements and the approval-gated physical checks.

## 2026-12-14 — R01 rapid GTK delivery comparison

- On parent `fac83be`, added a focused private GTK 3 Wayland probe for the two recorded failures. It sends a German-layout AltGr address and then sends Ctrl+A immediately before replacement text. The main four-client matrix keeps its separate selection barrier and original assertions. The rapid comparison exercises the addon in async and sync modes and the plain Fcitx keyboard in async mode at 5 ms per key. A failed trial stops the current session and preserves its input trace.
- GTK's async callback queues a copied key back into GDK when Fcitx declines it, while the synchronous path immediately returns the filter result. The copied ignored AltGr event in the saved failing trace follows the later original events. The new comparison checks whether the ordering is also visible without this addon. [Fcitx GTK3 forwarding code](https://github.com/fcitx/fcitx5-gtk/blob/master/gtk3/fcitximcontext.cpp)
- The [portable-source push](https://github.com/peteVo/schnellerTyp-e/actions/runs/49383221060) reached the Linux job timeout while downloading optional recommended packages, including the LibIME language model. CI now names the Wayland and Xorg modules explicitly and skips apt recommendations for the private desktop setup. Existing checks remain in place. The Python script compiles and the workflow parses locally. Docker has no local engine pipe and WSL returns access denied, so this native comparison runs on hosted Ubuntu.

## 2026-12-15 — R01 queued GTK delivery

- The [44e0dc9 PR run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49387335806) passed 424/424 across four desktop clients and 18/18 in each of the three focused 5 ms runs. The simultaneous [push run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49387318739) finished the main matrix and reached its 15-minute job timeout during the independent GTK repeat. Dependency installation completed on both runners. The Linux job now allows 20 minutes for the existing matrix and focused comparisons.
- The saved AltGr failure shows only 1.778 ms from GTK receiving the original `@` to receiving the final Space, although the harness sent the keys 20 ms apart. GTK replayed the `@` 0.539 ms after that Space. The saved Ctrl+A failure shows replay 0.133 ms after the first replacement key. To reproduce the queued delivery, the focused probe can suspend its own GTK scratch editor while the private compositor receives the burst. It resumes the editor before inspecting the final field. The hosted pipeline compares the same burst with the addon, the plain Fcitx keyboard and synchronous addon delivery. The original paced assertions still run.

## 2026-12-15 — R13 Qt accessibility roles and selection

- On parent `834e3ff`, queried the real Qt accessibility interfaces from the no-hook application. The original Preferences route exposed check-box semantics through the checkable Quick button. The six routes now expose page tabs in a named tab list, with selection bound to the active page. Existing native Quick actions and keyboard bindings remain in use.
- MinGW Release Werror passed 24/24 CTest suites. The accessibility probe verifies the Preferences tab role, name and selection transitions, the preview selector, the raw and read-only composed editors, the language filter and the application executable field. All five standard render profiles passed 234 checks each and the large-text profile passed 258. These checks cover Qt's accessibility tree in offscreen Windows runs. Physical screen-reader and tray tests remain open.

## 2026-12-15 — R13 Qt 6.8 editor accessibility metadata

- The [d446b5f PR run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49550514313) passed the tab checks on Windows Qt 6.8.3. All six smoke profiles failed the composed editor's read-only accessibility check. The shared editor now binds the accessibility interface's editable and read-only flags to the existing control property. Local MinGW Release Werror and all 24 CTest suites passed on Qt 6.11.2. The next hosted run verifies the checked-in metadata on Qt 6.8.3.

## 2026-12-15 — R01 Fcitx compound commit for AltGr text

- The [d446b5f Linux PR artifact](https://github.com/peteVo/schnellerTyp-e/actions/runs/49550514313) passed the three rapid comparisons at 18/18 each and the three queued comparisons at 6/6 each. Its full matrix showed `für  €` in Qt Wayland for `für € ` and `mananamana@na ` in synchronous GTK Wayland for `manana@manana `. In the GTK trace the original `@` arrived ahead of later `m`, `a`, `n`, `a` events. The forwarded `@` with Fcitx's ignored flag then arrived after those events. This path can also occur during synchronous processing. [Fcitx pending-event forwarding](https://github.com/fcitx/fcitx5/blob/master/src/lib/fcitx/instance.cpp)
- The native addon now puts the resolved AltGr character into the same commit when its composition would otherwise commit nonempty text and leave a printable key unhandled. The guard excludes command chords, modifier presses, releases and sensitive contexts. A printable key with no pending text remains on its existing path. The shared engines keep their existing literal-token and non-Fcitx behavior. Adapter tests check exact commit boundaries, the literal address suffix, shortcut forwarding and sensitive bypass. Native compilation and private client replay are queued on Ubuntu and Arch. Ctrl+A delivery with the plain Fcitx keyboard remains a separate investigation.

## 2026-12-15 — R11 independent held-out freeze

- On `3bb8c6b`, froze 1,803 synthetic cases in four `holdout-070-*.tsv` files before any scoring. Independent pairwise prose contributes 160 German, 160 French and 158 Spanish positive cases. The European profile has 108 combined passages. Each pairwise set has 176 literals, 55 ambiguous forms and 32 each for disabled-language and Escape recovery. Checked UTF-8, unique inputs within each profile, column consistency and normalized SHA-256. The corpus README records sample sharing and exact hashes. The historical evaluation files and stable language policy are unchanged.

## 2026-12-15 — R01 Fcitx AltGr between spaces

- The Qt Wayland failure types `für € `, so the first Space has already finished the word when the layout resolves `€`. The native commit path now handles resolved AltGr text when the composition requests a commit, including an empty preedit. Application chords, non-text keys, releases, off/literal modes and sensitive fields keep their existing handling. The full desktop matrix already asserts this string. The focused GTK comparison now sends it without waiting between characters and the native test verifies the exact separate `€` commit and trailing Space. Python syntax checked locally. Native CTest and the private matrix must verify the revision on Ubuntu and Arch.

## 2026-12-15 — R11 scoring and R15 refreshed portable evidence

- Scored the frozen `013f631` fixtures for the first time, then reproduced the raw reports exactly with the fresh Win64 Release Werror build. Positives were 135/160 DE, 123/160 FR, 117/158 ES and 67/108 European. All four passed 176/176 literal and all Escape recovery cases. Ambiguity was 53/55, 54/55, 52/55 and 86/91. Spanish preserved 31/32 disabled-language cases and the other profiles preserved all 32. The result strengthens the quality blocker, including legitimate spellings changed in every profile and one disabled-language passage changed by Spanish. The strict replay exits `1` for all four. `VERIFICATION.md` records precision, abstention and partial-conversion counts. No thresholds, fixtures or runtime language policy were changed after scoring.
- Packaged exact `013f631` with Qt 6.11.2 MinGW x64. All 24 CTest suites passed locally. The fresh extracted no-hook app passed 234/234 checks, and 78 PE images resolved 338 package imports, 221 system imports and three API-set imports. The 44,965,308-byte local ZIP is `build/rc-013f631/schnellerTyp-e-0.7.0-windows-x64-mingw.zip`, SHA-256 `4038920a47410f22989650cbce24122f6f36b333bb29a1b879a7a446821b3abb`. MSVC 2022 Qt 6.8.3 also passed the six editor and navigation smoke profiles at `3bb8c6b`. No candidate was uploaded or installed, and no global hook was launched. [Hosted Windows check](https://github.com/peteVo/schnellerTyp-e/actions/runs/49552901622/job/152571652595)

## 2026-12-15 — R01 queued selection regression reproduced

- The [3bb8c6b PR artifact](https://github.com/peteVo/schnellerTyp-e/actions/runs/49552901622) passed the 424/424 full matrix, both 103/103 independent GTK matrices, both 15/15 rapid dummy password comparisons and all three paced 18/18 GTK comparisons. The queued asynchronous addon trial passed the AltGr address and failed the immediate Ctrl+A replacement with `hhôm ` instead of `hôm `. The plain Fcitx asynchronous and addon synchronous queued controls both passed 6/6 in the same run.
- The failed CTRL+A event arrived at 866002712 µs. The first original `h` followed at 866002991 µs, and the ignored copy of CTRL+A arrived at 866004049 µs. The trace has no second `h` press. The GTK module can commit its visible preedit during input-context reset. The queued test now records timestamped changes to selection, preedit length and committed length on its normal synthetic field to identify how the extra character enters the document. It preserves the exact assertions and the toolkit controls. The general selection failure remains a release blocker. [GTK module source](https://github.com/fcitx/fcitx5-gtk/blob/master/gtk3/fcitximcontext.cpp)

| Priority | Scenario | Evidence and disposition |
| --- | --- | --- |
| P0 | GTK reorders queued shortcut and typing | Reproduced above. This is separate from the layout-resolved AltGr character commit. |
| P0 | Windows target changes and guarded fields | Synthetic delivery tests cover changed focus, unavailable or higher-integrity targets, known native password controls and partial delivery. Owner-approved scratch execution is pending. |
| P1 | First launch, invalid saved profile, duplicate launch, exit and persistence | The local 24-suite run covers default-profile recovery, capture-disabled retry, forwarding a second launch to the original instance, private settings and no-tray close. The isolated 0.4.0 fixture covers upgrade and rollback. |
| P1 | Fcitx service unavailable or write unconfirmed | The native settings probe passes 19 checks against the private daemon. The controller's disconnected state test remains separate from a real host service restart. |
| P2 | Wrong accent or malformed rendering | The independent quality scores are open. Windows light/dark and text-scale checks verify the available glyphs and selection contrast. |

- GitHub issue search returned no open repository issues and PR #9 had no submitted reviews. PR #8 remains open on the published Linux source. Live owner gates remain listed in `PLATFORMS.md`.

## 2026-12-15 — R03 and R13 scroll affordance and page navigation

- Reviewed the actual 14-point Windows Preferences and light Languages screenshots. Selectors now reserve the Qt indicator width and label spacing. The Workbench pages share a Qt ScrollView that shows its vertical scrollbar as soon as the content overflows. Keyboard focus still scrolls relevant controls into view. The page tab list now uses directional keys for the current layout, with Home and End at the endpoints. Space, Tab and the confirmation dialog's Escape keep their existing behavior.
- MinGW Release Werror passed 24/24 suites. Five standard profiles passed 243/243 checks each and the large-text profile passed 267/267. The real-window harness covers selector label spacing, scrollbar position and height at minimum size, tab selection and focus in the rail and grid, and dismissal and confirmation using the keyboard. Reviewed the corrected dark minimum Preferences and light normal Languages renders. Physical accessibility and native tray checks remain open.

## 2026-12-15 — R01 GTK trace build correction and held-out baseline comparison

- Hosted Ubuntu rejected the trace-only selection callback at `25855d4`. `G_CALLBACK` treated the comma in a two-variable declaration inside the lambda as a macro argument separator. The callback now declares the two positions separately. This changes neither the scratch assertions nor addon code. The amended source needs the hosted native build.
- Built the replay executable from the saved exact R00 source `b93af62` in the same MinGW kit and ran the already-frozen holdout. The R11 changes fixed `etude` after `-n` in French and European, and `quiza` after `--match` in Spanish and European. The comparison found no other output differences. Independent positive recall and missed ambiguity remain at the recorded levels.

## 2026-12-15 — R13 System colors and R15 packaged Workbench

- The no-hook harness now renders every page and the confirmation dialog in a deterministic high-contrast system palette. The private palette uses white text and yellow selection and focus on black. Reviewed the minimum Typing page and confirmation. Added checks for the pressed state before activating Clear and the disabled state after clearing. The first run exposed a missing accessible name on the custom shared button. The button now explicitly publishes its visible label while action-specific names can override it. The corrected MinGW Release Werror run passed 25/25, with 245 checks per standard profile, 269 for large text and 247 for System colors. No OS contrast preference or screen reader was changed.
- The exact `96aea6c` Windows ZIP passed 24/24 build suites and 243/243 checks after clean extraction on this host. Verified 78 PE images and no missing imports. Local path `build/rc-96aea6c/schnellerTyp-e-0.7.0-windows-x64-mingw.zip`, 44,963,170 bytes, SHA-256 `5b7fa7194882ff776a7cdabe8aa406c24aada85b38cc1f22c0a4a6bcc4cb9c25`. Its simultaneous hosted Linux test build failed on the GTK probe macro and was corrected in `3439e10`. The Windows archive identifies its own exact source. No candidate was uploaded or installed.
- Both [aca9f04 PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49554172325) and [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49554161403) checks passed 8/8. The PR artifact confirms 424/424 across four desktop clients, 103/103 per separate GTK matrix, 19/19 real-widget checks, both 15/15 rapid dummy password comparisons, all three 24/24 paced GTK comparisons and all three 8/8 queued comparisons. This run did not reproduce the earlier asynchronous Ctrl+A duplication. Original traces remain in the verification record.
- Confirmed [PR #7](https://github.com/peteVo/schnellerTyp-e/pull/7) remains open at `d2e5bdc` and changes only `VERIFICATION.md` and `docs/DEVELOPMENT-LOG.md`. Its reported registration gap remains documented alongside the separate hosted native bundle checks. The external fork and workflow permissions were unchanged.

## 2026-12-15 — R10 native settings with unavailable controller

- The native Widgets probe continues to test the live private addon first. It then starts a second offscreen settings process pointed at a nonexistent socket under the private desktop's temporary runtime directory. The new checks require a visible connection error, disabled native write controls, an unconfirmed source and working offline practice. The normal daemon and desktop are left running. The CI artifact retains an unavailable-state screenshot alongside the existing confirmed-state screenshot. Python syntax and workflow structure were checked locally. Native build, probe and screenshot review are pending on Ubuntu.

## 2026-12-15 — R01 GTK preedit duplication and Arch comparison

- The [3439e10 PR run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49556537899) again passed the 424/424 full matrix and reproduced queued Ctrl+A duplication. This time the widget showed `hôhôm ` instead of `hôm `. GTK received the first replacement keys after the original Ctrl+A and exposed a two-character preedit. After the ignored Ctrl+A copy at 694539096 µs, the normal field briefly grew from 14 to 16 characters, and the preedit cleared at 694539318 µs. A subsequent three-character preedit led to the four-character `hôm ` engine commit and the six-character final result. There was one original press per replacement character. The Ubuntu runner used GTK 3.24.41, Fcitx 5.1.7 and the GTK module 5.1.1. That module commits its current preedit locally when resetting the input context. [GTK module 5.1.1 source](https://raw.githubusercontent.com/fcitx/fcitx5-gtk/5.1.1/gtk3/fcitximcontext.cpp)
- The first `@` and the spaced `€` both passed that queued trial. Both plain-keyboard async and addon sync queued controls passed 8/8. The [same-source branch run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49556526617) passed every job. Release still requires a safe resolution or explicit disposition for the general GTK ordering failure. Consuming Ctrl+A inside the addon would break application selection, and dropping preedit on each toolkit reset would change focus and commit behavior.
- Added the three bounded queued comparisons to the disposable Arch package job after its original package check. It builds the existing probes as an unprivileged user, stages the addon to a private directory and records versions plus scratch traces. The explicit GTK-only selection now has no Chromium or browser debug client dependency. The runner commands retain the original Ubuntu assertions. The workflow parsed locally and the Python harness compiled. Hosted comparison is pending.

## 2026-12-15 — R14 and R15 current exact Windows candidate

- Built `55ffaadad2918e9f2394ce6b47dea84f4ae13278` in a fresh MinGW x64 Qt 6.11.2 Werror directory with the Windows scratch executable compiled. All 25 CTest suites passed. `build/rc-55ffaad/schnellerTyp-e-0.7.0-windows-x64-mingw.zip` is 44,966,762 bytes, SHA-256 `e769deecdeec26924b91c184cd5f244f1ccfb0c316da956e72dd65c478a17a7f`. Sanitized extraction passed 245/245 checks with capture stopped. All 78 x64 images passed the import scan and the manifest identifies the exact revision. No live hook or clean-machine execution occurred.
- Replayed both the independent quality corpus and all eleven performance profiles from the fresh build. The independent misses matched `013f631` byte for byte. Three repeated paired performance runs matched every R00 checksum and found no increase in the four legacy medians. Maximum p95/p99 medians were 8.7/13.1 µs, measured in the hidden experiment. This covers core processing only.
- Reviewed the candidate diff for bundled assets and diagnostics. The frequency and sharp-S tables are byte-identical to the published Linux source in Git, and all three frequency-generator fixtures pass. The archive carries Qt, GCC, winpthreads, libuiohook and language data notices. The real UI smoke still rejects non-local diagnostic export and excludes its seeded app and literal-word canaries. No generated screenshot, binary or ZIP is tracked. Physical gates remain open.

## 2026-12-15 — R01 Arch private compositor launch

- Both `c2a124b` Arch runners built the package and probes, then hit `PermissionError: [Errno 1] Operation not permitted: 'sway'` before sending any input. The Arch compositor binary requests file capabilities unavailable to the unprivileged container process. CI now runs a separate copy of the binary without file capabilities for the headless comparison, and records the capability metadata of the original and the copy. The installed container binary and runner permissions are untouched. The comparison remains pending. [Failed Arch runner](https://github.com/peteVo/schnellerTyp-e/actions/runs/49559472078) · [Headless Sway capability report](https://github.com/swaywm/sway/issues/9192)

## 2026-12-15 — R06 and R07 retry after a settings write failure

- Reproduced three failures in the private INI test by putting a regular file where Qt needed its settings directory, attempting a save, removing the obstruction, and retrying through the same Settings object. Qt reports the first error for each QSettings instance, so appearance, language options and application rules all continued to report failure after repair. [QSettings status contract](https://doc.qt.io/qt-6/qsettings.html#status)
- The three checked save paths now share a fresh Qt writer for each attempt, using the same scope and backend. The writer confirms the changed keys and restores the previous primary values on failure without replacing a value it no longer sees as its own. The private fixture confirms same-object retry and read-back for all three settings groups. A separate malformed entry in the edited INI section returns failure and preserves the fixture bytes. The local Win64 Release Werror run passed 25/25 suites, including 52 native settings assertions. No Registry or actual profile was edited by the tests.

## 2026-12-15 — R10 native rendering review and Arch comparison results

- Both `55ffaad` workflows passed all eight jobs. The downloaded Ubuntu artifact contains 19/19 checks against the live private addon and 5/5 checks against an unavailable private controller. The unavailable screenshot shows the connection error and disabled write controls alongside working practice. The confirmed-state screenshot exposed light alternating rows in the dark Setup table. The Widgets stylesheet now uses the theme surface for alternate rows. The private probe checks a rendered row pixel as well as retaining the screenshot. Native verification of the new row colors is pending. [Ubuntu artifact](https://github.com/peteVo/schnellerTyp-e/actions/runs/49558117334)
- The `0ba3aa0` Arch package and each of its three queued comparisons passed on both branch and PR, at 8/8 per comparison. The artifacts record Fcitx 5.1.25, Fcitx GTK 5.1.8, GTK 3.24.52 and Sway 1.12. The same branch's Ubuntu GTK 5.1.1 comparison still produced `hômhôm ` where `hôm ` was expected. These runs establish a versioned reproduction and a passing Arch comparison. Physical Omarchy and the Ubuntu ordering fault remain open. [Arch PR artifact](https://github.com/peteVo/schnellerTyp-e/actions/runs/49560273873) · [Ubuntu branch trace](https://github.com/peteVo/schnellerTyp-e/actions/runs/49560258892)

## 2026-12-15 — R06 and R07 scoped immediate preferences

- Starting at `dd39e30`, the isolated light smoke failed “pausing preserves unrelated preferences”. A newer personal-word setting was overwritten with the controller’s stale copy. Changing profiles, changing a single language option and quitting used the same full-profile rewrite. Removed that write on quit. Desktop changes now save just edited keys and retain the latest pending values in memory if verification fails. Pause still takes effect. The tray reports unsaved preferences and the window offers a keyboard-accessible retry. Invalid stored Telex/VNI and Boolean options use their established defaults without rewriting unrelated keys.
- MinGW x64 Qt 6.11.2 Release Werror in `build/desktop-review` passed 25/25 suites with 55 native settings checks. The offscreen smoke passed 254 checks per standard profile, 278 with large text and 256 with System colors. Reviewed minimum-size light and large dark error screenshots. Space retried the save in the private profile and cleared the warning after read-back. No hook or system tray was launched.
- Before these edits, `dd39e30dbfcaaff78ea68918dbf666ef99c0e55a` passed 25/25 in its own fresh build. The extracted ZIP at `build/rc-dd39e30/schnellerTyp-e-0.7.0-windows-x64-mingw.zip` passed 245/245, capture stopped, 44,967,149 bytes, SHA-256 `5e0dc5038753b5d8dfe3d859e189f0a0286555ab88b73a8695836bacff9fbd1f`. All 78 PE files resolved 338 packaged, 221 Windows and three API-set imports. Repackage after the session changes. Both hosted native widget steps failed and Arch reproduced delayed Ctrl+A. Inspect those artifacts next.

## 2026-12-15 — R01 and R10 native failure review

- Both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49630648124) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49630666356) Ubuntu logs at `dd39e30` report “FAIL dark setup alternates rows with the theme surface”. The PR artifact shows 19/20 live widget checks. The unavailable probe was skipped after the failure. The 424 desktop checks, two 103-case GTK runs, both 15-case rapid password comparisons, three 24-case rapid and three 8-case queued comparisons passed.
- The downloaded Setup screenshot shows a dark alternate row. A separate offscreen Qt 6.11.2 fixture using the same tree and stylesheet reproduced the discrepancy after switching from light to dark. The window still reported light `#E4E9D8` while the actual pixel and tree palette were dark `#26392F`. Removing the previous stylesheet before applying the new palette made all three values agree. The private probe now also checks explicit light and dark tokens. Hosted rerun pending on the change following `01c575f`.
- The Arch PR artifact disproves a version-only fix. With GTK frontend 5.1.8, the second queued Ctrl+A replacement appended `hôm ` to the marker. The trace shows edit at 187636231 µs and replayed Ctrl+A at 187636292 µs. Plain and synchronous controls each passed 8/8. See [reproduction and handoff](../VERIFICATION.md#queued-gtk-shortcut-reproduction). No live user input or desktop configuration was involved.

## 2026-12-15 — R05 and R10 private practice drafts

- At `a4ba26c` the native window truncated the raw editor to 4,096 UTF-16 units and could split a supplementary character. Loading an example also replaced an edited draft immediately. The editor now preserves the draft, selection and cursor while the shared replay limits the result. Loading over text requires confirmation with Cancel as the default. Both editors support Tab traversal.
- Compiled the updated widget probe with MinGW Qt 6.11.2 and warnings as errors. An isolated offscreen fixture built from the practice widget code and the shared French engine passed four checks covering long text with an emoji at the cutoff, cancel, replace and Tab/input-method attributes. This fixture omits Fcitx. Native private D-Bus checks must still pass in Actions.

## 2026-12-15 — R05 shared practice commands

- Based on `8607272`, Qt Quick and native Widgets now apply Escape and UndoComposition through the active practice engine. The bounded result and current engine live only in the practice session. Editing raw keys or changing the profile starts a new replay. Unsupported modes hide both commands, and truncated drafts disable both. The original editor stays unchanged. No desktop injection or clipboard access was used in verification.
- Windows MinGW Release Werror passed 25/25. Standard offscreen runs passed 261 checks each, large text 285 and System colors 263. Reviewed the 920×720 light layout and 1024×768 large dark text. The synthetic keyboard test exercised Automatic `hoom` after a Unicode line, Escape to raw, undo back to `hôm`, a committed-word boundary and an over-limit draft. The isolated Widgets fixture passed six checks including both French commands. Hosted native checks remain pending.
- [Arch at 8607272](https://github.com/peteVo/schnellerTyp-e/actions/runs/49634832140/job/152865519342) passed package CTest 20/20 but the asynchronous queued comparison returned `hhôm `. [Draft PR #9](https://github.com/peteVo/schnellerTyp-e/pull/9) now includes the reproduction and version evidence.

## 2026-12-15 — R04 and R13 detached menu verification

- With the production QMenu built separately from icon registration on `38c0051`, the first offscreen test failed “settings selection updates the exclusive tray checkmark”. Blocking action signals also blocked Qt's QActionGroup update. Check state now propagates to the group and native menu. Only user activation triggers selection. The menu uses the shared mode descriptor for grouping and escapes mnemonic characters in custom labels.
- MinGW Qt 6.11.2 Release Werror CTest passed 25/25. Standard profiles passed 281/281, large text 305/305 and System colors 283/283. The probe activated all 11 listed profiles including the custom example, changed the cycle shortcut, paused and resumed without capture, simulated tray availability, closed and reopened the actual QML window, then tested Quit in the System colors run. No QSystemTrayIcon was registered. Physical Windows taskbar visibility and scaling remain owner checks.
- [PR at a4ba26c](https://github.com/peteVo/schnellerTyp-e/actions/runs/49634041330) passed all eight jobs, including 21/21 live and 5/5 unavailable native widget checks after the palette fix. Its branch Arch queued comparison returned `hohôm `, so the GTK issue is still open.

## 2026-12-15 — R09 layout reload and shortcut replay

- On parent `4943795` the isolated test failed “layout reload drops removed overrides”. The loader now prepares a fresh map before one locked swap, including when the last file disappears. A concurrent replay covered 10,000 lookups against 1,000 swaps and restores. The desktop probe checked the temporary Y/Z override, Caps Lock and removal.
- Shortcut replay now requires both modifier presses in the current context, checks the active mask, rejects extra modifiers and reserves right Alt for AltGr. The Windows adapter checks the target again on release. The preferences and README describe the left Alt convention.
- MinGW Qt 6.11.2 Release Werror CTest passed 25/25 with 286 standard checks per profile, 310 large text, 288 System colors, 55 native settings checks and zero delivery replay failures. No hook or live key injection. Interactive scratch delivery remains gated. Both Arch jobs at `38c0051` passed. Ubuntu checks are running. Next review shared navigation cues and hosted Widgets evidence.

## 2026-12-15 — R03, R10 and R13 navigation artwork

- On parent `26c8d14` the two settings surfaces now use original shared vector paths and their own selected and normal text colors. Each page retains its visible tab label and accessible name. Quick loads local images at display scale. Widgets rebuilds normal and selected pixmaps at theme changes.
- The first 100% run passed its assertions but logged a QML binding loop on `sourceSize.height`. A single size binding fixed it. Release Werror CTest passed 25/25 with no QML warnings, 316 checks per standard profile, 340 large text and 318 System colors. Checks cover six paths at 16, 20, 24 and 32 pixels. Reviewed the 920×720 light and high-contrast rail, 640×560 large dark tabs and 125% Languages page. Next verify native icons and inspect hosted screenshots.
- Both [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49635738355) and [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49635716910) at `38c0051` passed eight jobs each including both Arch probes. Ubuntu branch verified 20 CTest suites, 27 live widget checks including real practice commands and 5 unavailable checks. Intermittent GTK selection ordering remains open.

## 2026-12-15 — R06 and R07 staged edits

- With two writers in a private profile on parent `2aac363`, four new assertions failed. Apply overwrote newer saved words and rules, and Discard did not restore the latest list. Both Apply paths now refresh and check the edit baseline before a write. A conflict keeps the draft and offers Discard to reload. This detects changes already visible at preflight, without claiming isolation against simultaneous external writes.
- Release Werror CTest passed 25/25. The standard Quick profiles passed 334 checks each, large text 358, System colors 336. Tested dirty navigation, Unicode filtering, Undo after cancelling removal, keyboard selection and cancellation/confirmation of rule deletion. No host settings or clipboard access.
- At `26c8d14` both Arch queued checks reproduced the GTK issue ([PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49638013069/job/152876896801) returned `hômhôm ` and [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49637999546/job/152876849619) returned `hôhôm `). Both Arch jobs at `2aac363` passed. Keep the intermittent release gate open. Next audit native setup repair failure recovery and Windows readiness guidance.

## 2026-12-16 — R01, R03 and R08 repair rollback

- Rechecked origin and both draft PRs. Parent `5051aed` matched the local branch and draft #9. #8 is open at `5a82ea1`, master unchanged. Both stashes and all four worktrees remain intact. [PR checks](https://github.com/peteVo/schnellerTyp-e/actions/runs/49640116241) passed 8/8. [Branch Arch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49640099395/job/152884400679) returned `replace 12345 hôm ` after queued Ctrl+A. At `2aac363`, Ubuntu reported 32 live widget checks and five disconnected checks passing. Reviewed the confirmed and unavailable captures and compact light practice preview. The selected tab icon and text use matching ink.
- Moved setup file repair out of diagnostics. Both files are preflighted before mutation, changed originals backed up and verified, writes read back, and a failed second write triggers checked rollback. The preview names the files and flags. Repair and Undo default to Cancel. Undo verifies digests before touching either file. It lasts for the window lifetime. No host files or services touched.
- The Qt Core file test passed 12 checks, including a sharing lock on the second synthetic file forcing rollback of the first, backup tampering and subsequent edits. Initial CTest 25/26 failed `mode persistence` once at 125%. Retained the failure log locally. Three bounded repeats at that scale and four isolated 600-write mode cycles had zero failures. Cause unproven. Added separate assertions for controller selection, save acknowledgement and a new reader, keeping the original check. Full Qt 6.11.2 MinGW Release Werror then passed 26/26, including 367 checks per standard display, 369 System colors and 391 large text. Next verify native repair controls with the private hosted addon and review first-use guidance.

## 2026-12-16 — R04 and R08 first launch and capture guidance

- On `c98f5f0` the Quick workbench only opened automatically without a tray. An empty settings profile now opens the real Typing page even with a tray. Existing profiles keep the normal tray behavior. Quick start is optional, can be reopened and routes to the mode shortcut and Diagnostics. The header offers Pause or Resume only for a running hook, and an eligible stopped or failed session links to recovery. No-hook launches cannot offer a capture action.
- Diagnostics shows the running build, source, default mode, actual adapter and Windows limitations. The first-launch smoke uses a separate fresh profile. It passed 11 checks covering Auto, real composed sample, keyboard hide/reopen, both routes, disabled capture and unchanged settings during navigation. Existing invalid-profile coverage still runs in all seven other configurations.
- MinGW Qt 6.11.2 Werror CTest passed 27/27 (368 checks per standard display, 392 large text, 370 System colors and 57 native settings checks). Self-reviewed 920×720 first use, dark Diagnostics and 640×560 large text. No physical tray or live capture test. Both Arch jobs for the parent passed. Next inspect native repair evidence, finish the acceptance review and rebuild the portable candidate.

## 2026-12-16 — R08, R14–R16 Windows deployment and native settings

- At parent `5cdcee13b060ad1b70b81af2327e306889538eab` both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49871263131) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49871284617) passed 8/8. Ubuntu passed 21/21 CTest, 424/424 across four clients, 103/103 per separate GTK matrix, 37 live settings checks including repair and Undo, five disconnected checks, both rapid dummy-password comparisons 15/15 and all six focused GTK runs. The intermittent queued shortcut P0 remains open. Earlier [Ubuntu failure](https://github.com/peteVo/schnellerTyp-e/actions/runs/49869979237/job/153677273578).
- MinGW parent passed 27/27 and 368 checks after extracting the 45,046,175-byte ZIP under `build/rc-5cdcee1` (SHA-256 `6163d0ad3494612b1cc54372d752705671e9b63fdc9ef8321adf026ed03530c6`). Supersede its outdated tray instructions. Retired MSVC packaging steps that removed previous output and user logs, ran an unrestricted smoke and recommended security overrides. Both kits now share isolated checks, license staging, manifest, complete CTest validation and extraction verification.
- Built pinned libuiohook from clean source with MSVC 19.52, SDK 10.0.26100.0. Local Qt 6.11.2 Werror failed with C2220/C4702 in qmetatype.h:502 and qvariant.h:723,728. A keep-going rebuild isolated two generated QML files. Restricted the exception to those two Release compilations on this kit. Verified two matching Ninja flags, 27/27 CTest and 368 isolated staged checks after correcting a GNU-only DLL name. Initial MSVC development import scan resolved all 86 images. Limited CRT files to the five imported by this build. The report guard accepted the complete XML and rejected partial, skipped, stale and renamed-test samples. Both development packages compressed successfully.
- Next rebuild both clean committed candidates, extract, inspect imports and record hashes. No capture, installation, signing or external distribution. Physical and language gates unchanged.

## 2026-12-16 — R15 shared-reader archive fix

- Fresh x64 MinGW and MSVC Release builds of `6c679c5` each passed 27/27 CTest and 368 staged checks. MSVC packaging succeeded. MinGW failed in PowerShell ZipArchiveHelper with a sharing violation on the staged executable. Reproduced the exclusive read failure using a separate read-only handle. ZipFile succeeded with that handle held open. Switched shared packaging to the verified operation.
- Both extracted applications passed 368/368 with capture stopped. All 78 GNU and 82 MSVC PE images resolved their static imports. Paths and SHA-256 values are in VERIFICATION.md. [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49874562147) logs verify 21/21 Arch, macOS 18/18 and sanitizers 16/16. Next check remaining jobs and restrict startup logs to nonpersonal diagnostic information.

## 2026-12-16 — R01 and R14 private startup diagnostics

- At parent `6a6dcf2` the new isolated child-process test failed with a synthetic private marker in startup output. Only the primary instance now opens the log. Removed custom file and mode names, config paths, shortcut events, exception text and arbitrary Qt messages. Retained stages, severity and crash locations. Smoke still uses Qt's stderr handler and private storage.
- The MSVC run then returned 8 because the exit marker reached stderr only. The secure CRT open denied sharing with the Qt writer. A Unicode shared append handle fixed both kits. Full MinGW and MSVC Release Werror CTest each passed 28/28, including private path and message canaries, duplicate launch and no-hook app checks.
- [Arch PR job](https://github.com/peteVo/schnellerTyp-e/actions/runs/49875669274/job/153697490468) reproduced queued GTK replacement `hhôm ` at the parent. Keep this release blocker and both control comparisons. Next check mouse navigation and Unicode editing at all display scales.

## 2026-12-16 — R05, R06 and R13 language details and interactions

- Parent `c670088` [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49876729925/job/153701242125) reproduced queued `hômhôm `. The [PR Arch job](https://github.com/peteVo/schnellerTyp-e/actions/runs/49876742499/job/153701276217) passed. At `6c679c5` the [branch Ubuntu](https://github.com/peteVo/schnellerTyp-e/actions/runs/49874545777/job/153693496476) recorded `hôhôm ` after 424/424, 42 settings and both rapid password comparisons passed. No change to those gates.
- Languages shows selected and active states, configured keys and real engine results. Automatic opens its shared literal words and explains ambiguous conversions. Previously European could open an unrelated standalone language. Reset confirms the exact language captured when opening. Tested Spanish restoration, prefix and scoped reset, Escape, French preservation and mode independence. Personal lists stay within the local editor without file transfer. Fixed shortcuts are separate from configurable cycling.
- MinGW and MSVC Release Werror each passed 28/28. Standard profiles passed 408 checks, large text 432, System colors 410. Verified all six tabs with pointer events via the local Quick window at four sizes. Only the [offscreen platform](https://github.com/qt/qtbase/blob/v6.11.2/src/plugins/platforms/offscreen/qoffscreenintegration.h) uses the test paste path with Qt's [process-local clipboard](https://github.com/qt/qtbase/blob/v6.11.2/src/gui/kernel/qplatformclipboard.cpp). Verified synthetic Unicode selection replacement, explicit copy, newline, caret and preaccented replay. No OS input, desktop clipboard or global hook. Self-reviewed 820×740 large dark language examples, 920×720 light practice and 640×560 dark confirmation. Next check Caps Lock tracking across paused and bypassed Windows events.

## 2026-12-16 — R09 Caps Lock and failed delivery

- On `b59fd24` the Windows Caps Lock toggle ran after the disabled and ineligible-target returns and toggled again on repeat. The mapper now observes press/release edges outside text processing. Hook startup initializes both the toggle and held state. The generic hook path uses the same edge logic. Failure in the Windows engine or queued delivery now clears running state before invalidating edits. Dispatch and enqueue require a running service so toggling a preference cannot resume a failed hook.
- MinGW and MSVC Release Werror each passed 28/28. Synthetic checks covered repeated lock downs, Shift inversion, layout replacement, starting with the key held, subsequent complete press and an enabled preference on a stopped service. No global hook or real input. Physical Caps Lock, other desktop transitions and restart remain owner gates. Next build exact candidates and audit the current acceptance matrix.

## 2026-12-17 — R01, R13 and R16 pointer delivery and tray diagnostics

- At `b9b013281f50b4a80ff45b8c3ac3179984a57b0b` core Release passed 16/16 and the four hash-verified independent language runs still exited 1 with the recorded misses. MSVC Release passed 28/28 and the 50,233,008-byte archive in `build/rc-msvc-b9b0132` passed 408 checks after extraction (SHA-256 `dc333afaa32fe8fad52538c0295bacd3cc8c9b72f7652f7f16a8850564ed161e`). MinGW packaging stopped at 27/28. System colors failed the combined tray resume assertion while capture remained stopped. The trace has two refreshes, consistent with an unsaved preference. Kept the failed report and split the assertion into five checks including readback.
- Both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/49879430044/job/153710723657) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49879447291/job/153710784760) Windows jobs reported exactly 24 pointer failures on each of seven profiles. [Qt 6.8.3](https://github.com/qt/qtbase/blob/v6.8.3/src/gui/kernel/qevent.cpp#L490-L515) updates the shared device point before detaching, unlike [6.11.2](https://github.com/qt/qtbase/blob/v6.11.2/src/gui/kernel/qevent.cpp#L490-L512). Construct the release only after dispatching the press. The original pressed, released, page and selection assertions remain. Local 6.11.2 MinGW and MSVC each passed 28/28 with 412 checks per standard display, 414 System colors and 436 large text.
- The [Ubuntu branch job](https://github.com/peteVo/schnellerTyp-e/actions/runs/49879430044/job/153710723732) appended `hôm ` after the selection marker. [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/49879447291/job/153710784570) duplicated the word. Next verify hosted Windows, reproduce a transient settings failure and inspect rollback.

## 2026-12-17 — R01 and R07 transient preference writes

- Added a private QSettings backend in `tests/test_native.cpp` to refuse atomic writes after successful preflight. The parent `2c66a5b` failed the transient change and subsequent state checks (2/60). This models a plausible failure behind the two tray refreshes on `b9b0132`. That original report does not prove which filesystem error occurred.
- `Settings::saveValues` now attempts one fresh sync of still-matching pending values after AccessError. Format errors, failed preflight and changed values do not enter this path. Persistent errors still roll back and keep session changes for explicit retry. The fixture checks the file directly, including an unrelated language selection. No host settings or registry changes.
- Built `build/desktop-review` and `build/msvc-dev1` with Release Werror. CTest passed 28/28 on each, including 61/61 native settings checks. Next confirm hosted Qt 6.8 results, recheck native builds and rebuild clean candidates.

## 2026-12-17 — R09 queued extended keys and R13 hosted review

- At `f3274f6912e9bdb5f6100d0fd3079c420a2b2931` both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50011991244) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50012003231) passed 8/8. Qt 6.8.3 Windows passed 28/28 in both, confirming the pointer sequencing correction. Ubuntu logs each show 21/21 native suites, 424/424 clients, 103/103 for each separate GTK matrix, 37 connected and five disconnected settings checks, both 15/15 dummy password runs and all six rapid and queued comparisons. Reviewed the hosted 640×560 connected Setup and 820×740 disconnected Typing screens, plus local normal Languages, wide Typing, large dark text and minimum confirmation. Both [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50011448372/job/154161835000) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50011456304/job/154161861263) at `2c66a5b` appended `hôm ` after the Ctrl+A marker. Keep P0 open.
- Fresh Release Werror Windows core passed 16/16, both desktop kits 28/28, each extracted ZIP 412/412 with capture stopped. All imports resolved in 78 MinGW and 82 MSVC images. Local `build/rc-f3274f6` ZIP SHA-256 `ea932265de9091d9fcdb97fa51620556e2cf0b664504c4385d349d25e4bb6881`, `build/rc-msvc-f3274f6` `7454312b61074ab3c50457003d98a6396421a700225c58b6de16f1dd1be942d5`. The separate System colors test passed three consecutive trials. All four frozen strict profile tests exited 1 with identical summary hashes across all three builds.
- The queued Windows navigation path retained only the virtual key. Preserve the [hook scan code and extended bit](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-kbdllhookstruct) on both [outgoing events](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-keybdinput). The synthetic sender verifies keypad and dedicated Enter and End, Tab, tags and no retry on a partial pair. MinGW and MSVC Release Werror each passed 28/28 after this change. No hook was launched. Live key timing, desktop changes and physical taskbar checks still require an approved scratch session. Next review the original Spanish trace and remaining release gates.

## 2026-12-17 — R01 original Spanish clear sequence

- Compared `b9c169b679f7336c81d6e211c43b8787a02942cd` with the original Linux tag harness. The current main matrix verifies that the GTK field is empty between independent cases. The earlier focused Ctrl+A replacement had no Backspace. Added a separate `--gtk-spanish-clear` replay of the prior compose, undo, Space, Ctrl+A, Backspace, 100 ms pause and full Spanish technical string at the original 20 ms interval. Its queued variant suspends only the private scratch editor through the six-letter first word. No password, live session or system settings involved.
- Ubuntu runs two trials each at the original pace, with queued delivery, with the queued plain keyboard and with synchronous queued addon delivery. Every comparison must pass. Preserved the 424-case and previous focused gates. Windows local Python verified the four command sequences with in-memory senders, argument rejections and resumption after an exception. Parsed YAML and checked Bash syntax and exit propagation by stubbing all four invocations, including one failing control. Native replay awaits hosted Ubuntu. Inspect results and original/replayed event order before drawing conclusions.

## 2026-12-17 — R07, R10 and R14 native rule integrity

- At `905ae34238636b675ce9b26ef76206fc63fe68be`, the added native settings test failed 2/66. Invalid bytes could change IDs during Qt conversion and the editor could accept 128 Unicode rows whose serialized form exceeded the Fcitx parser limit by one byte. Shared serialization now checks lossless UTF-8, control characters, separators, exact profile IDs, row count, ID length and the canonical 65,536-byte limit. The tests cover all isolated invalid single bytes between ASCII letters and a 128-row boundary roundtrip.
- Both local Release Werror kits passed 28/28, including 66/66 native settings checks. Fcitx now only writes rules from an explicit validated change. A malformed stored list cannot be replaced by the chooser's empty fallback. Native settings keeps the controller as source for all rows, blocks editing in this state and explains recovery. Added private addon and connected widget fixtures. Ubuntu and Arch must validate these paths.
- Parent core passed 16/16 and the new independent strict replays still failed identically across core and both desktops. Both clean parent ZIPs passed 412 extracted checks with capture stopped. MinGW SHA-256 `9cfc1ca64a916d31aa9dc82c3b9f583281458e34fe4fdb7d5f0fb9734ad9cdc1`, MSVC `764111c5fa07ca6442559ec7bab5f843545f803044e87af2ff2bbc86f49a6bd3`. All 160 static import scans passed. Three paired benchmark runs matched all 11 R00 checksums. The highest median p95/p99 was 7.6/10.0 µs in the hidden profile. The private instrumented launch median was 187→205 ms and peak working set 45,512→54,584 KiB (+19.9%). Zero idle CPU ticks over each 2.5-second interval. [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50014703534/job/154172797670) reproduced the append after Ctrl+A. Next inspect the hosted Spanish trace, settings probes and release gates.

## 2026-12-18 — R01, R07–R17 candidate audit

- Reviewed `1a67ed31faaa186bc5ad7794bdada2d9eceacedc` against Linux 0.6.1 and the acceptance checklist. [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50016662466) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50016675026) both passed 7/8 jobs. Ubuntu passed 21 native suites, 424 desktop checks, two 103-case GTK matrices, 39 connected and five offline settings checks, both 15/15 dummy password controls and all six earlier rapid/queued comparisons. Verified protection and recovery of unreadable native rules. Both failed queued Spanish replacement with `example.org` instead of `manana@example.org`. The branch trace shows all seven original presses, seven preedit characters, reset and only then GTK Backspace replay. See [times and owner reproduction](../VERIFICATION.md#spanish-clear-and-missing-input). P0 remains open.
- Windows Release Werror core 16/16, MinGW and MSVC 28/28 each. Each archive passed 412 extracted checks and all static imports resolved. Verified 190 screenshots per kit, token contrast and archive hashes in [verification](../VERIFICATION.md). All four frozen profile replays still exit 1 across all three builds after the bounded rounds. All 176 literal cases per profile passed. No thresholds changed.
- Generator tests passed 3/3. Reviewed Clang sanitizer results (16/16), bounded composition and settings tests, privacy fixtures and package notices. Cppcheck 2.14 exhaustive source scan with Qt macro models found no Unix diagnostics and five Windows performance suggestions. The literal editor needs a value snapshot across reload to detect stale edits. Retained the value semantics and recorded the other suggestions (three shared-string getters and member initialization). No suppressions added.
- Next verify the documentation head, rerun native checks and keep draft #9 on #8. Release requires verified GTK ordering and new authorized language work beyond the three rounds. Live scratch, physical tray, accessibility and display behavior, clean Windows, physical Linux and macOS registration remain owner gates. No hook run, system install, external issue or release.

## 2026-12-18 — R09, R14 and R15 Windows delivery self-review

- Parent `ce75bde10765f3675bb1614634403990e3f6a4f5` passed core 16/16 and both Windows kits 28/28. Each extracted candidate passed 412 checks with capture stopped, all 160 PE import scans resolved and each kit produced 190 images. Local ZIP SHA-256 MinGW `3462719039190fbc0ee3d3f9dd3e085627b0bf65f21c55f01683e2fc568cacbc`, MSVC `e606345915e9988ee8ba1c436877fb446dd6f12b22904f3048d73ac121a1e648`. Frozen strict profiles exited 1 with unchanged summaries in all three builds. Both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50307994175) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50308000433) saw GTK failures in Arch and Ubuntu. Arch observed `replace 12345 hôm ` and `hhôm ` respectively. Ubuntu passed 424 cases, 39+5 settings checks and both 15/15 dummy comparisons, but lost `manana` or `manana@` on queued Spanish clear. The Ubuntu PR also duplicated the first letter after Ctrl+A.
- The previous queued key sender failed three new synthetic checks. Shift changes could turn a delayed Delete or Insert into Cut or Paste, or reverse focus and selection commands. Capture Shift with the queued key and cancel the generation on mismatch. The focused MinGW test passed ten consecutive runs. The final asynchronous send still has a race with physical input.
- Restricted the optional probe to the original scratch window, control, thread and process before shortcut handling and pass-through queuing. Submit each command as one balanced batch and abort on detected focus loss, child exit or first failed sample. Never print field contents. Fake sender tests cover both Shift directions, all five partial chord lengths, zero delivery, loss of focus before cleanup, extended End and mismatched targets. No live hook or clipboard operation. Resolved an MSVC C4459 name collision in the new test helper.
- Building only `schnellertype_windows_delivery_tests` originally failed with 0xc0000135 because only the app staged libuiohook. The shared runtime dependency now stages it for every consumer. Verified the DLL hash and isolated CTest 1/1 from a fresh MinGW directory without an app executable. Full `ctest --output-on-failure` passed 28/28 with Release Werror in `build/shift-guard` and `build/shift-guard-msvc`. Live timing and focus still need an owner-approved session. Next check hosted builds and improve disabled label contrast seen on the dark Applications screenshot.

## 2026-12-18 — R03 and R13 disabled controls

- On `fc962103ca5c49d5320aae645e89025d3fc4cec7` the real dark Applications screenshot showed faint text on inactive actions. The original 45% control opacity failed four new checks. The first test draft also modified the invalid spelling fixture before its recovery assertion. Moved switch interactions after recovery and retained the assertion unchanged.
- Retro buttons and pickers now use flat frames, the canvas and opaque muted text when disabled. Vietnamese restoration and German capital sharp S explain their prerequisites and preserve the saved check state. The smoke suite checks actual label and frame colors, opacity, contrast of at least 4.5:1, the minimum viewport and re-enabling both switches.
- Rebuilt Release Werror MinGW and MSVC and ran CTest in both shift-guard builds. Each passed 28/28, including 426 standard checks, 450 large-text checks and 428 System colors checks. Verified 204 images per kit. Reviewed the dark Applications page, minimum Typing page and both disabled switches at minimum size, including large dark text. Both parent Arch jobs again failed asynchronous replacement ([branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50310157511/job/155186084739) `hhôm `, [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50310165381/job/155186112234) `replace 12345 hôm `). Next verify the exact head locally and remotely and update #9 with the package hashes, GTK outcomes and outstanding quality and physical gates.

## 2026-12-18 — R04 and R08 service state and recovery

- Parent `5398853146d7b0804605a4b111533fec9b159c95` passed 16/16 core and both desktop kits 28/28. Each extracted archive passed 426 checks with capture stopped. [Verification](../VERIFICATION.md) records hashes, Arch package evidence and GTK source links. [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50311108869) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50311118319) passed 7/8 jobs. Ubuntu kept all 424 matrix checks and both rapid password checks green but lost the Spanish prefix after queued clear (`@example.org` and `mexample.org`). The branch also appended the replacement before GTK replayed Ctrl+A. Both Arch jobs passed this time. The P0 remains open.
- Seven of the first 16 service scenario checks failed. The controller accepted a permission request while starting, and a saved pause hid a failure and pending retry. Give service failures and startup precedence, reject nested and redundant permission requests and refresh queued worker notifications from the latest service state. A no-hook launch has no native request or start action. Only the isolated smoke scenario installs synthetic callbacks before QML registration.
- Fixed MinGW's missing-template-keyword warning in the new color assertion with qvariant_cast. Built Release Werror in `build/shift-guard` and `build/shift-guard-msvc` and ran `ctest --output-on-failure --parallel 2` in each. Both passed 29/29 with 18 service checks, 11 first-use checks and 426 standard, 450 large-text and 428 System colors checks. The real QML and detached menu agreed on status and preserved pause across restart. Neither a system tray nor a native hook ran.
- Next rebuild the pushed revision, verify both ZIPs, frozen scores and Actions, and update draft #9. Physical Windows, Linux and macOS tests still need the owner. Further language changes require approval beyond the bounded rounds.

## 2026-12-18 — R07 and R09 late Windows input after a configuration change

- Parent `3e8fef6c382d85a03ae0da188afbd2b47f626cb6` passed core 16/16 and both Windows kits 29/29. Extracted MinGW and MSVC ZIPs passed 426 checks plus 18 simulated service checks at 125%, 150% and 200% in each. SHA-256 MinGW `9636f090326bee9c5c6ec63549a52dcf068566a0bae06b8ae96449e060dbfd60`, MSVC `911e4722d368115d50d8001759856a4ed87e6ed8429ac93fcc9a92f845675eeb`. The independent profiles still fail with identical results across all three builds. All 160 PE import scans resolved locally.
- [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50363586629) passed 6/8 and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50363596905) passed 7/8. The Arch branch and Ubuntu PR both duplicated `hôm ` after queued Ctrl+A. Both Ubuntu jobs passed 424/424 across four clients, two separate 103-case matrices, 39+5 settings checks and both 15/15 rapid dummy comparisons, but lost part of `manana@example.org` after queued clear. The branch produced `@example.org` and the PR `mana@example.org`. Backspace replay followed preedit clearing by 27 and 114 µs respectively. Retained the original async gates and recorded [reproduction details](../VERIFICATION.md#queued-gtk-shortcut-reproduction). No upstream issue filed.
- Self-review found that Windows acquired the queue generation after layout translation. Splitting out the production target and key handlers let the synthetic test interleave a pause or application rule replacement. Four assertions failed before the guards. The queue accepted submissions while disabled, a stale letter seeded a fresh word on resume or reload, and an old Ctrl+A canceled a newer edit. Capture the generation before translation, check it under the engine lock and invalidate pending edits with their word state. Consistent engine then queue lock order. Tagged events bypass processing and only presses reduce the pending count.
- Focused MinGW replay passed after the fix. Both Release Werror builds in `build/shift-guard` and `build/shift-guard-msvc` passed 29/29 with `ctest --output-on-failure --parallel 2`. Replay also covers queued repeats, synthetic target changes, a password-style transition in place, an inaccessible process and stale injector cancellation. No real input or hook. Delivery can still race a physical change after the final check. Next verify packages and CI on the pushed SHA, update draft #9 and retain the language, GTK ordering and physical gates.

## 2026-12-19 — R01/R10 private GTK 3 dispatch experiment and R11 authorization

- Resumed at `5b782afbb5727cf21f70c8fea7a53b360f52924e`, matching the draft and remote. Both stashes remain. Local core 16/16, both Windows 29/29 and both extracted packages passed. [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50367151158) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50367163572) each passed 7/8. Queued Spanish clear lost letters in both runs (`mana@example.org` and `manan@example.org`). The PR also duplicated `hôm `. All original gates remain required.
- The [5.1.8 GTK frontend](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L630-L641) queues rejected keys again after receiving the async reply. Test direct GTK dispatch in the scratch editor with a live window and matching focused client. Require proof the private module handled async replies. No host install, addon behavior change or global sync. This experiment still needs native results and review of focus, nested event and reset behavior before considering upstream use.
- Verified Bash syntax, parsed the workflow and checked patch application against the pinned source on Windows. Next inspect native logs and compare stock and private traces. The owner authorized further R11 rounds. Freeze fresh cases first. Physical checks and external submissions remain deferred.

## 2026-12-19 — R11 pre-evaluation freeze

- Parent `e97c6c4658737e1f0ea26bd626af68d80caf9974`. Authored 1,795 scenarios across four profiles. Validated TSV shape, exact expectations for unchanged categories, distinct changed positives, unique inputs per file, zero overlap of full inputs with older files and LF SHA-256 hashes. Fixed two overlapping prompts, an identical NFC/NFD pair and uppercase digraph casing before freezing. No evaluation run yet. See tests/quality/README.md for counts and reused material.
- [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50471507459/job/155733418376) passed native 21/21 then returned `hhôm ` after queued delivery. Arch PR passed. Ubuntu comparison pending. Continue on development material and keep both independent sets out of tuning.

## 2026-12-19 — R11 round four, grammatical cues

- Parent `fc0f547c1ed409845a0665efe5ea2c5da0e52457`. Five of nine new assertions failed before the change. Use a single transient category for French subject/auxiliary disambiguation and Spanish nominal stress. No previous text is retained. Scope the change to stable European policies. Leave both Vietnamese-first profiles and the experimental selector unchanged.
- The initial broad pass failed the protected `Je prefere tea.` and `El beisbol` regressions and missed a French participle competing with an English verb. Narrowed the present cue to explicit third-person singular pronouns, protected potential Spanish diphthong variants and weighted grammatical matches. Release MinGW Werror in build/r11-extended passed CTest 16/16 including 228 engine checks. Development positives FR 129→134/152, ES 135→145/157, DE 147/151, European 91→96/105. All four preserved every development literal, ambiguity, disabled and recovery case. Independent evaluation remains sealed for this series.
- Both Arch runs on the parent passed 21/21 then failed queued delivery with `hohôm ` and `hhôm ` respectively. Ubuntu comparison pending. Wordfreq 3.1.1 regenerated the original row counts, but byte verification failed on both Windows CRLF checkouts. Check canonical Git bytes and investigate coverage and context before scoring.

## 2026-12-19 — R01/R10 sequence asynchronous requests across GTK reset

- Parent `1388ff50471c09aa3bedeeb869e1c0a17e89b59b`. Reviewed e97c6c4 [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50471507459/job/155733418307) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50471511744/job/155733431417) logs and private branch desktop traces. Direct GTK dispatch alone failed both runs. Rapid selection replacement yielded `m ` and a single space, Spanish clear yielded `a@example.org` and `na@example.org`. In v4xhkhms selection changed at 720484584 µs, preedit then reached two and cleared at 720485250 before the last letter. A reset triggered by selection can reach the daemon after the next word has begun.
- Revised the pinned test patch to send one asynchronous request per focused context at a time through both filter and snooper routes. Hold the active key across nested GTK delivery. Detach it and release unsent copies on focus loss or finalization. The scratch queue fails the experiment on overflow. Keep sync behavior, all installed frontend gates and all expected outputs unchanged.
- Windows validation passed Bash syntax, git apply --check and GNU patch --dry-run --fuzz=0 on the pinned source. Native results pending. No runtime module installed. R11 frequency work remains separate.

## 2026-12-19 — R11 round five, accented context and long words

- Parent `9e6ade679e058744da22ca46b97c28bbb8571ade`. The two original generator outputs matched the Git blobs exactly after using LF. Pinned LF checkout for just those files. Used matching Python 3.11 and local wordfreq 3.1.1. Increased the bounded supplement for folded keys of at least seven letters. Reviewed the diff against the prior tables, 7,296 added rows, no lost rows, legacy file byte-identical. Updated the notice. Generator --check verified both files. Python fixtures passed 4/4.
- Require strong unopposed evidence for rare words. Existing accented words can provide language evidence without being rewritten. Added French command endings and Spanish stressed vowel evidence with English competition and case guards. Initially three contextual and two orthography assertions failed. MinGW Release Werror in build/r11-extended now passes 16/16 with 240 engine checks. Final fixed positives FR 34/34, ES 43/43, DE 38/38. Earlier French set 35/36 (`au marche` still ambiguous), Spanish 45/45.
- Expanded development positives FR 141/152, ES 146/157, DE 147/151, European 96/105. No changes in the other development categories. Next examine cross-language ties and German compound rendering. Check native serialized GTK results and both Windows kits. All independent scores pending.

## 2026-12-19 — R11 round six, German and European arbitration

- Parent `df204d661d0eac686926d04b33d6c824bafe33b2`. Four new assertions failed before the change. When sharp S lacks independent spelling evidence, retain a separately validated umlaut by recomposing with literal ss. Use the same options and exceptions. Preserve the legacy decision on both Vietnamese-first profiles. Give German title-case nouns more weight after German context when English has no match.
- A strong tie between French and Spanish previously lost context. Preserve the established language if compatible, otherwise consider both for the next word. Keep the veto on competing corrections, including the indistinguishable French and Spanish `La decision` prefixes. No new profile IDs or saved data.
- MinGW Release Werror in build/r11-extended passed 16/16, including 249 engine checks. Development positives German 147→151/151, European 96→101/105. French 141/152 and Spanish 146/157 unchanged. All development literal, ambiguity, recovery and disabled checks passed. Both fc0f547 Ubuntu jobs reproduced Spanish loss under direct dispatch. Await serialized GTK evidence. Next assess remaining confidence and raw-word conflicts before independent evaluation.

## 2026-12-19 — R11 round seven, verb competition and stress

- Parent `42d96bdf6608c4e2401e3042ad000810edd8499b`. Three added assertions failed before the revision. Verify regular French infinitives after avoir and consider dominant long attested accents in context. The first Spanish pass incorrectly changed protected `futbol` and the verb `limite`. Rejected broad relaxation. Require early stress based on following vowel clusters and check for competing infinitives, including subjunctive endings.
- Release MinGW Werror in build/r11-extended passed 16/16, including 254 engine checks. Development positives FR 143/152, ES 149/157, DE 151/151, European 102/105. Other development categories all passed. French and Spanish still fall short. Repeated isolated quotations admit multiple spellings. Identical French and Spanish prefixes can demand different accents before the next word. Avoid guessing from future input, changing committed words or selecting an answer by fixture.
- Documented the stable policy. Lock it for independent comparison. Both 1388ff5 Linux jobs still lost text under direct dispatch. The 42d96bd Arch branch saw `hômhôm `. Serialized dispatch results pending. Draft #9 still targets #8.

## 2026-12-19 — R11 independent scores and R14 work per key

- Locked `c802b793771fea1f4a741650fe33a2d004be78e2` and verified all twelve corpus hashes before paired strict replays. [All independent scores](../VERIFICATION.md#december-19-language-evaluation) remain below at least one original gate per profile. No scoring changes after evaluation. German reached 160/160 new positives but changed nine ambiguous inputs. French gained eleven earlier positives and lost one to a newly attested competing spelling.
- Three matched MinGW 13.1 Release pairs initially showed legacy p50 increases in German (0.1→0.2 µs) and auto-vi-en (0.7→0.9 µs). Skip German exception scans when no digraph can compose. Share one normalized frequency key and finish the already rendered Vietnamese word rather than replaying it. Rebuilt with Werror and passed 16/16 including the 30,000-word audit. All twelve quality reports matched the locked build byte for byte.
- Repeated all eleven profiles against R00 in alternating order, 139,360 keys per mode per run. All checksums matched. Median p50 in µs for vi 0.1→0.1, de 0.2→0.1, auto 1.4→1.1 and auto-vi-en 0.7→0.6. Highest candidate median p95/p99 6.5/9.8 µs, hidden experiment. Timer resolution and load affect short samples. Core only.
- Private serialized GTK at 9e6ade6 passed 24/24 rapid, 24/24 queued Spanish and 103/103 profile checks on both runners. The installed frontend lost the entire prefix through @ in both. Next isolate the pinned version, verify fresh Windows packages and inspect head CI.

## 2026-12-19 — R01/R10 identical-source GTK control

- Parent `aca18a8ec86c36d4227d8ea172ab25af7fed8f7d`. Confirmed serialized callback markers, sync unset, focused field, 24+24+103 results per run and branch ordering in the downloaded 9e6ade6 artifacts. [Trace and reproduction](../VERIFICATION.md#private-gtk-3-frontend-comparison).
- Compare the unchanged pinned 5.1.8 archive after installed Spanish failure to distinguish version from ordering. Same build flags and six queued iterations per scenario. Verify the mapped module in just the private GTK client before synthetic input. Store only the comparison name. Keep the serialized and installed gates, including their failure exit statuses.
- Parsed the workflow, compiled the Python harness and passed Bash syntax, git apply --check and GNU patch dry run with zero fuzz. Next inspect native comparisons, rebuild Windows and finish the exact-head audit. Installed GTK remains a release blocker.

## 2026-12-19 — R01 matched GTK control and R15 Windows refresh

- Parent `f79ac3c3ef9d5d6e2f78d15b9f18c01048aee5cc`. [Matched traces](../VERIFICATION.md#private-gtk-3-frontend-comparison) from both downloaded Ubuntu artifacts show async 5.1.8 losing or duplicating text, serialized 24/24 + 24/24 + 103/103 each, sync unset. Installed Spanish yielded `manan@example.org` and `mañana@example.org`. Both installed Arch jobs retained the marker. Both workflows 6/8. No frontend installed. Add the same unprivileged private comparison on Arch and retain installed failure exit status. YAML and 29 shell steps parsed. Zero-fuzz patch dry run passed.
- Rebuilt Release with Werror, core 16/16 and 29/29 each MinGW and MSVC. All twelve strict reports per build matched c802b79. Both kits passed 25/25 delivery replays. 204 PNGs each. Rechecked unsigned [ZIPs and hashes](../VERIFICATION.md#070-windows-portable-candidate), 426/426 extracted with capture stopped, service simulation at three scales and static imports on 78 + 82 images. No real hook or host changes. Next inspect native Arch evidence and test further offline language hypotheses separately.

## 2026-12-19 — R11 supplementary evaluation freeze

- Parent `a4a201b9ccf6e22b13a12c658512a5bcd6f27827`. Added 68 synthetic cases per stable European profile. Replaced an overlapping recovery word before freezing. Verified category consistency, no repeated full input within each new file and no matches against earlier TSV inputs. Retain all earlier files and targets.
- Checked all 16 LF-normalized hashes and category counts. In scratch copies the new wrapper accepted CRLF, rejected truncated, changed and incomplete data and rejected a duplicate manifest entry. Development-only integration returned 1 for two failures out of four. No replay of the new inputs yet. Next use only development data for noun and verb discrimination and lock before comparison. Arch private build pending.

## 2026-12-19 — R01 Arch frontend build dependency

- Parent `572235cb8e8b7964926533d69db6971d9a4072a5`. The [a4a201b Arch comparison](https://github.com/peteVo/schnellerTyp-e/actions/runs/50498206241/job/155815440035) stopped before testing the private frontend. `GLIB_GENMARSHAL-NOTFOUND: command not found` exited 127. [Arch glib2-devel file list](https://archlinux.org/packages/core/x86_64/glib2-devel/files/) provides the generator. Added it with a preflight only to the container step for the private comparison. Workflow YAML and all 29 Linux shell steps parsed. Verify the hosted build and the resulting traces.

## 2026-12-19 — R11 round eight, word families

- Parent `059851ce953b4bb4f12836a4ea436f8b52c4a464`. With independent inputs frozen at 572235c, audited the pinned dictionary for singular and plural agreement. Require a confidently attested plural with matching stem and accents. Apply in limited French and Spanish contexts. Preserve English competition, sentence and focus boundaries, technical recovery and legacy policies.
- Five of seven new regression checks initially failed including noun versus participle and noun versus verb examples. Final Release MinGW Werror 16/16 and engine 261/261. Development exact positives FR 144/152, ES 150/157, DE 151/151, European 102/105, all other categories perfect. French still one below threshold. No new blind evaluation yet. Next examine case-sensitive evidence for German using the existing CC0 source. The downloaded source SHA-256 matched the generator.

## 2026-12-19 — R11 round nine, casing and shared context

- Parent `0ac56f23d812750ed601ebfec71755e98e878def`. The [059851c Arch job](https://github.com/peteVo/schnellerTyp-e/actions/runs/50498648301/job/155816817732) found the generator and passed all installed and private checks. Downloaded evidence confirmed asynchronous 24/24 + 24/24 + 103/103 with GTK 3.24.52 and Fcitx 5.1.25. Earlier installed corruption remains open.
- Reproduced three German casing failures including `floß` for `floss` and `Raße` for `Rasse`. Generated 16 source-derived case conflicts from the pinned CC0 file. Prior 250,108 bytes and 11,837 entries unchanged. Generator --check passed. Apply to the two stable European policies with German enabled.
- Four of 14 new European development phrases lost context on common cognates. Now 14/14 after letting a close frequency tie preserve established French or Spanish. Neutral, English switches and sentence resets tested. Release MinGW Werror 16/16 and 270/270 engine checks. Same expanded development scores as round eight.
- Lock rounds eight and nine together now. Next replay every frozen group and compare exact transitions to the earlier engine before reporting. No changes to the quality gates.

## 2026-12-19 — R11 round ten, independent architecture experiment

- Locked `d30cb80f6273e9790b420435f22b3bddf920c905` gained seven exact cases over f79ac3c with zero losses across 5,507 scenarios. Two development gains, two German ambiguity gains, two European ambiguity gains and one European positive. Supplementary scores unchanged. Strict 3/16 overall and 0/12 independent. A separate same-prefix audit found 1, 1, 1 and 2 incompatible initial prefixes in FR, ES, DE and European respectively. This explains some uncertainty but does not establish that the thresholds are impossible.
- Pinned public UD r2.15 sources outside the repository. No model in the product. Development backoff raised French exact restorations 2329→2713 but increased unintended changes 9→20, Spanish 2029→2344 and 48→61. The conservative variant reached 2342 and 2072 with no added literal changes on development data. Corrected the experiment to fold Spanish diaeresis separately from German before freezing. Five offline tests passed. Next replay once on the published test partitions and assess regressions separately from the unchanged passage gates.
- Both d30cb80 Qt kits passed 29/29 and both extracted packages passed 426/426. Native CI in progress. Both 059851c private Arch paths passed all 151 checks. The installed PR retained the selection text.

## 2026-12-19 — R09 shared Windows probe replay

- Parent `793898f956b7a0ba090292c1900361ed8e7fd492`. Extracted the interactive inputs and expectations to a shared test header. Compared mode table, cases and mixed stress body against the previous source. No sample changed. No runtime edits.
- Both Qt 6.11.2 Werror kits compiled the opt-in probe. The no-hook CTest ran 25/25 per kit. Each run checked 150 samples plus 20-line stress with immediate and fully queued edits. All 12 configurations exercised with translated keys. Verified the target, generation, queue balance and expected text. No OS delivery, live hook or host changes. Physical checks still deferred.
- The frozen context experiment added one unintended Spanish change in its conservative variant. No experimental data or policy promoted. Next report the comparative evidence and inspect final native CI.

## 2026-12-19 — R11, R14–R17 candidate self-review

- Parent `7dfc9a6277c6839bd3d119009f3a0224a20e8a8f` on feat/retro-workstation. Production source at d30cb80. Draft #9 still targets open #8 at Linux 0.6.1 source 5a82ea1. External macOS #7 untouched. No host configuration, live hook, upstream submission or release.
- [Verification](../VERIFICATION.md#december-19-language-evaluation) compares all 16 strict files against pre-resume 5b782af. Counted 136 gains and one loss across 5,507 scenarios. Only 3/16 gates passed, all development. All three builds matched scores and diagnostics byte for byte. Verified every table row against saved output. No tuning to misses. R11 remains open.
- [Architecture trial](../VERIFICATION.md#alternative-language-models) at 793898f used independent published partitions. The conservative trial reached 626/1016 French, 571/822 Spanish and 940/1118 German. French failed to transfer development gains and Spanish added a literal error. Broader alternatives introduced more unintended changes, including in disabled languages. Rejected these models. Additional changes need new independently validated evidence of better discrimination while preserving raw input. No quota on further productive rounds.
- Three fresh paired benchmark runs, 139,360 keys per mode per run. Ten checksums matched R00. Diffed all 14 European output lines. The single change corrected `a prepare` to `a préparé`. Max median p95/p99 6.5/9.9 µs. Rechecked ZIP checksums, synthetic 25/25 delivery per ABI, 78 and 82 PE imports, staged and extracted 426/426 capture stopped, three scaled service replays per kit and 204 PNGs per kit. Reviewed actual typing, languages, preferences, applications, diagnostics, about, confirmation, badge and native disconnected screens. No new layout issue found. Physical taskbar, input and assistive-technology work is deferred.
- Both d30cb80 workflows passed 7/8. Core 16/16 on all three platforms, Clang sanitizers 16/16, macOS 18/18, Windows 29/29, Arch 21/21. Both Ubuntu artifacts include 424/424, 103/103 twice, two rapid dummy 15/15 checks and serialized 24/24 + 24/24 + 103/103, sync unset. Installed GTK lost the prefix through `manana` on both. [Matched source comparison](../VERIFICATION.md#private-gtk-3-frontend-comparison). A local sanitized report is in ignored build/retro-evidence/gtk3-report-d30cb80.md. The addon has no acknowledgement of GTK applying its queued shortcut. Delivery requires a change in the client frontend and verification of the installed path. Remains P0.
- Refresh the exact documentation head on both kits, inspect its Actions and update #9 with run links, exact SHA, checksums and any changed evidence. Keep the two backup stashes, linked worktrees and the pre-existing untracked file intact. Clean-machine and physical operating-system testing remains deferred.

## 2026-12-19 — R13 compact practice review

- Parent `81d943d69227a8acf4c155817507a7d4067cbbe2`. Refreshed #9 with the local archives and CI. [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50501286503) 7/8 and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50501291177) 6/8. Installed and unmodified private GTK lost the prefix before `@example.org` or `example.org`. Installed Arch PR retained the selection marker. All four serialized tests passed 151/151 each. The installed path and independent language scores remain release blockers.
- A second look at the 640×560 Typing screenshot found the result heading cut off below the raw editor. Short stacked layouts now reserve two lines per editor and grow with content. Both frames and all five practice actions visible in the reviewed standard light and dark screenshots. Enlarged text retains its size and scrolls.
- Initial geometry test failed on six standard fixtures using the text bounding rectangle. Measure the actual layout dimensions and verify room for the text and padding. MinGW and MSVC Qt 6.11.2 Werror each passed 29/29 with 427 standard, 429 system color and 450 enlarged checks. No hooks. Next check queued GTK focus transitions in the private scratch client, then verify the final packages and remote results. Physical gates deferred.

## 2026-12-19 — R01 GTK focus under queued input

- Parent `73b1749c9137f80f1a5b4f9fea072a5f779d0dc3`. Both desktop kits passed 29/29. Branch and PR Linux jobs in progress.
- Added a separate queued Tab comparison to the private module runs. No input queued after Tab. Verify focus before typing again. Check source, destination and return six times. The installed gates and original comparisons are unchanged.
- Python compilation, Bash syntax and local dry control flow passed. The first local test pipe replaced accented literals with question marks. Using Unicode escapes in the temporary driver reproduced the intended values. The driver exercised 24 assertions and rejected duplication, wrong-field output, absent focus transfer and three invalid option combinations. No native GTK on this Windows host. Next inspect native artifacts for actual outcomes and retain failures. Language and installed delivery gates remain open.

## 2026-12-19 — R11 disabled-language controls

- Parent `e9e733311d22f088005847038ab2ecf5de0c78d0`. The external UD development comparison showed 162 unwanted edits to Spanish words in French mode and 105 in the reverse direction. Using existing tables as negative evidence on the preceding word and the current spelling would have prevented 63 and 30 edits respectively, without losing an enabled restoration in this two-word development sample. No new runtime data.
- Freeze 80 new scenarios before implementing this hypothesis. Verified all 18 manifests, counts and distinct new inputs. Original files unchanged. No engine replay of the new files yet. Next use development data and fixed regressions, then lock policy before independent tests. Pending native GTK focus results. No hook or publication.

## 2026-12-19 — R11 round eleven, pairwise abstention

- Parent `1a76d9173aac00e4f3ec95052442e237d17c66c9`. Four new assertions failed before the change. Give an unchanged word one word of veto power if the disabled language scores at least 450 and leads both enabled forms by 100. Require a second match of at least 300 before abstaining. No disabled conversion, new model, stored text or change to European, Vietnamese or German.
- MinGW Werror Release 16/16, engine 275/275. Expanded development metrics unchanged including French 144/152 below target. On UD development the native engine reduced unwanted edits to Spanish in French mode from 162 to 99 and to French in Spanish mode from 105 to 75. All other native counts unchanged. Lock before independent replay. Both private Arch jobs reached six focus transfers. The installed branch produced `hhôm `.
- Intermediate e9e7333 desktop builds each passed 29/29 and MinGW extracted 427/427. MSVC packaging correctly refused the intermediate build after the checkout advanced. Rebuild both on the next clean head. Await native CI and all 18 strict results. No physical tests.

## 2026-12-19 — R11 round eleven measurements and next evaluation

- Locked `5abca66d36a97fdb465042da520d687df8970886` vs d30cb80 gained five disabled-language passages with no lost scenarios across 5,587. Strict 3/18, all independent runs failed. New French and Spanish sets both 11/12 positive. Disabled 10→11/12 French and 12/12 Spanish. Both preserved every literal, ambiguity and recovery case on those two sets.
- UD test unwanted changes fell from 40 to 24 for Spanish in French mode and 40 to 32 for French in Spanish mode. Other native totals unchanged. R00 paired benchmark 10/11 identical, highest median p95/p99 6.6/10.8 µs. Spanish p50 0.3→0.4 µs, a single timer increment. Legacy p50 unchanged or faster.
- Freeze 80 additional German and European inputs before investigating ambiguity of capitalized nouns and cross-language interference. Verified 20 manifests and 5,667 total inputs. No new corpus replay yet. Inspect native CI and update final packages after policy review.

## 2026-12-19 — R11 round twelve, noun and article ambiguity

- Parent `dae8608f3c654aae5f50d8fb1171de3ec8628166`. Two new checks first failed on `Rußen`, `Geschoße` and `La série`. Pinned CC0 generator and --check verified 36 capitalized noun conflicts from ss families with two forms. Legacy Vietnamese-first modes unchanged. One fewer unintended German change in each of German/English and European on UD development.
- The broad European veto broke two shared-prefix checks and suppressed 34 correct restorations while preventing 21 unwanted edits in UD French and Spanish. Require a shared article, common competing plain spelling within 0.1 Zipf or stronger and no competing accent candidate in that language. On UD development the narrower veto prevented nine unwanted changes and missed seven restorations on identical ambiguous prefixes. Prefer literal input here. Do not infer the subsequent language from future keystrokes.
- MinGW Release Werror passed 16/16 and 279 engine checks. Development positives unchanged, French below gate. Lock for 20 strict replays and UD test partitions. Intermediate 5abca66 macOS core branch failed at checkout with `Could not resolve host: github.com`. PR counterpart passed. Check later jobs. Installed GTK P0 remains open.

## 2026-12-19 — R01, R11, R14 and R17 follow-up audit

- Parent `07075a319eccf1f23e157b5d61e09e53956a88bd`. Verified all four e9e7333 private jobs including 175/175 serialized checks each. Both unchanged Ubuntu builds passed the 24 focus assertions but failed Spanish delivery. The installed frontend still loses, alters or duplicates input. No system replacement or external submission. See [evidence](../VERIFICATION.md#december-19-follow-up).
- Locked 07075a3 against d30cb80 gave eight newly exact passages and zero losses across 5,667 cases. Strict wrapper exit 1, 3/20 passed, all 16 independent runs failed. Published word-level test changed only four of sixteen native rows, preventing 28 unwanted edits and missing one more French restoration in European. This is a real trade-off. Avoid further fitting to disclosed cases. The engine cannot see subsequent words at commit time.
- Compared all eleven benchmark checksums to d30cb80, all identical. Against R00 the only difference remains European. Nine additional paired runs showed no legacy median increase and one extra timer tick for both French/English and Spanish/English. Updated #9 with interim evidence. Next verify exact final CI, packages, test counts and checksums on #9. Defer physical checks. No global keyboard hook, merge or publication.

## 2026-12-20 — R01 and R11 vocabulary evaluation freeze

- Parent `b180901779a6b98ae2e72e4612a859dd81da0e3b`. [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50541602269) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50541607515) passed 7/8 jobs. Ubuntu queued clear left `@example.org` and `example.org`. All four hosted private serialized builds passed 175/175. The installed frontend needs a delivery ordering fix. The addon has no acknowledgement of the shortcut. No change to this release gate.
- Current wordfreq tables omit less common restorations. An offline development screen at 2.25 Zipf with no bare spelling or English match found 20 French opportunities and five potential false changes in disabled Spanish. Removing every competing folded spelling across the pinned lists retained 20 French and 15 Spanish opportunities with no additional changes in this sample. Actual engine effects still unknown.
- Added 192 independent scenarios before implementation, validated all 24 hashes and counts, and checked unique new inputs without engine replay. Next test the candidate filter on development material and measure costs before independent evaluation. Keep owner tests deferred and preserve both untracked items.

## 2026-12-20 — R11 round thirteen and R01 Arch duplication

- Parent `14a1045dce9710d7aa82b7a5d13ffcff439d4614`. Three engine assertions failed before the change. Additional lowercase context tables contain 2,688 French and 1,400 Spanish forms after excluding competing keys. Verified the original 2,881,758 accent bytes are an unchanged prefix, both generated frequency files match --check, and 11 Python checks pass.
- MinGW Release Werror passed 16/16 and 288/288 engine checks. On UD development the pairwise French and Spanish counts reached 2,341/3,878 and 2,042/2,909. European reached 2,237 and 1,992. No increase in unwanted edits in any of 16 rows. Authored development positives unchanged at 144/152 (French exit 1), 150/157, 151/151 and 102/105. Three matched R00 runs gave a maximum median p99 of 9.7 µs across profiles, with only the known European checksum difference. Engine test executable grew 276,368 bytes including tests.
- [Arch job](https://github.com/peteVo/schnellerTyp-e/actions/runs/50604143925/job/156145544041) on the parent failed immediate replacement 1 with `hhôm ` instead of `hôm `. Installed 5.1.8-1, sync unset. In synthetic trace `9_b4vngi`, preedit reached length one at 285060240 µs before Ctrl+A replay at 285060525. A single character remained at 285061737 and final length was five. The keyboard and synchronous controls passed 8/8 each. Keep installed delivery blocked. Next inspect German development coverage, then run all independent gates. No live hook or system changes.

## 2026-12-20 — R11 round fourteen

- Parent `7e600da416c25829e1c630a577fc5ae7e23b6d53`. An offline intersection of German frequency and CC0 spelling lists found no additional unopposed umlaut keys at 3.00 Zipf. The existing parts supported missing German compounds and inflections. Added a linking s lookup and a single optional ending in German context, restricted to unlisted plain input with a rendered umlaut. Existing case, exception, sharp-S and literal guards still apply.
- Four assertions failed before the change. MinGW Release Werror passed 16/16, including 297/297 engine checks. German UD development rose from 669 to 684 of 804 in German/English and 668 to 681 in European. Unwanted edits held at eight and eleven. Other rows and authored development unchanged, including French exit 1. Next compare the locked commits against b180901 and run independent gates. Installed GTK P0 remains open. Physical and owner verification deferred.

## 2026-12-20 — R01 GTK dispatch timing and R11 independent replay

- Parent `37658f1fbc87bc228614f6b36052c5c78568b8bb`. [Results and workflow links](../VERIFICATION.md#december-20-follow-up). Confirmed 4/24 files, exit 1. Five passages gained and zero lost. The published test also improved in each language without increased literal changes. Both workflows passed 6/8. Four private runs passed 175/175 while all four installed modules lost or duplicated text.
- The private GTK experiment requested surrounding text before queued shortcuts completed. Move the request to dispatch, then recheck focus, outstanding key ownership and client validity. Require the actual callback marker in separate rapid and Spanish tests with and without the GTK key snooper. Preserve all earlier assertions. No desktop configuration changes or installs.
- Git apply on a disposable pinned source copy, GNU patch dry run with zero fuzz, Bash syntax, Python compile and 11 Python tests passed. Windows Strawberry patch stalled and was stopped. Git for Windows GNU patch completed. Next inspect native Ubuntu and Arch results for the extra 32 checks each and continue the independent language investigation.

## 2026-12-20 — R01, R11 and R15 verification at 63633ca

- Parent `63633cafd8a36bae088c5b3309e08a5e9057698a`. [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50630163062/job/156226914370) passed all 207 serialized checks. Verified both callback markers and sync unset in the downloaded artifact. Ubuntu pending.
- A clean Git archive under ignored build output preserved an unrelated .gitignore edit and the pre-existing untracked file. Checked against HEAD before and after packaging. Core 16/16, MinGW and MSVC 29/29 each. All 204 screenshots matched between Windows kits. All three builds produced byte-identical strict output and diagnostics for the 24 files at that revision (4/24, exit 1). Both unsigned ZIPs passed 427/427 staged and extracted with capture stopped, 18/18 simulated service checks per additional scale and static import checks on 78 and 82 PE images. Optional MinGW Direct3D 12 compiler DLLs absent.
- Local `build/rc-63633ca` MinGW ZIP 45,272,128 bytes, SHA-256 `f15af57bb35ab2130f703e4f491c3baa309e185150a96a8159cd4065b7661f06`. Local `build/rc-msvc-63633ca` MSVC ZIP 50,456,883 bytes, SHA-256 `1da25e74fb0273bffd5486cf7db708d521df328f29779f5ee29786f64a9768ea`. No release or live hook.
- Development screen using a prior word with a strong foreign frequency lead plus evidence for the next word found 19 avoidable German changes in French/English and four French changes in German/English. Freeze 140 original whole passages before implementation. Casefolded NFC inputs unique, 28 hashes verified, 5,999 total passages. Next run targeted engine tests and development comparisons before independent replay.

## 2026-12-20 — R11 round fifteen

- Parent `bcb6d8a988142384d9ea49f579028e976504d5c4`. Five engine checks failed on the previous policy. A one-word veto still changed `Eine geniale Idee` to `Eine geniale Idée`. An unchanged German adjective after strong German evidence now protects one capitalized dictionary word. Only a category survives the boundary. Focus and sentence resets tested. A disabled language never provides output.
- Release MinGW Werror 16/16, 305/305 engine checks. UD development unwanted edits fell from 40 to 21 in German text for French/English and 7 to 3 in French text for German/English. All other native counts matched. Authored development positives 144/152, 150/157, 151/151, 102/105, French exit 1. Three matched R00 pairs showed no legacy median increase, French/English and Spanish/English each one timer tick slower at p50, highest median p99 8.9 µs. Ten checksums matched including both Vietnamese-first profiles. European retains the reviewed difference.
- Next replay all 28 strict evaluations and UD test partitions after locking the change. Inspect outstanding GTK comparisons. No owner-dependent tests, merge or publication.

## 2026-12-20 — R11 round fifteen results and verb-form freeze

- Parent `04bb6e2bbef657a9687e034f3b673a654be7a446`. Strict evaluation 5/28, exit 1. Eight additional exact disabled-language passages, no losses compared with 63633ca. The new boundary sets had positives 9/12, 11/12, 12/12 and 11/12 in FR, ES, DE and European respectively. Disabled preservation 11/12, 9/12, 11/12 and 8/8. All new literal, ambiguous and recovery rows passed. Earlier switch-de disabled reached 6/6. Published test German edits in French mode dropped from 36 to 13, all other native counts unchanged. Relative to 5b782af, 171 gains and two regressions across 5,999 passages.
- On development text, screening regular past forms after être and Spanish se with a supporting infinitive alone would add 45 and 17 correct spellings with one unwanted Spanish change. Requiring further related spellings found 39 and 16 opportunities with no additional unwanted edits in this sample. Freeze 96 distinct synthetic sentences and words now before changing runtime behavior. All 32 hashes and 6,095 counts verified. Next check whether the actual engine benefits and preserves literals across languages.
- The [bcb6d8a Arch job](https://github.com/peteVo/schnellerTyp-e/actions/runs/50630917531/job/156229276502) selected the old marker and new word together instead of replacing the marker on installed GTK. All 207 private checks passed. Continue to treat installed delivery as P0. No release or live hook.

## 2026-12-20 — R01 dispatch confirmation and R11 round sixteen

- Parent `b245015559f240c89b039d2807c8d7af92eb7d9b`. [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50630155539) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50630163062) at 63633ca each passed 7/8 jobs. All four Ubuntu and Arch private runs passed 207/207 including 8 rapid and 8 Spanish assertions per explicitly selected route. Installed Ubuntu returned `manaexample.org` and `manan@example.org` and unchanged source returned `mana@example.org` and `@example.org`. The branch also duplicated `hôm`. The installed path still blocks release.
- Four engine tests failed on the previous policy. For lowercase French after être, require the accented spelling to match a regular infinitive stem, the plural and the feminine, and retain a stronger plain choice. After Spanish se, verify the third-person singular against the infinitive and the third-person plural. Keep all other languages in competition.
- Release MinGW Werror 16/16 and 316/316 engine checks. UD development gains 24 French and 16 Spanish in pairwise and European profiles, no other native count changes. Authored development scores unchanged, French exit 1. Three R00 pairs showed highest median p99 10.2 µs and no legacy p50 increase. French/English p50 rose from 0.3 to 0.5 µs. Ten checksums matched with the one known European difference. Next replay the locked policy, inspect any regressions and profile the extra lookups. Physical checks deferred.

## 2026-12-20 — R11 round sixteen replay and R14 lookup costs

- Parent `e2d73b8af8d9e15bab183fd6c534e11740e3759e`. [Full measurements](../VERIFICATION.md#rounds-fifteen-and-sixteen). Twelve additional exact passages on 6,095 compared with 04bb6e2, no losses. Strict runner exited 1. Only 6/32 files passed, including three independent German sets. On published test partitions, French and Spanish each improved in both pairwise and European, with no additional unintended changes. Two earlier regressions remain against the pre-resume source.
- Skip the Vietnamese table lookup for ASCII case conversion, fold Unicode frequency keys in one pass and avoid heap strings for bounded ASCII dictionary lookups. Release MinGW Werror 16/16. Compared all 32 reports and diagnostic outputs byte-for-byte before and after the optimization. A local seeded mixed-case and Unicode event comparison initially lacked registerBuiltins and exited before running. After initialization all seven Automatic checksums matched on 1,020,094 synthetic events including Backspace and Escape. Nine paired benchmark runs per profile improved French/English and Spanish/English p50 from 0.5 to 0.3 µs.
- Next verify the exact native builds, private Linux evidence, portable archives and residual gates. Physical checks still deferred. Keep the installed GTK failure and every strict evaluation visible on the draft.

## 2026-12-20 — R11 context experiment and R15 Windows verification

- Parent `aebbaec167af940b67288a2bced15294fbaf114d`. Core 16/16, MinGW and MSVC 29/29 each. Matched 204 screenshots and all 32 strict reports and diagnostics, 6/32 passed, exit 1. Both Windows archives passed 427 checks staged and extracted with capture stopped. Simulated service 18/18 per additional scale per ABI, static checks on 78 and 82 PE images. Optional Direct3D 12 compiler DLLs absent from MinGW. Local ZIPs under build/rc-aebbaec (45,273,870 bytes, SHA-256 `708c95f9956a6a9853d6515bd61a9a0a78790657618a7521c4ed47f6a005c3b9`) and build/rc-msvc-aebbaec (50,459,806 bytes, `5688935e5cc9865b910a7c6569bb5fc0b066ef3c3906671ac978d110f65bcc5f`).
- Added --history to the pinned word experiment. All 12 Python tests passed and default output matched the old development report. Three prior words gave 2,402 French and 2,060 Spanish restorations in the respective pairwise profiles. A development prototype routed the next prediction by two unanimous language votes in that window (minimum five training observations, at least 95% agreement). Using the corresponding language's pair and word estimates added 130 and 132 restorations but also seven and six unwanted edits. Prefixing English words with Spanish `todos estos` caused 17 extra European changes. Rejected that model.
- On development text, a strong disabled-language cue followed by a common word and a well-attested spelling suggested 16 preventable Spanish changes in French mode and 23 French changes in Spanish mode. A deliberate switch inside the same phrase could suppress wanted accents. Freeze 90 original phrases before testing any runtime extension. 36 manifests and 6,185 counts verified, new inputs distinct after case folding and normalization. Keep installed GTK blocked, physical checks deferred.

## 2026-12-20 — R11 round seventeen

- Parent `995bed300182f16acd8e2c5461bc0ac5a881f40b`. Both new phrase assertions failed before the change. Carry one disabled French or Spanish category over a short unchanged word that is frequent in both languages and has no clear preference. Veto one competing restoration only with strong evidence. No prior text retained. A test assuming bare television always changes failed during development. Verified that bare reflexion changes reliably after reset and remains plain in the disabled phrase. Covered punctuation, non-chaining and strong switches.
- Release MinGW Werror 16/16, 324/324 engine checks. With --history 3 on UD development, Spanish edits in French mode fell from 99 to 79 and French edits in Spanish mode from 76 to 52, all other native counts unchanged. Authored development positives unchanged at 144/152, 150/157, 151/151 and 102/105, French exit 1. Three R00 pairs showed highest median p99 5.8 µs with ten matching output checksums and the known European difference.
- Next compare all 36 frozen sets and UD test with the same window. Continue GTK evidence review. Installed delivery remains P0. No live hooks, publishing or system changes.

## 2026-12-20 — R11 round seventeen replay and article freeze

- Parent `59583422fde43b8f80ddf00f2fb00886a5a5f10e`. [Round seventeen](../VERIFICATION.md#round-seventeen) preserved all prior gains and prevented three additional unwanted edits. 7/36 files passed, exit 1. On 6,185 passages, 191 gains and two losses against 5b782af. Separate public word test showed eight fewer unwanted changes. The [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50632392118) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50632397011) at aebbaec each passed 7/8. Ubuntu stock GTK returned `manan@example.org` and `mexample.org`. Branch replacement duplicated part of the word as `hôhôm`. Leave this gate open.
- A broad noun rule using plural evidence after an article caused 19 incorrect European predictions on Spanish development material. The shared articles were especially ambiguous. Freeze 72 new synthetic passages before testing specific contracted articles under existing language competition. All 40 manifest entries and 6,257 counts verified. New normalized inputs distinct, 12 Python tests passed. Next check development, regression and independent data separately. Physical testing deferred.

## 2026-12-20 — R01 Qt Wayland abort during hosted scratch input

- Parent `16ad6b7c11d352353b9306cd5b699a930fb4c2f3`. Both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50634237986) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50634242194) passed 7/8 jobs. Ubuntu installed GTK returned `hohôm` and `hôhôm` and changed the Spanish address. Both serialized Ubuntu comparisons passed all 207.
- In the earlier [5958342 Ubuntu job](https://github.com/peteVo/schnellerTyp-e/actions/runs/50633749165/job/156238193494), the Qt Wayland held-key check passed, then pause timed out on a stale `xxxxxxxx ` snapshot. The scratch editor log shows `wayland-client.c:233: wl_proxy_unref: Assertion proxy->refcount > 0 failed`. One of 32 locally reviewed Qt Wayland logs had this assertion. The trace shows the compositor acknowledged the paused text. It cannot prove the editor received it. No cause attributed to the addon.
- Check the child before sending input, around native snapshot reads and before closing a successful client. Add a plain-keyboard Qt Wayland control in CI. Original assertions retained. 15 Python unit tests, Python compile and workflow YAML parse passed. Next review both native paths, including any process exit status, while evaluating the frozen noun hypothesis. No live desktop or host configuration changes.

## 2026-12-20 — R11 round eighteen

- Parent `b5574e99493a96210db0e55ade1c969f24631ae0`. Four new assertions failed on the previous engine. Require an independently attested plural for extra noun evidence after contracted articles. Permit the noun to resolve a French/German tie only with a clear frequency lead. Additional probes exposed wrong changes after German `Willst du`, English `Ask Al` and French `Il le`. Guard against these contexts. The first object test assumed raw `declare`. The real French present requires `déclare`, supported by the existing subject rule. Preserve that cue across one object pronoun.
- Release MinGW Werror 16/16, engine 334/334 and Python 15/15. On UD development with three preceding words, pairwise French 2,404/3,878 (+2) and Spanish 2,064/2,909 (+4). European 2,356 and 2,036 (+4 and +6). No other native count changes. The authored development sets stayed at 144/152, 150/157, 151/151 and 102/105, French exit 1. Three R00 pairs showed highest median p99 5.7 µs and the one previously reviewed European checksum change.
- Next compare 40 strict reports and published test partitions. Review hosted Qt control and stock GTK evidence, then verify both Windows packages and the draft. No physical testing, merge or publication.

## 2026-12-20 — R11 round eighteen replay, R15 and further German investigation

- Parent `7ee1712be49564cef4351cee16caceb42b8aa4dd`. [Round eighteen](../VERIFICATION.md#round-eighteen) added one Spanish passage, zero losses. 9/40 files passed, exit 1. Across 6,257 passages, 194 gains and two regressions relative to 5b782af. All three native runners produced identical strict reports and diagnostics.
- Clean Git archive verified before and after packaging. Core Werror 16/16 and 334/334 engine assertions. Windows MinGW and MSVC 29/29 and 25 consecutive synthetic delivery runs each. All 204 PNGs matched. Reviewed practice, languages, tray badges, large text, application overrides and failed-save feedback. Both unsigned local ZIPs passed 427 checks staged and after Unicode-path extraction, capture stopped, plus 18 simulated service checks per additional scale. Static x64 import checks on 78 and 82 PE images passed. Optional MinGW Direct3D 12 compiler DLLs absent.
- Local build/rc-7ee1712 MinGW ZIP 45,274,531 bytes SHA-256 `e3dafb6a1ae52a7a5e566948434ff4253969ef4513a8199b4db00bc2b6a8a205`. Local build/rc-msvc-7ee1712 MSVC ZIP 50,461,445 bytes SHA-256 `83c946983679bf97a78565068b534b0273758b5b69da791affc6028a067a9efb`.
- At b5574e9 both plain Qt and the main desktop matrix passed. The 7ee1712 PR control passed but the main matrix failed. Inspect native diagnostics after the job finishes. Installed GTK remains P0.
- Of 58 unhandled umlauts on German UD development with three previous words, 29 appear in the pinned spelling list. Wordfreq also supports several less frequent ones. Freeze 54 independent German and European passages before testing a cross-checked supplement. 42 manifest entries and 6,311 counts verified. All 15 Python checks passed. Continue to defer owner-dependent checks.

## 2026-12-20 — R11 round nineteen

- Parent `6a7320243a943432e82f7d9be9fa14e17403bc8e`. Three engine assertions failed before the change. The new tables require both a full-list wordfreq match and an independent CC0 spelling, with no competing digraph in either source or in four other wordfreq languages. The supplement covers 4,685 lowercased entries at 2.50–2.98 Zipf. Confirmed unique, UTF-8 sorted output. The German renderer must already propose the umlaut in German context. Sharp S, personal literals, Escape, disabled umlauts and mixed-case guards remain intact.
- Verified --german-context --check, both prior frequency files and the prior sharp-S file byte-for-byte. Updated both shipped notices. Release MinGW Werror 16/16, engine 343/343 and Python 16/16. Engine test executable increased 188,121 bytes including tests. UD development with three previous words increased German/English from 685 to 690 and European from 681 to 686 out of 804. No other native changes. Authored development positives unchanged at 144/152, 150/157, 151/151 and 102/105, French exit 1. Three R00 pairs showed highest median p99 5.7 µs, ten matching checksums and the known European difference.
- [Arch PR job](https://github.com/peteVo/schnellerTyp-e/actions/runs/50665463377/job/156337514327) at 7ee1712 failed with `hhôm` on stock GTK and passed 207/207 on the serialized build. Keep delivery blocked. Next inspect native Ubuntu logs and replay the locked policy on all 42 files and separate public test partitions. No live hooks, system changes or publication.

## 2026-12-20 — R01 Qt focus and R11 round nineteen replay

- Parent `95e798b50206646dc92df6841668ade53208be21`. [Round nineteen](../VERIFICATION.md#round-nineteen) recovered ten passages without losses. 10/42 strict passes, exit 1. All 6,311 rows and the public test partitions replayed.
- At 7ee1712 the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50665459600/job/156337502383) passed the desktop matrix and both plain Qt controls passed. The [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50665463377/job/156337514324) Qt Wayland VI + EN transition produced `s nuawx` instead of synthetic `heens nuawx`. The compositor acknowledged Tab 100 ms before the next command. No client focus confirmation was recorded. Separately, a private GTK profile run ended with only two repeated x characters and a space, below the required three. Keep both failures visible. Stock GTK still dropped and duplicated input.
- The Qt scratch probe inferred password focus whenever neither of the first two fields had focus. Report no focus explicitly, verify clear and focus, and add independent addon and plain Qt comparisons using the original delays after Backspace and Tab. Retain the full matrix and both rapid Chromium comparisons. Python probe tests 4/4 and workflow YAML parse passed. Next inspect native hosted results and verify Windows synthetic Unicode accounting. No live hooks, physical tests or releases.

## 2026-12-20 — R09 supplementary layout input

- Parent `0b30c7f0981770062aea437538e190e0f3f092d3`. Windows counted UTF-16 units correctly at injection but layout translation skipped complete surrogate pairs and treated single halves as characters. That could allow a later supplementary character to pass an outstanding replacement. Six checks failed on the old translator. Accept one complete scalar, retain Windows handling for dead keys and multi-character results. Check both tagged presses, decomposed text, Backspace and target cancellation using the production queue.
- During development two expectations assumed the combining mark appended directly. The Vietnamese engine restored the original invalid Telex syllable before the mark. Assert the exact replacement and count all ten presses. MinGW Release Werror 29/29 with scratch probe compiled, including 151 immediate and delayed scenarios. Delivery passed 25 consecutive repeats. Live OS delivery, physical focus and shutdown remain deferred. No hook launched.
- R11 development analysis found additional long, unopposed French and Spanish forms below the previous Zipf 2.25 floor. Measure the impact and cost with all five source lists screening for competitors. Preserve ambiguity rules and held-out gates. Follow the private Qt and GTK comparisons in CI.

## 2026-12-20 — R11 round twenty

- Parent `19b3c34ac30c60127336b214c29456ef95de6002`. UD development showed 16 French and 12 Spanish missed lowercase words of at least six letters with one spelling across the complete source lists at Zipf 2.00–2.24. Restrict additional entries to at least seven letters. Only remove the unknown-word floor with a specific language cue or French elision. The margin against attested competitors stays intact. A shared article in European mode is insufficient.
- The generator boundary check and two engine positive checks failed before the change. Corrected the new Escape test to send the actual command through CompositionSession. Generator --check and --german-context --check passed. Verified 2,963 French and 2,003 Spanish additions, no removed keys or changed primary rows. The MinGW quality runner grew by 333,312 bytes. Release Werror 16/16, engine 350/350, Python 18/18. Three R00 pairs showed highest median p99 5.7 µs, ten matching checksums and the known European difference.
- UD development with three previous words increased to 2,417/3,878 French and 2,073/2,909 Spanish, gains of 13 and nine. European increased to 2,369 and 2,044, gains of 13 and eight. No other native changes. Authored development positives stayed at 144/152, 150/157, 151/151 and 102/105, French exit 1. Next run the independent tests, inspect both hosted Linux sessions and package both Windows builds. Live hooks and physical tests remain deferred.

## 2026-12-21 — R01 forwarded GTK keys and round twenty replay

- Resumed at `6227ef4b73eaa7edc6b51d8abcd3eb37f09fe82c`. Reviewed 16 commits after 37658f1, confirmed origin and draft #9 match, #8 still open, both stashes intact. Left the unrelated ignore edit and untracked file untouched. [Round twenty and desktop evidence](../VERIFICATION.md#december-21-follow-up). Both hosted runs passed 7/8. Stock GTK failed. 10/42 language files passed, exit 1.
- Clean Git archive verified. Core 16/16, MinGW and MSVC 29/29 and 25 consecutive delivery repeats each. The two sets of 204 PNGs and all three language reports matched. Both extracted archives passed 427 checks with capture stopped, static x64 checks on 78 and 82 PE images and 18 simulated checks per scale per kit. Local MinGW ZIP 45,398,093 bytes SHA-256 `646e1e177fe65d4d9086e2b09293d3bfd26f7ead1ed6db3b5fb2dd06059b07f3`. MSVC ZIP 50,607,547 bytes SHA-256 `43997aeed12196c62f85c4ae8bd7c12742926c486bece6c1c77ad8046c720e53`.
- At 95e798b, explicit Tab reappeared through GDK after commit. A separate 20-sentence run stopped at 653 characters as Fcitx reported losing Wayland before timeout. Detect compositor and daemon exit during probes. The private client now checks the original weak owner before processing replies and orders active forwarded keys. Require six inline Tab events. Local GNU patch dry run with zero fuzz, git apply --check, Bash syntax and 19 Python checks passed. Next inspect native hosted evidence. No installed module change, live hook or physical testing.

## 2026-12-21 — R11 fresh evaluation after round twenty

- Parent `6ea2bd07c684ed6b97f4081269f69edd21fecc3e`. Added 104 original travel and everyday conversation scenarios. Replaced eight input overlaps before any evaluation. Verified distinct raw inputs against all previous TSV files, category consistency, digests and totals for 46 files and 6,415 cases. Python 19/19. No policy or threshold changes.
- Next compare the locked engine with 5b782af and inspect the private GTK forwarded Tab checks on Ubuntu and Arch. Installed delivery, language quality and deferred owner tests remain open.

## 2026-12-21 — R11 round twenty-one and Arch forwarded Tab replay

- Parent `c881e47341397d06133fe437bef871c134887641`. The round twenty baseline gained four exact passages on the new group over 5b782af. Across 6,415 there were 275 positive misses, 23 ambiguity failures and ten disabled-language failures. 12/46 passed, exit 1. See [conversation results](../VERIFICATION.md#new-conversation-passages).
- Five new checks failed before the respective changes. French passive decisions now verify an accented stem against its matching infinitive, feminine and plural. After il or elle, se can carry the present-tense cue. For Spanish se, a strong regular infinitive and participle can corroborate an otherwise weak third-person past that outranks its plain form. Verified competing plain verbs and filenames.
- Release MinGW Werror 16/16, engine 358/358, Python 19/19. Three R00 pairs showed highest median p99 6.5 µs and the one known European checksum difference. Development positives still 144/152, 150/157, 151/151 and 102/105, French exit 1. UD development with three preceding words gained nine French and one Spanish restoration each in pairwise and European modes, all other native counts unchanged.
- Both Arch runs at 6ea2bd0 passed 207/207 with six forwarded Tabs each. [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50696796952/job/156436355043) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50696804086/job/156436378104). Next inspect Ubuntu and the new revision, compare the locked policy, package and review. Stock GTK, language thresholds and owner checks remain open.

## 2026-12-21 — R11 round twenty-two and R01 forwarded Tab verification

- Parent `1db8ec257eec0d6e2ebdb25e1f16f1d8ff69251d`. [Round twenty-one and Ubuntu evidence](../VERIFICATION.md#round-twenty-one). The strict runner exited 1, 12/46 passed. Arch on this parent passed both installed comparisons and both 207/207 serialized runs. Ubuntu on 6ea2bd0 still lost input with installed and unmodified GTK.
- Both Windows builds on the parent passed 29/29, 25 synthetic queue repeats and 427 isolated checks on stage and extraction. Inspected 78 and 82 PE images, 18 service checks per simulated scale. All 204 PNGs matched between kits. Only About and Diagnostics differed from 6227ef4, both display the source revision. Reviewed minimum Typing and Diagnostics, Languages and About. MinGW ZIP 45,399,372 bytes SHA-256 `b33e19a84817abd36fa21827080b3d869bea9990bb0b845a22f272ba11ed5a9e`. MSVC ZIP 50,608,644 bytes SHA-256 `fcc7824f62d46a0d3d667c163d5b9a59aac5ce2c006c3f7370a0a6739158f2e9`.
- A two-word language likelihood experiment on public development text suggested using the existing plain-spelling evidence across a shared word. No training data included in the product. Four new phrase checks failed before the change. The locked rule prevents two Spanish and two German edits in French mode and one German edit in Spanish mode on UD development with three preceding words. No other native count changed.
- Release MinGW Werror 16/16, engine 365/365, Python 19/19. Development positives unchanged, French below target at 144/152. Next compare the locked policy, inspect hosted jobs and refresh draft #9. No live input, installation, merge or publication.

## 2026-12-21 — R11 round twenty-three

- Parent `2445f379b96e8d8e23d33690e6c91c6dbb05f3f4`. [Round twenty-two](../VERIFICATION.md#round-twenty-two). Both Windows kits passed 29/29, 25 synthetic queue repeats, 427 checks at staging and extraction and 18 simulated checks per scale. The 204 PNGs agreed, static x64 checks covered 78 and 82 PE images. MinGW 45,400,312 bytes SHA-256 `5aab06bd05c6c8e9f0a0fc581ae090971e680950c5d58a31c53090ab610eec12`. MSVC 50,609,249 bytes SHA-256 `c6d8529aefaa2937c93a9e6f3a0eab2ec5c72c5c9f04140fdb9f8354683ca994`.
- Rejected ligature inference. It changed an existing ambiguity case in development-fr.tsv, leaving 15/16 suites passing. Added coverage for preserving plain forms. A broader Spanish noun rule after contractions gained two restorations but changed one additional plain spelling on UD development. Limited the new plural evidence to a Spanish determiner. Five new French grammar checks and two Spanish noun checks failed before their respective changes.
- Release MinGW Werror 16/16, engine 379/379 and Python 19/19. French development still 144/152, below target. UD development with three preceding words gained seven French restorations in pairwise mode, six in European and two Spanish in each. All other native counts unchanged. Three R00 pairs showed highest median p99 6.2 µs. The French/English benchmark now has the same intentional change as European, `a prepare` becomes `a préparé`. Compared all rendered lines with the parent.
- Next inspect public test and all 46 files on the locked revision, check hosted GTK and verify actual deletion before preedit in the private trace. Installed GTK, language thresholds and owner checks remain open.

## 2026-12-21 — R01 and R10 verify deletion before replacement preedit

- Parent `2063783e2e14e48b53ae73d29d62ed863085b320`. [Locked round twenty-three](../VERIFICATION.md#round-twenty-three) passed 12/46 files, exit 1. One Spanish gain and no new losses. Four more French restorations on each public test replay.
- [Ubuntu at 1db8ec2](../VERIFICATION.md#gtk-selection-and-preedit-order) showed that even a complete address can be altered when the frontend commits a six-character preedit before @. Added a per-trial callback-order assertion after the existing address check. No selection barrier, retries or system module change.
- Python 23/23, diff check clean. Offline replay of locally retained Spanish backlog traces found deletion before preedit in 160/160 private serialized and 48/48 synchronous trials. It detected late clearing on 24 of 37 installed asynchronous and all 12 unmodified upstream trials examined. These are selected diagnostic logs from several revisions, not population failure rates.
- Next verify new hosted traces, both local Windows candidates and draft #9 at the resulting SHA. Installed asynchronous GTK, language thresholds and owner checks remain open.

## 2026-12-21 — R11 round twenty-four and R01 delivery evidence

- Parent `2f107183dad8e893a10d99cd36b64f3cdfcb35cb` confirmed against origin and draft #9 after resumption. Both stashes and the two unrelated workspace changes remain intact. [Callback results and architectural comparisons](../VERIFICATION.md#results-with-callback-ordering-checks). At 2445f37 and 2063783 both hosted runs passed seven of eight jobs, with Ubuntu stock and unmodified GTK failures.
- Parent Release Werror core 16/16 and 379 engine checks, both desktop kits 29/29 and 25 synthetic queue repeats each. Identical 204 screenshots and all 46 strict reports, 12/46 passed. Stage and extraction 427 checks each, x64 checks of 78 and 82 PE images and 18 simulated checks per scale per kit. ZIPs for MinGW 45,401,950 bytes SHA-256 `2dcab9a1d2c65cf2ad1d20a1362963a59cc38c1b817b78920975fd90ee11da6f` and MSVC 50,610,776 bytes SHA-256 `eab1de1fbaa01478858e6ebc9529599cfd5f37f65210fd144aa36b2f91a743ef`.
- Two new German checks failed on the parent. A bounded German cue now supports umlauts across an ambiguous short word. UD development with three preceding words gained two German restorations in German/English and five in European, other counts unchanged. Werror core 16/16, engine 387/387, Python 23/23, three R00 pairs with highest median p99 5.9 µs. Same two intentional checksum differences. No live hooks.
- Next inspect public test and 46 frozen reports after locking the rule. Verify both Windows kits, hosted GTK evidence and draft #9. The installed asynchronous frontend, language thresholds and owner checks remain open.

## 2026-12-21 — R11 round twenty-five and R01 delivery evidence

- Parent `15fa3389ab64c157c1b18b48432aca8554039124`, feat/retro-workstation. Updated draft #9. [Locked comparison and GTK failures](../VERIFICATION.md#round-twenty-four). Strict exit 1, 12/46 files. Identical results across all three builds. Arch push package 3,724,944 bytes SHA-256 `942c1e5b805d6c453738fc9bec65303e5a0ebff96a74d45b75799e846e7ed8f5`.
- Parent core 16/16, MinGW and MSVC 29/29 with 25 synthetic queue repeats each, 204 identical screenshots, 427 isolated checks on staging and extraction per kit. ZIPs for MinGW 45,403,008 bytes SHA-256 `e337d2767efd6ef97d6e1e9d97eb58213fdd2fa56425cd6ff2675fc7bfcc8ca9` and MSVC 50,611,527 bytes SHA-256 `c0da99a9d559437e52b9ee4f0eeb5b2c4e75a094de5df0fd8ccb749c9e65c267`. No live hooks.
- [French agreement and Spanish vocabulary](../VERIFICATION.md#french-agreement-and-spanish-vocabulary). Three new French checks failed before implementation. Rejected changes to bare English switches and a Spanish first-person verb. All prior Spanish dictionary rows retained. First 3,128,659 accent bytes unchanged. Both pinned files match generate-frequency-data.py --check.
- Release MinGW Werror core 16/16, engine 398/398, Python 24/24. Public UD development with --history 3 gained five French and nine Spanish restorations in the pairwise profiles, six and eight in European. No additional unwanted edits in aggregate. Authored development positives unchanged, French 144/152 exit 1. Three R00 pairs showed highest median p99 6.0 µs and the same nine matching checksums.
- Next compare the locked policy with all 46 frozen reports and public test partitions. Recheck hosted traces, Windows packages and draft #9. Installed asynchronous GTK, language thresholds and owner checks remain open.

## 2026-12-21 — R11 short-word evaluation freeze

- Parent `791f2db3ca87bf6f28a029418ba73d07e1efc11f` on feat/retro-workstation. [Independent results](../VERIFICATION.md#round-twenty-five). Core 16/16, engine 398/398. Both Windows kits 29/29 with 25 additional synthetic queue repeats each. The 46 strict reports matched the core including the 12/46 result, exit 1. All 204 PNGs matched across kits. Both staged and extracted archives passed 427 checks each. Verified 78 and 82 x64 PE images. Both kits passed 18 simulated checks each at 125%, 150% and 200%.
- MinGW ZIP 45,438,246 bytes SHA-256 `d6d2c65aaad4ebfaed4bc5bfc233678e7ef871ffda3dec857139c74cb23a75bc`. MSVC ZIP 50,653,432 bytes SHA-256 `54f19dfdacdc77358948088e6ebd3f824adf3f7a4acf12a3dc0f30f501304e46`.
- Four new short-word TSVs each cover 10 positive, four literal, six ambiguous, four disabled and two recovery cases. Removed three duplicate inputs before evaluation. No repeated inputs within the new group or against earlier files. Verified categories and checksums for 50 files and 6,519 passages, Python 24/24. No policy change or replay of the new inputs before their freeze.
- Next assess the frozen baseline, then evaluate short-word evidence on public development text. Inspect pending Ubuntu and Arch traces, including the installed Arch failure on the push. GTK delivery and language targets remain blockers. Physical checks deferred.

## 2026-12-21 — R01 and R10 trace the complete replacement

- Parent `cd0272d9091f8185e46c8f82e010e2971bff12ce` on feat/retro-workstation. [First short-word baseline](../VERIFICATION.md#short-word-baseline) 13/50, exit 1. The full comparison with 5b782af gained 223 passages and lost two. Held-out material remains separate.
- On 791f2db the installed Arch push duplicated the first letter in `hhôm `, while the PR passed. Both private comparisons passed 207/207. The [Ubuntu 15fa338 trace](../VERIFICATION.md#replacement-preedit-after-a-timely-clear) also showed preedit loss after GTK had already cleared the field. Added checks in tools/verify-linux-desktop.py and tests/test_linux_desktop.py. No wait, retry, sync-mode change or system install.
- Python 27/27. Offline replay of retained synthetic traces detected two additional interruptions and all previously identified late clears. All 240 serialized and 56 synchronous traces passed. Next inspect hosted comparisons and continue language development. Installed GTK and strict language gates remain open.

## 2026-12-21 — R11 round twenty-six

- Parent `c367fe75e63d745272c12159a57c3801b47dada6`, feat/retro-workstation. Installed GTK failed on both Ubuntu jobs at 791f2db. The private checks on both Arch jobs at cd0272d passed 207/207. The c367fe7 Arch push has an installed failure. Final hosted results pending.
- Added a one-word grammatical cue to AutoRuleEngine without retaining prior text, revisiting committed text or changing legacy profiles. Four engine checks failed on the parent. Early versions also changed a French noun phrase and a Spanish label inside quotes. [Development comparison](../VERIFICATION.md#short-word-development), including seven training-partition mismatches.
- Release MinGW Werror 16/16, engine 418/418, Python 27/27. Additional checks include Escape, focus reset, mixed words, quoted labels, technical suffixes and personal literals. Highest median p99 6.1 µs over three matched R00 pairs. Nine of eleven checksums match, with French/English and European different as before.
- Next compare all 50 reports and public test partitions at the locked revision, complete Windows and hosted verification and update draft #9. Installed asynchronous GTK and language targets remain blockers. Live hooks, physical desktops and signing deferred.

## 2026-12-21 — R01 and R10 observe Qt focus transitions

- Confirmed parent `06bfe481335c50e7ad97fc08a30f58d78ba3dd41` against origin and draft #9 after resumption. Open #8 remains the base. Both prior stashes and unrelated files are intact. [Round twenty-six](../VERIFICATION.md#round-twenty-six) added six exact passages. Core 16/16 and 418 engine checks. Both Windows kits passed 29/29, 25 synthetic queue repeats and 427 isolated checks on staging and extraction. Same 204 screenshots and 50 strict reports. Checked 78 and 82 PE images and 18 simulated checks per scale per kit.
- MinGW ZIP 45,441,068 bytes SHA-256 `0d94f66ed3af2797c4fd5a188dddc4f24c8211397712fc1b28e3f91aa32c1a0d`. MSVC ZIP 50,656,923 bytes SHA-256 `ced1d15082e6ca769e226fefe89e6bc0dd28a00a4964dcd365f140f82e58fa3c`. Arch push 3,788,998 bytes SHA-256 `1ba1132045bc82fe6cdf0a96cdbdce1f8eb39a7dc537bea33206e6901bd982fc`.
- [Qt focus evidence](../VERIFICATION.md#qt-focus-snapshots). Added queued publication in tests/linux_qt_probe.cpp and redacted transition errors in tools/verify-linux-desktop.py. The new redaction test failed on the parent. Python 28/28. Local Qt 6.11.2 MinGW C++20 with warnings as errors, offscreen field changes with direct widget calls. Parent initial read failed, new snapshot passed 15 cycles in each of traced, untraced and manual argument modes. Only the traced automatic case produced focus lines. No OS keys.
- Next inspect hosted trace order and the full Windows builds. Installed GTK, language thresholds and owner checks remain open. No upstream submission or system changes.

## 2026-12-21 — R11 round twenty-seven

- Parent `327afe00fce599befbf67e159fb660b3f839bb94`, feat/retro-workstation. Core 16/16, both Windows kits 29/29 and 25 synthetic queue repeats each. Staging and extraction 427/427, 204 screenshots identical, 78 and 82 PE images checked, 18 simulated checks per scale per kit. Identical 13/50 strict reports, exit 1. Hosted Ubuntu comparisons pending.
- MinGW ZIP 45,442,038 bytes SHA-256 `a46efd95bdef9400d1b7b49f78023fb71516026b04978938b69ba30516250c91`. MSVC ZIP 50,657,880 bytes SHA-256 `9d9458994c7d78af84d4b1079b6da08d59881b71d686543f8f56e4a8e26f9ee7`.
- Four new French elision checks failed on the parent. AutoRuleEngine now accepts grammatical pairs across one apostrophe. MinGW Release Werror 16/16, engine 428/428 and Python 29/29. Highest median p99 6.3 µs over three matched R00 pairs. Nine of eleven checksums match, with French/English and European different as before.
- The ordinary three-word development report is unchanged. The separate apostrophe diagnostic restored 91/158 French words in French/English and 88/158 in European, up ten each. No changes to 856 plain French and 252 English words. In the training partition the same comparison gained 112 and 111 restorations. Do not combine these overlapping diagnostics. Rejected automatic Spanish accents based solely on an opening question mark because plain alternatives also occur in that position.
- Next check the independent and public test results after commit, inspect hosted Qt and GTK traces, verify both packages and update draft #9. Installed GTK and strict language targets remain open. No live hooks or system changes.

## 2026-12-21 — R01, R10 and R11 round twenty-eight

- Parent `cfe5d9fad6a8efff23b964c9c64cbcc9a78b40b5`, feat/retro-workstation. [Round twenty-seven](../VERIFICATION.md#round-twenty-seven) gained one positive. Strict exit 1. Updated draft #9. Core 16/16, both kits 29/29 and 25 synthetic queue repeats each, 427 isolated checks on staging and extraction. Same 204 screenshots and 50 reports, 78 and 82 PE images, 18 simulated checks per scale per kit.
- MinGW ZIP 45,444,477 bytes SHA-256 `3d0124e5f8f024a95909a9bafaae988a1c82a7a8dc5d2638d3026f5e6ffd8066`. MSVC ZIP 50,659,306 bytes SHA-256 `f82240793b95f21285a75edde8ff98bf6d011646f8ff5b8e03bee30603822483`. Reviewed minimum dark practice and compact hosted Widgets screenshots. Both results were readable with capture stopped or Fcitx disconnected.
- [Hosted Qt order](../VERIFICATION.md#qt-focus-snapshots) at 327afe0 verified across both engines. Both Ubuntu jobs still lost six characters on installed GTK. Arch at cfe5d9f duplicated the first letter in `hhôm ` on push. Both Arch private comparisons passed 207/207. Ubuntu pending.
- Six new development checks failed on parent. [French agreement and Spanish degree](../VERIFICATION.md#round-twenty-eight-development) now pass alongside English controls, noun ambiguity, direct accents, disabled language, longer tokens, technical suffixes and sentence reset. MinGW Release Werror 16/16, engine 442/442, Python 29/29. Highest median p99 6.1 µs in three matched R00 pairs, nine of eleven checksums identical with the same French/English and European differences.
- Next compare frozen and public test results on the locked revision, complete hosted and Windows checks and update #9. Installed GTK and strict language quality remain unresolved. No live input, system installs, merge or publication.

## 2026-12-21 — R11 round twenty-nine

- Parent `3d26f79b63417f0e482dd51f7086d8cc9fedc849`, feat/retro-workstation. [Round twenty-eight](../VERIFICATION.md#round-twenty-eight-results) added three exact passages. Strict exit 1. Core 16/16, both kits 29/29 and 25 synthetic queue repeats each, 427 isolated checks on staging and extraction. Same 204 screenshots and 50 reports, 78 and 82 PE images, 18 simulated checks per scale per kit.
- MinGW ZIP 45,447,380 bytes SHA-256 `199cfbf3bb104cff7e2decd18ae2f4a85613bb37585b6c83f51873b53c5d5f3f`. MSVC ZIP 50,662,944 bytes SHA-256 `bb17bdf78216e22bf1f60de362a594be3ff457bcae41b5788f398d687c9d6178`.
- At cfe5d9f [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50869036394) passed 6/8 and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50869052682) 7/8 jobs. Arch push duplicated an h. Both installed Ubuntu trials returned `@example.org` and both unmodified counterparts `example.org`. All four private comparisons passed 207/207. Both matrices passed 424/424, all 60 additional Qt transitions were ordered. Arch jobs passed at 3d26f79, Ubuntu pending.
- Five new engine checks exposed missing German compound evidence or unwanted accents after German digraphs. [Development comparison](../VERIFICATION.md#german-compound-and-switch-development) includes two rejected changes and cross-language replay. Release MinGW Werror 16/16, engine 455/455, Python 29/29. Highest median p99 5.9 µs in three matched R00 pairs, nine of eleven checksums identical with the same French/English and European differences.
- Next compare all frozen and public test results, verify Windows packages and hosted jobs, update draft #9. Installed GTK and strict language quality still block release. Owner checks remain deferred.

## 2026-12-21 — R11 round thirty

- Parent `54833fdf577f7b99ad52d4ac0cb8434e549988d8`, feat/retro-workstation, draft #9 updated. [German results](../VERIFICATION.md#round-twenty-nine-results) gained five public words per mode. Same strict exit 1. Core 16/16, both kits 29/29 and 25 synthetic queue repeats each, 427 checks on staging and extraction. Same 204 screenshots and 50 reports, 78 and 82 PE images, 18 simulated checks per scale per kit.
- MinGW ZIP 45,448,578 bytes SHA-256 `a18debd0c8a8db894cdcb9fb3901af9c631f303fc349343e407ccf7373f5266c`. MSVC ZIP 50,664,817 bytes SHA-256 `c1d40057a9fbdaa515855aa4644321689d6997354b45315ff46dc1ca92d64333`.
- At 3d26f79 [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50870740550) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50870748725) passed 7/8 jobs. Both Ubuntu matrices passed 424/424, but installed asynchronous GTK lost text in both and duplicated a selection on push. All four private comparisons passed 207/207. Plain Qt PR trial three failed before dummy input. Both Arch jobs passed at 54833fd, Ubuntu pending.
- Two new disabled-language tests failed on the parent. A first version also blocked a capitalized switch. [Development comparison](../VERIFICATION.md#round-thirty-development) retains the remaining 14 missed abrupt switches. MinGW Release Werror 16/16, engine 463/463, Python 29/29. Highest median p99 6.4 µs in three matched R00 pairs. Same nine matching checksums and two known French/English and European differences.
- Next isolate Qt source clear versus focus change, verify locked language results, packages and hosted checks and update #9. No change to owner gates. Installed GTK and strict language quality remain unresolved.

## 2026-12-22 — R01/R10 scratch snapshots after round thirty

- Parent `f3b99610d87b71321034cc5a965bad51abb83ca2`, feat/retro-workstation. [Strict and public results](../VERIFICATION.md#round-thirty-results) unchanged. Engine 463/463, core 16/16, both kits 29/29 and 25 synthetic queue repeats each, 427 isolated checks on staging and extraction. Same 204 screenshots and 50 reports, 78 and 82 PE images, 18 simulated checks per scale per kit. Reviewed compact dark typing and unavailable Fcitx screens.
- MinGW ZIP 45,449,490 bytes SHA-256 `5150bf80d54151ba8ec5e1123d3648e0e230d4404a3e4668266792e08a81f20b`. MSVC ZIP 50,665,587 bytes SHA-256 `3c74faa992aaedf9d8694f5f717c07dcad5f9bf2597cc000c032039d8e7c9f80`.
- At 54833fd [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50872301769) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50872310913) passed 7/8 jobs each, both installed GTK addresses lost their prefixes. At f3b9961 [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50874017400) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50874024727) also passed 7/8 each. Both Ubuntu matrices passed 424/424 and all 60 additional Qt transitions passed. Installed GTK produced `hôhôm ` and `manan@example.org` on push and `mple.org` on the PR. Unmodified GTK on the PR delivered the full address but cleared the selection late.
- [Separate timeout](../VERIFICATION.md#scratch-publication-and-input-order) on rapid setup in the private comparison. New probes preserve the deadlines. Python 31/31. Qt MinGW Werror offscreen exercised 15 clear and focus cycles in each of traced, untraced and manual configuration, no trace in manual configuration. Missing output directory exited 1. A separate local check replaced 1,000 snapshots and rejected a directory target without changing the cached state or leaving a temporary file.
- Next check native GTK compilation, timing and ordered delivery in hosted jobs, verify both kits and update #9. Installed GTK, intermittent scratch failures and language quality remain open. No live hook, system change or release.

## 2026-12-22 — R11 round thirty-one

- Parent `f205d895ad7026c9234203ea3b676d9ce84fd248`, feat/retro-workstation, draft #9. [Hosted evidence](../VERIFICATION.md#observed-delivery-at-f205d89) confirms both runs passed 7/8 jobs. Ubuntu passed 424/424 and both 15/15 browser comparisons on each runner. Installed GTK produced `hôhôm ` and `mana@example.org` on push, `hhôm ` and `m@example.org` on PR. Both pinned unmodified builds produced `manan@example.org`. All 828 private checks passed.
- Core 16/16, both kits 29/29 and 25 synthetic queue repeats each, 427 checks per stage and extraction, identical 204 screenshots and 50 reports, strict exit 1. PE checks covered 78 and 82 images. Simulated service passed 18 checks per scale per kit.
- MinGW ZIP 45,450,186 bytes SHA-256 `7574fb5024516b7f5eec3cb2a09fe48f68546f34699d0ee4a31c829d54bbeb7f`. MSVC ZIP 50,666,276 bytes SHA-256 `e06e0d7955ea8e4e042ca1c2dbdf67d6220f4f76b5ed78ffd3204ed2b223461a`.
- Five new tests exposed missing French and Spanish accents. [Development comparison](../VERIFICATION.md#round-thirty-one-development) covers training losses and English switches. MinGW Release Werror 16/16, core 474/474, Python 31/31. Three matched R00 pairs per mode, maximum median p99 6.4 µs. Nine checksums match, French/English and European retain the known differences.
- Next compare all frozen results and public partitions, investigate grammatical categories, verify packages and CI and update draft #9. Installed GTK and strict language quality still block release. Owner checks deferred.

## 2026-12-22 — R11 grammatical context comparison

- Parent `b8052cdd8340a4c04369e51acc3dca371f8b5a9e`, feat/retro-workstation, draft #9 updated. [Round thirty-one results](../VERIFICATION.md#round-thirty-one-results) include the additional Spanish literal change. Strict exit 1. Core 16/16, MinGW and MSVC 29/29 and 25 synthetic queue repeats each, 427 checks per stage and extraction. Same 204 screenshots and 50 reports, 78 and 82 PE images, 18 simulated checks per scale per kit.
- MinGW ZIP 45,452,978 bytes SHA-256 `1727efd79c4caca23dced36c97b26d27ff5b04d3032127285ea791dcc509ee40`. MSVC ZIP 50,668,938 bytes SHA-256 `eef6d972f8116c6cb07acb4e8a676816e6de8d23223e3a985d8a3d2383afd9e9`.
- Arch [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51047047536/job/157609359534) passed. Arch [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51047058227/job/157609396402) failed on installed GTK with `hômhôm `. Both private comparisons passed 207/207. Both Ubuntu jobs pending.
- Added a reproducible [offline grammar experiment](../VERIFICATION.md#grammatical-context-experiment). Python 35/35, two identical development runs with `--grammar`, ordinary `--history 3` replay checked separately. Neither alternative meets the switch safeguards. No training data or model distributed.
- Next verify the locked comparison on public test data, check German adjective and compound evidence and finish hosted audit. Installed GTK and strict language quality remain unresolved. No owner-dependent checks run.

## 2026-12-22 — R11 round thirty-two

- Parent `1f95ac9f149bccfca097fb94ec4a862d1c1d5527`, feat/retro-workstation. [Grammar test comparison](../VERIFICATION.md#grammatical-context-test-results) confirmed additional unwanted Spanish edits even with a dictionary veto. Runtime and evaluation corpora unchanged in that commit.
- Four new tests reproduced missing umlauts after German cues. [Development and switch results](../VERIFICATION.md#round-thirty-two-development) include 150,744 unchanged switch outputs. MinGW Release Werror 16/16, core 483/483, Python 35/35. Three R00 pairs per mode, highest median p99 6.8 µs and nine matching checksums, same French/English and European differences.
- At b8052cd all hosted jobs except Arch PR and the two pending Ubuntu jobs passed. The Arch PR installed trace showed preedit length three before selection notification. The field length reached 17 and then 7 after replacing 14 characters, producing `hômhôm `. Both private Arch jobs passed.
- Next verify strict and public results, ordered selection evidence, packages and remaining [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/51048657844) and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51048665150) checks. No change to installed GTK or to the deferred owner checks.

## 2026-12-22 — R11 everyday writing freeze

- Parent `4f174707963f973e5c3538a637ec1a4700effaab`, feat/retro-workstation. Round thirty-two strict exit 1, same 13/50 results. Core 16/16, MinGW and MSVC 29/29 and 25 synthetic queue repeats each, 427 checks per stage and extraction. Same 204 screenshots and 50 reports, 78 and 82 PE images and 18 simulated checks per scale per kit.
- MinGW ZIP 45,454,204 bytes SHA-256 `f6b979bd949106a3d0df3ecfc57a16bb9354e5acb6c9076f2e4b58024f5ff742`. MSVC ZIP 50,670,603 bytes SHA-256 `fc7bfdcfdb42c19049436e8c751505a2e61e9dccc752f42d82e9969ce6d772bc`.
- At b8052cd [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51047047536) passed 7/8 and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51047058227) 6/8. Both installed Ubuntu runs lost part of the Spanish address and failed selection replacement. All four private comparisons passed 207/207 and the 60 additional Qt transitions were ordered. At 4f17470 the Arch branch job duplicated `hôm` in the installed client, the Arch PR passed and both private clients passed. Ubuntu pending.
- Added four [independent everyday suites](../tests/quality/README.md#everyday-writing-after-round-thirty-two) with 1,665 scenarios. Replaced five reused inputs before scoring. Verified all 54 manifests and new coverage and uniqueness, Python 37/37. No engine replay on the new rows before this commit. Keep all earlier thresholds, files and failures.
- Next compare the four new reports and all earlier results across kits. Inspect pending CI and update #9. No deployment, live hooks or physical checks.

## 2026-12-22 — R01 immediate selection replacement

- Parent `3c347890d745bc482a59e56d3dc96731558ea242`, feat/retro-workstation. Updated draft #9 with the [everyday results](../VERIFICATION.md#everyday-writing-results). Core 16/16 and both Windows kits 29/29 each, 25 synthetic delivery repeats each, 427 checks per stage and extraction, capture stopped. Matching 204 PNGs and 54 reports. Strict exit 1. Verified 78 and 82 PE images and 18 simulated checks per scale per kit.
- MinGW ZIP 45,454,385 bytes SHA-256 `a7fdb9354769db8a93531bf5e013daec8e7edece2b8ff8744d33e29492cf5592`. MSVC ZIP 50,670,769 bytes SHA-256 `214d8fb1b42070d2d4e720ac721d2d1207e553bc76c4f38eca93e9307c0f5f1a`.
- At 4f17470 the branch passed 6/8 and PR 7/8. Both Ubuntu jobs failed on stock and unchanged GTK. At 3c34789 [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/51051341855/job/157623963100) passed and [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51051352187/job/157623997577) produced `hômhôm ` with installed GTK. Both private comparisons passed 207/207. Ubuntu pending.
- [Checked callback order](../VERIFICATION.md#selected-replacement-order) on 1,100 archived burst traces. Python 40/40. Next inspect the new guard on hosted runners and test grammatical evidence for French and Spanish on development text. Installed async GTK and language quality remain release blockers. No physical or owner-dependent checks.

## 2026-12-22 — R11 round thirty-three

- Parent `32fce919e3dfe89ce3ab42256b0f1ec809391960`, feat/retro-workstation. Draft #9 updated. Core 16/16, Windows 29/29 per kit and 25 synthetic delivery repeats each. Same 54 strict reports (exit 1) and 204 screenshots. 427 checks per stage and extraction, 78 and 82 PE images, 18 simulated checks per scale per kit.
- MinGW ZIP 45,455,140 bytes SHA-256 `55a1a488dfbc1a8ca4be083e24b9cf0fe9cec14a888f10b42bac6dfb5ddec2de`. MSVC ZIP 50,671,532 bytes SHA-256 `a7256cbf6fea657cb7ebcd39e54488ae81a6d75b3e77f39df9ad3ba913c987b0`.
- At 3c34789 [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51051341855) passed 7/8 and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51051352187) 6/8. Both Ubuntu installed and unmodified GTK lost address characters. All 60 Qt transitions were ordered and all four private comparisons passed. At 32fce91 the two Arch jobs passed and each logged 14 single replacements. Ubuntu pending.
- Four new phrase checks failed before implementation. [Development and training comparison](../VERIFICATION.md#round-thirty-three-development) after revision. Werror core 16/16, 497 engine checks, 40 Python tests. Three R00 pairs per mode, highest median p99 7.2 µs. Nine matching checksums, unchanged French/English and European differences.
- Next compare all 54 files and public tests, inspect hosted order checks and verify the new runtime in both Windows kits. Release remains blocked on installed GTK and typing quality. No live hook or owner-only checks.

## Holiday branch • R01 callback replay from 6344475

Replayed the documented 1db8ec2 installed and private editor callbacks
offline. Only clear-before-first-letter passed across seven possible
Backspace replay positions. A nonempty restart (7 → 1 → 18) incorrectly
passed before the checker change. All 21 test_linux_desktop.py tests
now pass. Preserve a per-context barrier through GTK dispatch and reset
on both unhandled replies and ForwardKey, cancel on focus change as in
the private patch. FIFO request completion alone leaves the replay race.
An addon cannot retract the earlier committed word. No installed fix or
live trial here (GTK3 and Fcitx5Core pkg-config dependencies absent).
Push run 51055017876 failed linux-input-method, job log redirect forbidden.
Next verify installed delivery on a supported runner.

## Holiday branch • GCC 14 Release from ada9135

GCC 14 -O3 -Werror=restrict diagnosed possible overlapping memcpy in
std::u32string::resize at CompositionSession.cpp:98 and then in
auto_english_audit.cpp:31. Both call sites already clamp removal to
the current size. Use suffix erase to express shrink-only behavior.
Core Release with app off and Werror on passed 16/16 including the
English audit, versus the 6344475 baseline at -O2 (16/16).
One matched -O2 benchmark pair per mode, 160 repetitions each, gave
identical checksums for all eleven modes. No timing claim.
The complete strict report matched byte for byte (exit 1 for both).
Next retain the failing gates and compare training-only proposals.

## Holiday branch • independent comparison from 9bc07db

Recovered the four Ubuntu logs via GitHub after the CLI redirect failed.
Each serialized run logged 207 passes, each installed and unmodified
run failed the clear check. See [verification](../VERIFICATION.md#gtk-delivery).
All 44 Python tests passed. Replayed 6344475 using --history 3 test
and --diverse dev then test. Three French gains per French-enabled
profile, zero Spanish gains on test. No runtime promotion. Strict 13/54
unchanged. Next pursue upstream GTK delivery and broader independent
language evidence. Native packages and physical checks remain open.

## Holiday branch • R01 and R16 from 773f34d

Arch PR failed installed selection order with a duplicated h. Ubuntu
failed the installed and unmodified clear order in both runs. See
[the job comparison](../VERIFICATION.md#draft-10-dispatch-follow-up-at-773f34d).
The pinned GTK 5.1.8 source accepted the private patch with zero fuzz.
Compiled the extracted cancellation functions with C++17 and Werror.
The stale cache regression failed before and passed after the patch.
Python 45/45, core CTest 16/16. No system module, language changes,
live input or native desktop acceptance. Next inspect fresh CI callback
summaries and verify the amended private module. Installed delivery
still requires a frontend fix outside the addon.

## Holiday branch • R11 generation versus ranking at 80a5804

[Daily audit and reproduction](../VERIFICATION.md#r11-daily-error-audit-at-80a5804).
Of 62, 63 and 93 missed words with available French/Spanish spellings,
56, 61 and 81 were filtered before ranking. A training-only logistic
comparison gained one daily Spanish passage but lost a European disabled
case elsewhere. Keep the runtime unchanged. Locked weights matched on
dev and test. Replaying with the stage probe reproduced all prior audit
output. Core 16/16, Python 48/48. Strict 13/54, exit 1 and byte-identical
report. Next test eligibility against matched plain and switch controls.
No changes to frozen inputs, runtime, packages or GTK. Use local checks
for this offline-only commit to avoid repeating the desktop workflows.

## Holiday branch • R11 eligibility from d8b3e95

[Matched contrasts](../VERIFICATION.md#r11-matched-eligibility-contrasts-at-d8b3e95)
used two temporary builds of the actual core session. Development
gained 436 final words, lost 157 plain controls and four conflicts.
The locked evaluation gained 32 and lost 15 plain controls. Reject
without another scoring round. All 51 Python checks passed. No change
to product code, frozen corpora, CI or the installed desktop. Leave
the last full quality and latency measurements in place. Further work
needs independent causal-intent judgments on representative text.

## PUD freeze from c3cbfe6

Checked pinned licenses, all 1,000 aligned source IDs, 12 prior corpus
hashes, fixture overlaps and two synthetic tests. Froze 34 French and
29 Spanish matched pairs in [the pilot](PUD-PILOT.md) before scoring.
Next run the unchanged native selector. No corpus text committed.

## PUD replay at ee04b97

The unchanged native runner restored 12/34 French and 2/29 Spanish
accent targets. It preserved 33/34 and 26/29 plain words respectively,
with the same totals in European. Keep R11 open. No scoring changes.

## R01 queued transitions after b2116cb

At 80a5804 installed Ubuntu replayed selection after preedit, leaving
a doubled Vietnamese word. The other installed trace lost the address
prefix when clearing after the six-letter preedit. Preserve those checks.
The new comparison queues a complete replacement including the delimiter
behind Ctrl+A and Backspace, changing modes between confirmed scratch
edits. Run installed first, then private. Require the full address,
Vietnamese, French and European results and clean focus, preedit and
other fields. Print only bounded reset timing and queue metadata.

In the private frontend only, keep the reply owner during nested GTK
dispatch. If forwarding a shortcut invalidates that owner, ignore
further ForwardKey events from the detached batch and defer new requests
until the old callback returns. The extracted state test passed C++17
Werror, ASan and UBSan. Python 54/54. Core runner confirmed the three
automatic phrases. Zero-fuzz patch applied to pinned upstream source.
Next check both hosted scratch environments. No installed fix claimed.

## R01 controller readback from d0905db

Arch push 161035597357 and PR 161035610942 built and passed native
21/21. Installed GTK began replacement before clearing and duplicated
a partial address. The private module delivered the address and showed
three reset callbacks before new preedit on the push. Then both private
runs produced literal hoom. The probe supplied the settings ID auto
after Spanish, but Fcitx requires the enum label Automatic. An invalid
Mode returns from Engine::setConfig without applying the selection.
Existing rapid cases also sent es and auto, so their mode assertions
need revalidation. Correct all three call sites and confirm the Mode and
Method in the returned config before input. Regression failed on the
old ID, now Python 55/55. See [scratch procedure](GTK-DISPATCH.md).

## R01 and R10 follow-up at a55efcfb437251ba54b64f86443924ca03ce9e95

[Four native jobs and callback evidence](GTK-DISPATCH.md#results-at-a55efcf).
Each passed 21 native tests, 231 private GTK checks, 12 private transitions
and six forwarded Tabs. The installed comparison failed on both distributions
and unmodified upstream failed on Ubuntu. Both runs 6/8. Keep installed
delivery blocked. Local Python 55/55, core 16/16. The patch applies with
zero fuzz at 5.1.8 and upstream 078d30f, only 5.1.8 ran in private CI.
No upstream submission, production patch, installation or real input.

## Private GTK boundary checks from a0d10ce224d0282d321034ec6d1186fa5498ff15

- Applied the patch with zero fuzz to ecd4193 and 078d30f. Both extracted reply tests passed with C++17 warnings as errors and ASan/UBSan. Verified 513 accepted events in order, explicit rejection, cancellation, nested signals and late replies with stand-ins. Timing parser accepted known intervals and rejected empty, reversed and rejection traces.
- Python 55/55 and Release core 16/16. No production selector or scoring changes. Real disconnect recovery and lossless overload remain blocked as detailed in docs/GTK-DISPATCH.md.

## R11 development audit at 879a154c644e857a1481d33f86495e0d137228a9

- [Productive endings](../VERIFICATION.md#r11-productive-endings-on-development-data-at-879a154) transferred correctly on five European rows, incorrectly on one French and one European row. Insufficient support for a runtime policy. No use of PUD or independent labels. Python 56/56 including spelling exclusion, profile isolation and mixed support.

## R10 hosted comparison at 879a154c644e857a1481d33f86495e0d137228a9

- [Job evidence and transition latency](GTK-DISPATCH.md#results-at-879a154). Four private runs passed 231 checks each on ecd4193 (Ubuntu) and 078d30f (Arch). Installed GTK still failed in all four. Both workflows passed 6/8 jobs, including desktop Windows and macOS input method. No production integration.
- Subsequent 01b35eaf738afaceec5ef5516caee2e959c841fc adds the offline suffix diagnostic and test only. No second hosted matrix for analysis or evidence. Keep the draft blocked on GTK delivery, language quality and physical gates.

## R10 interruption harness from a4d72c5af6e2b016df52144917c84a143bfaf510

Both frontend pins applied with zero fuzz. Extracted callbacks passed C++17 Werror and ASan/UBSan, including active transport error and unknown result rejection. Python 57/57, Release core 16/16, shell syntax and D-Bus PID format checked. Local GTK and Fcitx development dependencies unavailable. Hosted private desktop evidence pending. See [fault procedure](GTK-DISPATCH.md#disposable-daemon-interruption).

## R10 private interruption at f53a083ca21ea388a72459db9ef6503dacc9d291

- [Four jobs](GTK-DISPATCH.md#hosted-interruption-results-at-f53a083) verified both real daemon interruptions through independent input. One press lost, one release canceled, no stale edit observed. The final append failed in all four runs. Both matrices 6/8, installed GTK remains blocked.
- Reproduced full selection on return in a disposable GTK 3 editor. Verified original and corrected behavior using direct synthetic GDK events on that editor only. Added a source preservation and insertion point check. Python 58/58. No second hosted matrix. Corrected full Fcitx append still needs native verification.

## Native GCC 14 and R10 from ead0d6e1bc91162448fce2d1297f636f3d4d0efc

Release Werror diagnosed overlapping memcpy in preview string resize.
Use suffix erase with the same clamped count. Native CTest 21/21.
[Corrected append](GTK-DISPATCH.md#corrected-append-at-ead0d6e)
passed both private pinned clients. No global installation or installed replay.

## R01/R04/R07/R13 native settings from 44f96d2

Qt 6.8.2 exposed only the current selection as the application picker name.
The new full-ID and rename checks both failed before adding an accessible
description that tracks the row. Afterward 44/44 live and 7/7 unavailable
checks passed via verify-linux-desktop.py --clients gtk-wayland --verify-settings
on private Fcitx 5.1.12, including source switching, confirmed mode, rule
validation, protected malformed settings, keyboard Tab and 256-character ID
at 640×560. Native Release Werror CTest 21/21. Captured 32 minimum-size
setup snapshots (4 routes × light/dark × 100/125/150/200 percent).
No physical assistive technology acceptance.

## R01/R04/R07/R13 Qt Quick from df113eb

The first 820×740 screenshot sometimes cropped the 920-wide layout.
Waiting for a presented Qt Quick frame before measuring fixed the capture
without changing the theme, column thresholds or watchdog. See VERIFICATION.md.
Linux app Release Werror 25/25 and three additional scale checks passed.

## R16/R17 source review from 0948a43271f63698f9f2be7e0d6f70e3be544e8a

[Acceptance audit](RETRO-ACCEPTANCE.md#draft-10-source-audit-at-0948a43)
separates cloud evidence from physical checks. No further production change
identified. Public build.yml supports push and pull_request only. Verify
the audit commit and record hosted evidence on draft 10.

## R14/R15/R17 audit from 5f2a481304c734ef14af27995138efca355c5780

- Git tree src/core 5ba4ad83e368983e5630caf0f969ae791bb15bed and benchmark blob d70539220754e3e0fc37c1fea9dae6414770b0dd match 9bc07db. Versus 6344475 the core changed bounded suffix resize to erase. Fresh GCC Linux replay against the retained baseline matched all eleven checksums at 160 repetitions (139,360 samples per mode). Largest current p95/p99 across modes 5.699/18.779 microseconds. Single run with differing build flags, no relative speed or Windows timing claim.
- Hook tree 7689131575843a3914eba4a85c66466bc75dcb59, Diagnostics.cpp 6121a03d09da095ed596f9eae01e5fb2c30426ce and startup log test c7b6169d235963123d9336d1afafbd02ef779283 unchanged since 6344475. Startup privacy passed locally. No inference about binary contents.
- Python 59/59 with synthetic portable ZIP preflight. See RELEASE.md for the clean x64 developer-shell commands. No Windows ZIP produced. The sole hosted workflow runs on push and PR, includes installed GTK and automatic artifact uploads, and has no scoped dispatch. The completed Visual Studio build did not retain a reusable package input. The runtime script expects the executable, manifest, hook DLL and full CTest XML in one Release directory. The documented Ninja wrapper provides this layout. Windows execution, import review, real archive scan and clean machine acceptance remain open.

## R15 hosted packaging integration from c2c6586

Use the existing x64 Visual Studio Release binaries, pinned Qt and hook
source. Preserve CTest JUnit in the build root. Stage, audit and recheck
the ZIP in runner temporary storage only. No new uploads or permissions.
Python 59/59. Parsed workflow comparison confirmed all other jobs and
the Windows preview upload are unchanged. Record hosted results on PR 10.

### R15 portable scanner after 0fffb69

The previous hosted rejection did not identify a member. Independent Windows
PySide6-Essentials 6.8.3 abi3 Qt6Network.dll SHA-256
`89c144105c64aafa38d35ce715cd8ec6a3a642ecf9b363dbf68eb03edbd64d28`
has the four padded strings at offset 1189912 with 32-byte stride. Verified
the scanner against those bytes locally. CI independently compares the entire
member with the installed kit. Python discovery passed 60 tests, including
tampering, malformed and extra key material, tokens and diagnostic redaction.
Workflow YAML parsed. Hosted results belong to the tested PR revision.

### R15 deployment filter correction

e165b53 push 52122140810 and PR 52122145004 each passed Windows 29/29 and
427 staged checks. Member 16 matched the external kit parser table. Member 78
failed the key rule (SHA-256 d1788200c8b7b8a4ba2effcda1f26b646e09def811412dfed678787323ab8443).
Its identity remains unproven. No additional scanner exceptions.
[Qt v6.8.3 source](https://github.com/qt/qtbase/blob/v6.8.3/src/tools/windeployqt/main.cpp#L977)
conditions the disabled plugin type filter on verbosity. Use level 1 and
assert all three previously excluded directories are absent before archiving.
Checked source condition, command and assertion placement locally, Python 60/60.

### Dec 29 — unfinished list edits and installed ordering

At 3245717 Apply saved only staged entries. A pending executable was
cleared after save and a pending word could be omitted despite success.
The desktop now explains how to finish or clear the pending input, keeps
Discard available and withholds Apply until then. Windows rule coverage
is conditional on adapter support. Linux no-hook desktop-smoke-light
went from 1 failure in 412 checks to 412 passes. Full desktop CTest 25/25
in an isolated display and Python discovery 60/60 passed. Self-review
covered staged list changes, conflicts, removal confirmation and discard.
The Linux minimum-size preferences screenshot showed the normal language
section, not the Windows executable editor. See GTK-DISPATCH.md for the
observed final clear and missing editor acknowledgement. No engine,
input protocol or thresholds changed.

### Dec 29 — pending settings on ordinary exit

At 53181fc a no-tray close accepted an unfinished literal entry (1/414
failed). The private native settings probe closed while editing a saved
ID without offering Cancel (1/46 failed). Qt Quick now routes tray and
footer Quit and no-tray close through the same Cancel-first confirmation.
Window hiding keeps drafts. A changed executable cannot be overwritten
by opening another row. The native close and refresh checks include the
inline editor before its value reaches the table. Qt session saving
bypasses the prompts. No hook or daemon policy changed.

Local self-review and tests with synthetic settings and capture stopped:
desktop CTest 25/25 including light 421 checks, dark keyboard discard,
clean tray exit, re-entry and external list conflict. Native CTest 21/21.
Private headless Sway verify-linux-desktop.py --clients gtk-wayland
--verify-settings passed 47 connected and 7 unavailable checks. Python
discovery 60/60. Windows-only checks and exact build evidence tracked
on draft 10. Session shutdown, real notification area and device behavior
remain outside this test.

### Dec 29 — application profile identity at reload

At f872d9c, the no-hook editor failed both reorder and removal checks.
The smoke creates temporary JSON profiles in isolated settings, opens
the later ID, inserts a profile before it and removes the selected file.
Use IDs for original and selected mode, derive the index and reject staging
on mismatch. Only an explicit activation selects another ID. Diagnostics
Reload rules synchronizes Windows settings before rebuilding engines and
refreshes a clean list. Preserve pending input, staged lists and the original
conflict baseline. Self-review included the missing-mode label, stage action
and mode selection, with no capture. Linux app CTest 25/25, light smoke
431 checks, Python discovery 60/60. Linux exercises the actual hidden QML
model. Windows exercises the visible adapter and second-writer cases.

### Separate campaign investigation, no campaign changes

Scratch Linux Fcitx 5.1.12 using the existing native build with separately
compiled revision-specific engine objects and diagnostic output before
tests/test_fcitx5.cpp:677. Both e00552b and e5ce5da produced editor
`très interessant Strasse `, FR+EN, saved test.editor=auto-fr-en and
default label DE+EN. Only the client text changed from `tres Straße `
(181/181) to `tres Strasse ` (180/181).

At e5ce5da in src/core/auto/AutoRuleEngine.cpp:1236, replacing only the
final disjunct `cue_ == Cue::DisabledFrenchOrSpanish` with
`(cue_ == Cue::DisabledFrenchOrSpanish && !entry.foldedGerman)` restored
181/181 adapter and 523/523 core checks, including Raeder and Koerner.
The shared disabled cue vetoed even a case-fold-equivalent sharp S.
This candidate also yielded `Libro de Straße` for `Libro de Strasse`
in an extra exploratory contrast. If Strasse is a name here this is wrong.
Keep this a handoff for review of ambiguous name versus noun intent,
without changing the campaign, this draft's scorer or any assertion.

### Dec 29 — first-stop Qt diagnostic after e20e8cf

The Ubuntu 52487694434 Qt abort needs a stack. Opt-in child GDB now
records bounded symbol names and line numbers with no external attach,
auto-loaded scripts, online symbol service or raw debugger output.
Local GDB 16.3 fixture retained exits 0 and 23, SIGABRT as -6, both
threads and the 40-frame cutoff without path, argument or stderr
canaries. Python discovery with ST_TEST_QT_GDB=1 passed 62/62. The
isolated Debian Qt 6.8.2 Wayland addon command with --trace-input and
--qt-crash-stack passed 48/48 including mouse placement, repeat, pause
and resume. A broken pipe followed the last check without an editor
abort. This is instrumentation evidence only. No default CI changes.

R00–R17 self-review found no new reproducible product fault in this
slice. Do not close the installed GTK ordering gate, infer a Qt crash
cause without a failing stack, change R11 thresholds or certify physical
Windows/Omarchy/macOS behavior. The campaign composition handoff remains
separate in draft 10. No new hosted matrix for the opt-in diagnostic.

### Qt signal delivery review after cb4e4fe

The disposable handled SIGUSR1 fixture exited 138 instead of zero before
this change. Signal stops now reach the inferior. Only confirmed termination
can publish a matching bounded trace. Verified normal exits 0, 23 and 134,
handled SIGUSR1 exiting zero, direct SIGABRT and handled SIGUSR1 followed
by SIGABRT (both reported -6). Missing, incomplete and timed out debugger
runs fail separately. Python discovery with ST_TEST_QT_GDB=1 passed 63/63.
Real isolated Qt Wayland --qt-crash-stack --trace-input passed 48/48 and
recorded exit=0. A broken pipe followed the final pass without an editor
crash. No change to the normal gate, system settings or hosted workflow.
