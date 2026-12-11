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
