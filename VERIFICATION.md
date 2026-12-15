# Verification

## 0.7.0 Windows portable candidate

Source `55ffaadad2918e9f2394ce6b47dea84f4ae13278` is based on the published
Linux 0.6.1 source `5a82ea16ae25f5ed75dd17c74c5b7cd398ad7e8e`. The
Windows x64 MinGW 13.1.0, Qt 6.11.2, libuiohook 1.2.2 Release Werror
build passed **25/25 CTest suites** with the Windows interactive probe compiled.

The local ZIP is `build/rc-55ffaad/schnellerTyp-e-0.7.0-windows-x64-mingw.zip`
(44,966,762 bytes). SHA-256 is
`e769deecdeec26924b91c184cd5f244f1ccfb0c316da956e72dd65c478a17a7f`.
The verifier checked the archive and file hashes, x64 executable and DLL
headers, release layout and licenses. It then extracted into a space and
Unicode path and passed **245/245 application checks** with a Windows-only
PATH and capture disabled. About and the redacted diagnostic report matched
the source SHA. The seven build smoke profiles cover five light/dark and DPI
combinations, a 14-point dark font and an isolated System colors palette.
The normal profiles passed 245 checks each, large text passed 269 and System
colors passed 247. The hosted MSVC 2022 and Qt 6.8.3 desktop job also passed
at `55ffaad`. [Hosted Windows check](https://github.com/peteVo/schnellerTyp-e/actions/runs/49558117334)

A PE import scan of the extracted candidate covered 78 executables and DLLs.
It resolved 338 imports from the package, 221 from Windows system modules
and three from Windows API sets.
The final ZIP also verifies the GCC and winpthreads license text. The portable
executable is unsigned. The Qt deployment tool reported unavailable
optional D3D12 compiler DLLs. The offscreen check completed without them.

An isolated upgrade check wrote the profile through the published 0.4.0
Settings implementation. 0.7.0 read the legacy mode, capture preferences,
shortcut, VNI and personal literal settings with default appearance and no
application rules. After it saved the two new settings, the 0.4.0 reader
reopened the same profile and verified its original values. This used a
private INI file in a Unicode path.

The [next exact branch check](https://github.com/peteVo/schnellerTyp-e/actions/runs/49381665354)
passed Clang ASan/UBSan core 16/16 and the Arch native package test suite
20/20. Arch built `schnellertype-e-fcitx5-0.7.0-1-x86_64.pkg.tar.zst`
from `aabdc16b211dcd195f016a3383c369f1fe63cb54` with GCC 16.2.1, Fcitx
5.1.25 and Qt Base 6.12.1. The 3,138,081-byte package has SHA-256
`4e5c896edf4ca8d28d264c3064ef8230be0fab15c0b7f64cb4dd7a9e0b12e6fb`.
The runner retained the checksum and layout evidence. No native package
was installed. The same source passed 17/17 in the macOS adapter job.
That hosted bundle's Mach-O deployment target was macOS 26.0.
Registration and native typing remain physical tests.

Reproduce the build and smoke with the [local packaging instructions](RELEASE.md#local-windows-070-candidate).
A clean Windows machine, actual hook operation and physical accessibility
checks remain pending. [Physical acceptance](PLATFORMS.md#physical-acceptance-and-approval)

All four independent held-out profiles miss the 95% positive gate and
change some valid raw spellings. Spanish also changes one item in a
disabled-language passage. Every independent technical/literal and Escape
case passes. The Linux compound-commit changes address reproduced AltGr
reordering. General shortcut delivery remains under investigation. [Traces and CI links](docs/DEVELOPMENT-LOG.md)

### Queued GTK shortcut reproduction

In an isolated native Linux build with the desktop probes and headless Sway
dependencies available, run this from the repository root.

```sh
python3 tools/verify-linux-desktop.py --build-dir build --clients gtk-wayland \
  --gtk-delivery-repeats 2 --gtk-delivery-backlog --key-delay-ms 5 --trace-input
```

Run the same command separately with `--engine keyboard` and with `--gtk-sync`.
The harness creates a private session and suspends only its synthetic GTK editor
while queuing Ctrl+A followed by `hoom ` over the marker `replace 12345 `.
The expected result is `hôm ` with the addon or `hoom ` with plain Fcitx.
Keep the trace even if a subsequent run passes.

On [Arch at dd39e30](https://github.com/peteVo/schnellerTyp-e/actions/runs/49630666356/job/152850557038),
the second async addon trial produced `replace 12345 hôm `. The trace records
the document growing from 14 to 18 characters **before** GTK replayed Ctrl+A.
Both controls passed 8/8. The [GTK 3 frontend at 5.1.8](https://github.com/fcitx/fcitx5-gtk/blob/5.1.8/gtk3/fcitximcontext.cpp#L556-L595)
queues unhandled events in the asynchronous callback. The addon cannot assume
that the application has acted on a forwarded shortcut before its next commit.
This affects the tested Arch stack as well as Ubuntu. A passing comparison
with synchronous processing does not establish a general fix. Keep this
release gate open pending a frontend ordering fix or verified mitigation.
The owner can forward the synthetic reproduction to fcitx5-gtk with the
version list, trace and plain/synchronous controls from the Arch artifact.
Retest the original asynchronous path before clearing the gate.

At `aca9f04`, both hosted runs passed all eight jobs. The PR artifact
records 424/424 across four desktop clients, both independent GTK passes at
103/103, 19/19 settings widget checks and both rapid password comparisons
at 15/15. All three 5 ms GTK comparisons passed 24/24 and all three queued
runs passed 8/8. The earlier async Ctrl+A failure remains a release blocker.
[PR run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49554172325) · [Branch run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49554161403)

The [e6a9d34 private Linux run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49380220320)
passed 424/424 across GTK Wayland, Qt Wayland, Qt XWayland and Chromium
XWayland. The separate asynchronous and synchronous GTK runs each passed
103/103, native settings passed 19/19 and both rapid Chromium dummy password
comparisons passed 15/15. The live macOS and Linux physical gates are separate
from the hosted results.

## 0.6.0 multilingual candidate — 29 November 2026

Candidate source `a3eba30841563bbedaaef95c220e565ff5c2d524` on
`feat/multilingual-typing`. The milestone log records the baseline
`e519eca457de25bffe802791c8f7124fff30c930` and the earlier Phase 1 gate.
[Development log](docs/DEVELOPMENT-LOG.md)

### Local builds and package

- Release builds with compiler warnings treated as errors passed all CTest
  suites for shared core (16/16), native Fcitx (19/19) and the full Linux Qt
  app (17/17). The native run includes 169 loaded-addon checks and 41
  settings checks. The Qt app reported version 0.6.0 and initialized with
  capture and tray disabled. Its isolated UI smoke passed 66/66 checks.
- All 47 standalone and new Automatic Windows scratch samples passed
  shared-engine replay on Linux. The physical hook and delivery checks are
  part of Windows acceptance. [Platform handoff](PLATFORMS.md#physical-acceptance-and-approval)
- The Python 3.12 generator fixture suite passed 3/3 and all verification
  scripts compiled. The pinned wordfreq input reproduced both checked-in
  dictionary includes byte for byte.
- The Debug Werror core run under AddressSanitizer and UndefinedBehaviorSanitizer
  passed 16/16 suites with leak detection enabled. The full 30,000-word English
  audit passed with zero recovery, edit bounds or reset-determinism failures.
- The x86_64 Arch build ran all 19 native suites and produced
  `schnellertype-e-fcitx5-0.6.0-1-x86_64.pkg.tar.zst` and the optional
  debug package. Archive inspection confirmed the addon, Status & Setup,
  Fcitx descriptors and three licenses. The addon descriptor reports 0.6.0.
  Both checksums verified locally. [Arch package guide](packaging/linux/fcitx5/README.md)

The 1,604,277-byte main package from the candidate archive has SHA-256
`258ea219bf7d712b604a56c487c81cd9f4f0a72d9f0f72a4ab36605e2d372fb5`.
The local build did not install either package.

### Private Linux desktop

The staged addon passed 420/420 checks at 20 ms per key in a private Sway
and D-Bus session. This exercised both standalone modes, all four stable
new Automatic profiles and the legacy regressions. Scenarios include
German-layout AltGr, app fields, synthetic password bypass, undo,
literal recovery, caret edits and pause/resume.

| Client | Checks passed |
| --- | ---: |
| GTK Wayland | 102/102 |
| Qt Wayland | 105/105 |
| Qt XWayland | 105/105 |
| Chromium XWayland | 108/108 |

Chromium uses XWayland with the Fcitx GTK module. The earlier native
Chromium Wayland diagnostic below records the limitation of that route.
At 5 ms per key, the separate Chromium XWayland synthetic password
comparison passed 15/15 with the addon and 15/15 with plain Fcitx.

### Hosted checks

Both Actions runs for the exact runtime candidate passed all six jobs.
Core passed on Linux, Windows and macOS. The remaining jobs built the Fcitx
and InputMethodKit adapters and the full Windows Qt/MSVC app and scratch
probe. The hosted Linux PR artifact records 420/420 matrix checks and
15/15 in each rapid password comparison.
[Pull request run](https://github.com/peteVo/schnellerTyp-e/actions/runs/46268622504),
[push run](https://github.com/peteVo/schnellerTyp-e/actions/runs/46268617829)

### Automatic quality

The native composition runner types original synthetic fixtures and compares
the complete commit, including literal and Escape recovery cases. The fixed
development gates and independently authored evaluation sets meet the
pairwise targets of 95% exact positive conversions, 99% literal
preservation and complete ambiguity, disabled-language and recovery
preservation. The first evaluations exposed false positives. The fixtures
stayed fixed while the arbitration changed. [Corpus files](tests/quality/)

| Profile and set | Positive | Literal | Ambiguous | Disabled | Recovery |
| --- | ---: | ---: | ---: | ---: | ---: |
| English + German development | 22/22 | 17/17 | 6/6 | 4/4 | 4/4 |
| English + German final | 38/38 | 51/51 | 12/12 | 10/10 | 7/7 |
| English + French development | 20/20 | 22/22 | 9/9 | 4/4 | 4/4 |
| English + French prior evaluation | 35/36 | 56/56 | 16/16 | 16/16 | 8/8 |
| English + French final | 33/34 | 50/50 | 14/14 | 10/10 | 7/7 |
| English + Spanish development | 22/22 | 22/22 | 8/8 | 4/4 | 4/4 |
| English + Spanish prior evaluation | 43/45 | 60/60 | 20/20 | 16/16 | 10/10 |
| English + Spanish final | 42/43 | 53/53 | 17/17 | 10/10 | 7/7 |
| European evaluation | 13/13 | 15/15 | 8/8 | 2/2 | 3/3 |
| Five-language experiment | 8/10 | 3/10 | 4/4 | 1/2 | 4/4 |

The final French and Spanish misses left `Repetez` and `increible` as
typed. The five-language experiment altered ordinary English and remains an
explicit opt-in. Standalone compose is available for exact accent entry.
[Typing guide](docs/TYPING.md)

## 0.7.0 language and performance evidence

### Expanded automatic quality

The frozen pre-change corpora are recorded in [tests/quality/README.md](tests/quality/README.md).
The table gives the initial and final exact positive counts after three bounded
scoring rounds. The run used Qt-independent MinGW 13.1 Release with warnings as errors.

| Profile | Baseline positive | Final positive | Literal | Ambiguous | Disabled | Recovery |
|---|---:|---:|---:|---:|---:|---:|
| German + English | 145/151 | 147/151 | 162/162 | 50/50 | 32/32 | 32/32 |
| French + English | 117/152 | 129/152 | 162/162 | 50/50 | 32/32 | 32/32 |
| Spanish + English | 130/157 | 135/157 | 162/162 | 50/50 | 32/32 | 32/32 |
| European | 91/105 | 91/105 | 162/162 | 54/54 | 20/20 | 8/8 |

German meets the 95% positive target. French, Spanish and European remain
below it. The strict replay exits nonzero for those three profiles. Historical
CTest passed 16/16. The replay still misses cognates, words where a grammatical
reading determines the accent and some otherwise unambiguous rare spellings.
An identical typed prefix can require different French and Spanish accents.
The stable engine leaves `reunion` literal. The user can type the accented
spelling or use the corresponding explicit compose mode. Escape restores a
current automatically edited word before commit.

For each pairwise profile, run the following command with `de`, `fr` or `es`.
Use `auto-european` and `tests/quality/retro-european.tsv` for the mixed corpus.
The working directory is the source root.

```powershell
build-retro-core/schnellertype_automatic_quality_tests.exe auto-fr-en tests/quality/retro-fr.tsv
```

### Independent held-out replay

The `holdout-070-*.tsv` inputs and SHA-256 values were frozen at
`013f6317eb9f8a6c026f33219446e2a62b191496` before scoring. The independently
built Win64 candidate and Qt-independent core produced identical output.
Use the strict runner above with `tests/quality/holdout-070-fr.tsv` for the
French pair and the corresponding file for the other three profiles.

| Profile | Exact positive | Literal | Ambiguous | Disabled | Recovery | Exact conversion precision |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| German + English | 135/160 | 176/176 | 53/55 | 32/32 | 32/32 | 135/137 |
| French + English | 123/160 | 176/176 | 54/55 | 32/32 | 32/32 | 123/125 |
| Spanish + English | 117/158 | 176/176 | 52/55 | 31/32 | 32/32 | 117/121 |
| European | 67/108 | 176/176 | 86/91 | 32/32 | 33/33 | 67/104 |

Against the same frozen inputs, the saved R00 baseline `b93af62` had the
same positive, ambiguity, disabled and recovery counts. It preserved
175/176 literals in French, 175/176 in Spanish and 174/176 in European.
The campaign preserves `etude` and `quiza` after command options in those
scenarios. No other held-out outputs differed between those two revisions.

The runner's recall is the exact positive fraction. The precision denominator
counts scenarios with any change. Among failed positives, 25 German, 36
French, 41 Spanish and nine European scenarios remained literal. One French
and 32 European scenarios changed without matching the full expectation.
The separate ambiguity misses include modern German `schoss`, French `foret`
in the sense of a drill bit and Spanish `catalogo` used as a verb.
Spanish also changed `jardin` in a French sentence. Current-word Escape,
explicit composition and per-app literal mode are available. All four
independent commands exit `1`. The previously bounded scoring changes remain
in place while the quality threshold stays open. [Corpus method and hashes](tests/quality/README.md#independent-070-evaluation)

### Hidden five-language experiment

The scratch comparison gated Vietnamese in `auto-multilingual` when there was no
established Vietnamese context and the current raw token was at most
two letters or attested at 400 or above in the English, French or Spanish
tables. The candidate then used the existing European fallback. Explicit
Vietnamese composition was outside that arbitration.

| Corpus | Shipped policy P/L/A/D/R | Scratch policy P/L/A/D/R |
|---|---|---|
| `all-five.tsv` | 8/10 · 3/10 · 4/4 · 1/2 · 4/4 | 9/10 · 10/10 · 4/4 · 1/2 · 4/4 |
| `retro-five.tsv` | 17/20 · 8/18 · 3/6 · 3/4 · 6/6 | 20/20 · 17/18 · 4/6 · 3/4 · 6/6 |
| `retro-european.tsv` as a stress test | 61/105 · 138/162 · 31/54 · 0/20 · 8/8 | 82/105 · 161/162 · 46/54 · 0/20 · 8/8 |

P, L, A, D and R count exact positives, literals, ambiguity, disabled-language
and Escape recovery. The mixed and European fixtures serve different
purposes. European disabled rows include Vietnamese text that is enabled in
the five-language experiment, so they show profile differences rather than a
qualification score for the experiment. The scratch policy still changes
literal command arguments, ambiguities and other-language text in the dedicated
experiment suite. Keep the existing opt-in profile hidden. A future study can
test explicit user-selected language transitions and technical-token boundaries
on fresh examples before changing the opt-in policy.

Reproduce the existing experimental policy with
`build-retro-core/schnellertype_automatic_quality_tests.exe auto-multilingual tests/quality/retro-five.tsv --report-only`.

### Matched Windows Release benchmark

The baseline is `b93af629d2b09bfaed7f3206fe8881e0a208c092`. The current
engine behavior is from `de3e41c` and the desktop shell is from `1465e74`.
Both used the same Windows x64 machine, MinGW 13.1.0, Qt 6.11.2, Release and
warnings as errors. Each core run replayed 871 synthetic keys 160 times.
The table gives the median of three paired runs with alternating build order.
The units are microseconds per key for engine processing only.

| Profile | Baseline p50 / p95 / p99 | Current p50 / p95 / p99 |
|---|---:|---:|
| vi | 0.1 / 0.2 / 0.3 | 0.1 / 0.2 / 0.3 |
| de | 0.2 / 0.3 / 0.4 | 0.2 / 0.3 / 0.4 |
| fr | 0.1 / 0.3 / 0.5 | 0.1 / 0.3 / 0.5 |
| es | 0.1 / 0.3 / 0.4 | 0.1 / 0.4 / 0.6 |
| auto | 1.5 / 5.0 / 7.3 | 1.4 / 4.8 / 6.9 |
| auto-vi-en | 0.7 / 1.9 / 2.7 | 0.8 / 2.1 / 3.1 |
| auto-de-en | 1.1 / 3.6 / 5.5 | 1.1 / 3.9 / 6.1 |
| auto-fr-en | 0.4 / 0.7 / 1.0 | 0.4 / 0.8 / 1.1 |
| auto-es-en | 0.3 / 0.7 / 1.0 | 0.3 / 0.7 / 0.9 |
| auto-european | 1.4 / 4.0 / 6.2 | 1.4 / 3.9 / 5.6 |
| auto-multilingual | 2.4 / 8.9 / 14.1 | 2.3 / 8.3 / 12.0 |

All eleven replay checksums match the baseline. The largest observed legacy
median increase was 14.3% in `auto-vi-en` at a 0.1 µs timing increment.
Median engine construction took 11.0–58.7 µs across current modes. Peak
working sets were 5,668–10,484 KiB. These timings exclude the OS hook and
delivery adapter.

The no-hook desktop test exported each snapshot and used the same temporary
probe in the isolated smoke entry point. The probe waited 100 ms after event
loop startup, grabbed the actual offscreen window once, signaled readiness
with a file and quit after an idle interval. The paired median launch-to-marker
was 260 ms at baseline and 287 ms at the workbench head, including the 100 ms
delay and readiness polling. Median app peak working set increased from
47,004 KiB to 55,408 KiB (17.9%). Windows charged 0 ms of CPU during each
2.5-second idle sample, at the resolution of the process counter. The
uninstrumented executables were 12,609,286 and 14,603,018 bytes. Hardware GPU,
tray-only and OS delivery latency remain separate measurements.

With the same Qt deployment flags and runtime DLLs, the baseline and current
runtime-only ZIPs were 36,942,634 and 44,744,223 bytes, respectively.
Both size comparisons omit package documents and license directories.

For either source revision, link the same benchmark source against the matching
Release static library. Repeat each profile three times with order alternated.

```powershell
c++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Werror -Isrc `
  tools/benchmark-typing.cpp build-retro-core/libschnellertype_core.a -pthread -lpsapi -o build/benchmark-typing.exe
build/benchmark-typing.exe auto-european 160
```

A repeated comparison using the exact `55ffaad` candidate static library
matched all eleven R00 checksums. The highest candidate p95 and p99 medians
were 8.7 µs and 13.1 µs in the hidden experiment. The four legacy modes did
not increase their median. The launch, idle and runtime-only ZIP measurements
above remain the measurements from the earlier workbench source.

## 0.6.0 ThinkPad Release benchmark

Both source snapshots used GCC 16.2.1 with `-O3 -DNDEBUG` on a ThinkPad
X13 Gen 1 with a Ryzen 5 PRO 4650U. Each process ran on CPU 10. Each of
the nine fresh processes per build/profile warmed up once and timed
160 repeats of the same 871-key synthetic mixed corpus. Legacy runs
alternated the baseline and candidate order. The timer covers only
`processKey`. Startup covers registry initialization and engine creation.
Peak RSS includes the harness and its sample buffer. The harness checks
visible-output checksums and measures the same input on both versions.
[Benchmark source](tools/benchmark-typing.cpp)

| Profile | Baseline p95 / p99 (µs) | Candidate p95 / p99 (µs) |
| --- | ---: | ---: |
| auto | 7.384 / 9.348 | 7.384 / 9.438 |
| auto-vi-en | 3.056 / 4.008 | 3.086 / 4.018 |
| de | 0.401 / 0.571 | 0.411 / 0.571 |
| vi | 0.301 / 0.410 | 0.301 / 0.391 |
| fr | | 0.380 / 0.602 |
| es | | 0.361 / 0.581 |
| auto-de-en | | 5.340 / 7.033 |
| auto-fr-en | | 1.122 / 1.413 |
| auto-es-en | | 1.113 / 1.323 |
| auto-european | | 6.032 / 7.815 |
| auto-multilingual (experimental) | | 12.994 / 15.970 |

All 18,813,600 timed keys came from 135 processes. All 11 profiles met
the 2 ms p95 and 5 ms p99 targets. The largest legacy median increase
was 2.5% (German p95), within the 20% cap. All four legacy output
checksums matched. One individual bilingual Automatic p99 comparison
was 23.9% slower. The ratio of its nine-run medians was 0.2% slower.
The concurrent sanitizer audit used a separate physical core.

| Size or startup measure | Baseline | Candidate |
| --- | ---: | ---: |
| Largest median startup (µs) | 94.878 | 113.823 |
| Largest observed peak RSS (KiB) | 10,556 | 17,908 |
| Core Release library (bytes) | 5,610,748 | 13,307,218 |
| Linked benchmark executable (bytes) | 5,387,864 | 12,913,256 |
| Executable read-only data sections (bytes) | 2,797,685 | 6,510,037 |
| Generated French/Spanish index source (bytes) | | 2,589,875 |

The legacy dictionary and spelling index stayed at 1,811,591 and
250,108 source bytes respectively.

```sh
cmake -S . -B build-benchmark -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_TESTS=OFF \
  -DSCHNELLERTYPE_WERROR=ON
cmake --build build-benchmark --target schnellertype_core --parallel 2
c++ -std=c++20 -O3 -DNDEBUG -Isrc tools/benchmark-typing.cpp \
  build-benchmark/libschnellertype_core.a -pthread -o build-benchmark/benchmark-typing
taskset -c 10 build-benchmark/benchmark-typing auto-european 160
```

## Historical verification

The consolidated 0.5.0 baseline and earlier platform work have separate
records. [Unified integration](docs/UNIFIED-INTEGRATION.md),
[terminal UI](docs/TERMINAL-UI-VERIFICATION.md),
[Windows 0.4.0](docs/WINDOWS-VALIDATION-0.4.0.md)

See [the 3 November readiness audit](docs/PRODUCTION-READINESS.md) for the
plain-Fcitx reproduction, validated Chromium XWayland workaround, physical
keyboard check and published-package lifecycle tests. It narrows the earlier
Chromium Wayland support claim below. The 13 November logout/login check is
recorded in the 0.4.0 acceptance section.

## Omarchy Automatic mode verification — 18 November 2026

The branch started at Linux 0.4.0 (`0c220e7`). The Windows handoff patch
and original commit `733fc63` were unavailable, so the two-language Automatic
mode was implemented on `codex/linux`. The existing `auto` ID keeps its
three-language behavior. The new `auto-vi-en` ID excludes German detection and
conversion and shares Telex/VNI and personal literal-word preferences.

### Private automated checks

- The Release build of the native Fcitx 5 addon and desktop probes passed on
  TryOmarchy with GCC 16.2.1, Qt 6.12.0, Fcitx 5.1.23 and warnings treated as
  errors. All seven CTest suites passed, including the English corpus audit
  and 89 Fcitx adapter checks. The adapter tests exercise saved-mode
  round trips, reactivation, an exact app override and Ctrl+Alt+L in the
  two-language mode.
- Both Automatic modes initially kept `heens` literal. The selector now gives
  additional weight to a valid, attested Vietnamese spelling when the
  raw keys have no match in the enabled dictionaries. Both modes commit
  `hến` from `heens`, and the English audit continues to pass.
- The staged build passed **180/180 checks** at 20 ms per generated character
  in private Sway 1.12 with its own D-Bus session, settings and virtual
  keyboard. Chromium 156.0.8078.79 XWayland used
  `--ozone-platform=x11 --gtk-version=4` with `GTK_IM_MODULE=fcitx`.

| Client | Checks passed |
|---|---:|
| GTK Wayland | 42/42 |
| Qt Wayland | 45/45 |
| Qt XWayland | 45/45 |
| Chromium XWayland | 48/48 |

Every client explicitly selected both modes. With Telex,
`heens nuawx ww New York Strasse ` committed `hến nữa w New York Strasse `
in Vietnamese + English and `hến nữa w New York Straße ` in Vietnamese +
English + German. With VNI, `he6n1 nu7a4 New York Strasse ` committed
`hến nữa New York Strasse ` and `hến nữa New York Straße ` respectively.
The matrix also exercised Escape, Ctrl+Alt+V/Z, one-time focus commits,
independent fields and literal synthetic password input in both modes, plus
Ctrl+Alt+L in Chromium XWayland under three-language Automatic.
A GTK rerun exposed a scratch-probe timing issue after leaving the password
field. The probe now waits for the editor to regain focus and confirms the
field is empty before typing the next sample.

### Chromium native Wayland diagnostic

With the native text-input-v3 route, Chromium passed 15/15 synthetic password
transitions at 20 ms per character and 14/15 at 5 ms. In the failed addon
trial, `hoom` arrived as `hom`. The plain Fcitx keyboard comparison also
passed 14/15 at 5 ms, with `hoom` arriving as `hm` once. Chromium XWayland
remains the supported path.

### Live Hyprland physical keyboard

On Hyprland 0.56.2, the operator used the physical keyboard with the staged
addon in the existing `omarchy-fcitx5.service` and a temporary profile.
The manual probes generated no keystrokes.

| Scratch client | Telex mode | Exact first-field commit |
|---|---|---|
| Qt Wayland | Vietnamese + English | `hến nữa w New York Strasse ` |
| Chromium XWayland | Vietnamese + English + German | `hến nữa w New York Straße ` |

Both clients committed `hôm ` independently in the second field and kept the
synthetic password `hoom nuawx` literal. Qt matched all three fields after
re-entry. Chromium used `--ozone-platform=x11 --gtk-version=4`. After the
scratch windows closed, the original Fcitx group, source and activation state
were restored. The saved preference files and active keyboard layouts
matched their pre-test snapshots. During restoration, a D-Bus-activated Fcitx
instance took the service name. The duplicate was stopped and the original
Omarchy unit was restarted. The unit was verified as the sole D-Bus owner,
with `keyboard-us` selected and every keyboard still on English (US).

## Development candidate 0.4.0 — 6 November 2026

This changes the shared typing logic: weak short English matches can yield to
Vietnamese, and a word that has visibly become Vietnamese keeps valid tone
corrections even when the new spelling is absent from the frequency table.
Ctrl+Alt+V provides a dictionary-independent word override; Ctrl+Alt+Z restores
the prior current-word state. Neither writes preferences or typing history.
Automatic's native composition session also supports caret editing before
commit. Core behavior remains free of Qt/OS dependencies for Windows reuse.

- Seven local CTest suites passed, including new live conversion, correction,
  undo, override, VNI, caret, boundary and AltGr cases. A deterministic 2,000-key
  edit sequence also checked text and cursor bounds.
- The 30,000-word English audit preserved all 7,080 high-frequency words and
  all longer rare words in English context. Vietnamese won 76 ambiguous short
  rare-English context cases; this is the deliberate short-word tradeoff.
- The private four-client matrix passed 140 checks: GTK Wayland 32, Qt Wayland
  35, Qt XWayland 35 and Chromium XWayland 38. The new cases assert live preedit
  text, tone replacement/removal, current-word undo, temporary override and
  caret editing before Space, in addition to the existing regression gates.
- Windows hook sample coverage now includes the reported short words and
  live tone corrections. This machine cannot execute that interactive probe;
  Windows application/runtime compatibility is not claimed by these results.

At the time of this 6 November candidate validation, the installed 0.3.0
package remained unchanged. The subsequent installed-package acceptance check
is recorded below.

## Installed package acceptance — 13 November 2026

The Omarchy host has `schnellertype-e-fcitx5 0.4.0-1` installed (built and
installed 10 November). Its Fcitx module SHA-256 matches the retained package
archive exactly. The checkout is `codex/linux` at
`bc9af9078e62997eb16f5148536140fde0451eed`.

- Rebuilt the current checkout with warnings treated as errors. All seven
  CTest suites passed.
- The installed-package private desktop matrix passed **140/140 checks** at
  20 ms per generated character: GTK Wayland 32, Qt Wayland 35, Qt XWayland
  35, and Chromium XWayland 38. Coverage includes live conversion, tone
  correction, caret edits, current-word override and undo, focus boundaries,
  sensitive-field bypass, paste, AltGr, and pause/resume. The isolated Fcitx
  session reported the installed addon loaded.
- A separate run of the optional Chromium native Wayland route reproduced
  dropped input: `hoom nuawx` appeared as `hom nuawx` in the password field.
  This route remains experimental; Chromium XWayland is the supported path.
- Read-only checks on the actual Hyprland session found the existing Fcitx
  service enabled and active, `keyboard-us` selected, and all attached
  keyboards using English (US).
- A coordinated physical-keyboard check in the actual Hyprland Qt scratch
  window passed on the installed package: mixed English/German/Vietnamese
  text, an independent second field, and literal synthetic password input.
- After a logout/login, the Fcitx service remained enabled and active, the
  user's systemd environment retained the GTK/Qt Fcitx modules, Chromium's
  supported XWayland flags remained configured, and the Fcitx profile retained
  schnellerTyp-e as its default input method. No app settings file exists, so
  the default Automatic mode remains in effect. Every keyboard remained on
  English (US), and Hyprland reported no configuration errors.
- A second physical-keyboard check after login passed in a fresh Chromium
  XWayland profile on the installed package, including mixed-language input,
  an independent field, and literal synthetic password input. The probe
  restored the previous active source (`keyboard-us`) and Fcitx state.

A reboot cycle and longer ordinary-use session remain pending.

## Development candidate 0.3.0 — 4 November 2026

This candidate adds native Fcitx status/menu controls, Automatic-mode literal
learning, exact app-ID preferences, explicit unsupported-profile passthrough,
and a Qt Status & Setup companion with backed-up repairs and a restricted
diagnostic export. It has not been published as a release.

- All seven local CTest suites passed with warnings treated as errors:
  65 Fcitx adapter checks, 17 shared-settings checks and 14 setup/privacy
  checks, plus the existing engine/corpus/regression suites.
- The expanded private desktop matrix passed 96 checks: GTK Wayland 21,
  Qt Wayland 24, Qt XWayland 24 and Chromium XWayland 27. New cases cover
  selection replacement, deletion undo/redo in Qt/Chromium, Unicode paste,
  typing after paste, actual pointer placement during preedit, held keys,
  Caps Lock, German-layout Unicode/AltGr, the real Ctrl+Alt+L learning
  shortcut, and diagnostic export excluding a newly learned word.
- Rapid Chromium XWayland password comparisons passed 15/15 transitions
  each with the addon and plain Fcitx at 5 ms per character.
- The normal and minimum-size setup windows were inspected offscreen. Native
  Qt controls follow the system palette; no custom theme dependency was added.
- The Arch candidate package built and ran all seven suites. Setup checks
  were also read against the live session without altering it.
- Isolated pacman install/upgrade/reinstall/rollback/upgrade/removal from
  v0.2.2 to this candidate passed all six stages. Package ownership checks
  reported 27 intact files and the synthetic preference sentinel survived.
  As before, dependencies/scripts were skipped only in this empty test root.

These checks use synthetic text in isolated sessions. Undo granularity is
owned by the client; the undo/redo gate specifically verifies selection
deletion of already composed text. The earlier physical-keyboard results
below describe v0.2.2 and have not been repeated for this candidate. Login,
reboot and longer ordinary-use checks remain pending. The Chromium native
Wayland limitation remains unchanged.

## Release v0.2.2 — 2 November 2026

The v0.2.2 Arch package (`schnellertype-e-fcitx5-0.2.2-1-x86_64.pkg.tar.zst`)
was rebuilt from the release source with warnings treated as errors. Its
makepkg build ran all six CTest suites successfully, including 42 dynamically
loaded Fcitx adapter checks. The private five-client desktop matrix was rerun on v0.2.2:
70/70 checks passed at 20 ms per generated character. The local installed
package and live-session
checks below were performed on the preceding 0.2.1-2 package with the same
adapter implementation; release preparation changes its version metadata.
No further input was sent to the active desktop during release preparation.
Final synthetic reports and portable SHA-256 checksums accompany the release.
Hosted cross-platform checks are reported separately on GitHub.

## Omarchy / Linux — implementation validation, 2 November 2026

The locally verified configuration uses Fcitx toolkit modules on Wayland and
XWayland: `QT_IM_MODULE=fcitx`, `GTK_IM_MODULE=fcitx`, and Chromium
`--gtk-version=4`. The legacy keyboard hook is not used.

- Release build with warnings treated as errors: passed on Omarchy,
  GCC 16.2.1, CMake 4.4.4, Qt 6.12.0 and Fcitx 5.1.23.
- All six CTest suites passed. The adapter suite dynamically loads the built
  shared addon through Fcitx's real addon loader and runs 42 checks. Coverage
  includes composition, UTF-8 cursor placement, commit order, one-time
  focus-out commits, editing, shortcuts, field isolation, password/sensitive/
  disabled capability transitions, saved preferences, native configuration,
  invalid mode validation, and immediate preference changes in existing fields.
- Fixed duplicate focus-out commits (`tôi` became `tôitôi`), missing preedit
  cursor placement, and commit-before-clear ordering. Password, sensitive and
  client-disabled capabilities bypass processing. Native Fcitx configuration
  now exposes built-in preferences without libuiohook or Qt Quick.
- **70/70 desktop checks passed**, at 20 ms per generated character, on a
  private headless Sway 1.12 desktop with separate D-Bus, settings and scratch
  documents. Each client passed 14 checks including mixed-language typing,
  literal recovery, editing, focus changes, password bypass, pause/resume and
  20 repeated mixed-language sentences.

| Client | Display | Input path | Result |
|---|---|---|---|
| Qt 6.12.0 scratch editor | Wayland | Fcitx Qt module | 14/14 |
| GTK 3.24.52 scratch editor | Wayland | Fcitx GTK module | 14/14 |
| Qt 6.12.0 scratch editor | XWayland | Fcitx Qt module | 14/14 |
| Chromium 155.0.8059.84 | Wayland | GTK 4 / Fcitx module | 14/14 |
| Chromium 155.0.8059.84 | XWayland | GTK 4 / Fcitx module | 14/14 |

- The pacman-installed, stripped module additionally passed the 14 Qt Wayland
  checks on the private desktop; it was not substituted by the build artifact.
- The installed addon passed **4/4 checks on the actual Hyprland 0.56.2
  session**: mixed typing, one-time focus commit, independent fields and
  password bypass. The bounded Qt scratch test targeted its own window,
  checked focus, temporarily shared input state, then restored the original
  global settings, source group and activation state.
- Earlier live-window runs were invalidated by unreliable synthetic input and
  concurrent user typing (confirmed by the user). They are not counted as
  addon failures or passing compatibility evidence. The final host probe uses
  Omarchy's explicit-modifier, window-targeted Hyprland dispatcher.
- Built `schnellertype-e-fcitx5-0.2.1-2-x86_64.pkg.tar.zst` with makepkg;
  its package build ran all six suites. Install/reinstall/removal and file
  ownership records were exercised in a separate pacman root. That unprivileged
  test root skips dependency resolution and emits ownership warnings; the
  actual host install used normal pacman dependency checks and privileges.
- Host package installation passed; `pacman -Qk` reports 23 files, none missing.
  The installed module's SHA-256 matches the package payload.
  Fcitx discovers the addon after restarting the existing
  `omarchy-fcitx5.service`; its configuration schema was retrieved through the
  actual service. There is no second startup service.
- Saved supported GTK/Chromium launch settings with backups, and added
  schnellerTyp-e beside the existing sources. The existing Unikey default
  and current activation choice were preserved. Existing applications were
  not restarted; new browser processes pick up the saved flags.
- Installable package, debug symbols, SHA-256 checksums and synthetic test
  reports are retained in `dist/omarchy/` (ignored build artifacts).

### Compatibility limits and failed diagnostic runs

The native GTK text-input-v3 path (without the Fcitx GTK module) lost words in
5 ms synthetic bursts, even after commit-order correction. It is experimental,
not the supported launch configuration. The harness exposes it explicitly as
`--native-wayland-protocol`; a failing run exits nonzero. The GTK-module path
passed the final 20 ms matrix. A 5 ms Chromium toolkit-module password run also
lost characters; no reliability claim is made for that extreme synthetic rate.
Failed diagnostic runs are retained separately from the final passing reports.

Password bypass requires client reporting. A GTK 3 entry with only visibility
turned off advertised free-form content, so the addon could not identify it as
a password. The password fixture sets an explicit password purpose. The Qt and
HTML password fixtures use their real toolkit/browser password controls.
Unreported sensitive fields require pausing input assistance.

These results cover the listed clients/configuration and synthetic input, not
every application, physical keyboard layout or typing rate. A logout/login
startup cycle and hosted CI have not been rerun here. Service restart and
existing login-service wiring were checked. The addon uses saved built-in modes;
custom JSON profiles remain outside native-adapter support. Use the
[package/setup guide](packaging/linux/fcitx5/README.md) for installation,
activation, upgrades, rollback and the repeatable probes.

## Windows — 30 October 2026

- Full Windows x64 Release build: passed using Qt 6.11.2, MinGW 13.1.0,
  CMake/Ninja, and warnings treated as errors.
- Core engine/composition suite: 133 checks passed.
- The v0.2.1 patch adds 116 unique Vietnamese regression cases: 56 manual
  Telex, 46 Automatic and 14 VNI cases; all five CTest tests passed. Coverage
  includes standalone `ww` undo versus `uww`, delayed `nuawx`/`nuwax` → `nữa`,
  literal undo surviving Space, and Automatic preserving unknown raw literal
  undo while still recognizing known English and German words. A literal `w`
  does not establish Vietnamese context: `ww cars hats moon ` stays
  `w cars hats moon `.
- Expanded Automatic corpus: 181 typing/editing cases and 5 option cases passed.
  Includes Strasse/Strassen, Grüße, Fuß, Größe, German compounds, SS/ẞ casing,
  literal ss exceptions, English false positives, Telex/VNI, mixed sentences,
  personal literals, Escape, Backspace and command boundaries.
- English dictionary audit: all 30,000 entries preserved after `This is `;
  all 7,080 high-frequency entries also preserved in isolation. Per-key
  backspace bounds, committed-prefix preservation and reset determinism passed.
  The remaining 22,920 lower-frequency entries were also observed in isolation:
  16 showed changed isolated output, including ambiguous German forms (fuss,
  sass, weiss) and the explicit `ww` → `w` Telex shortcut. The audit found zero
  unintended English regressions; these observations are not counted as correct
  English detections.
- Native preference loader: 6 checks passed with an isolated temporary INI
  profile. The test refuses to run outside that profile.
- v0.2.0 baseline real Windows hook/injection probe: 30 checks passed in its private Win32 edit
  control and a separate hook process. Samples cover German sharp S/umlauts and
  literal ss exceptions, Vietnamese, English regressions, three-language input,
  email/URL/path protection, Backspace, Escape and Enter ordering. Delays range
  from 0 to 20ms per key; the final check types 20 mixed-language lines at 0ms.
- v0.2.0 baseline separate VNI real-input run: 10 checks passed, including tiếng Việt, người,
  giữa, the New York sentence, English/German in VNI, digit composition,
  Backspace, Escape and Enter. One earlier run lost focus before typing and
  was recorded as a skip; the test now waits for 250ms of stable focus.
- UI inspected on Windows: Typing with the requested New York example,
  Preferences and Setup. The normal GPU-backed app started successfully with
  keyboard capture disabled for visual inspection.
- QML compiled. The linter still warns about the dynamically registered backend
  singleton's missing static import metadata and some legacy unused components;
  the application loaded and the live bindings worked during inspection.
- Git whitespace validation passed.

The scratch probe aborts if it does not own foreground/focus. Earlier skipped
runs and failed runs were used to find and fix recapture/reordering; a skip is
not counted as a pass. Previously verified v0.2.0 reports: 30 Telex and 10 VNI
checks, 0 failures. The v0.2.1 real-input run passed all 67 checks: 44 Automatic
Telex checks including `ww`, `nuawx` and the 20-line stress case; 13 Automatic
VNI checks; and 10 manual Vietnamese checks. Final rerun reports: 0 failures.

Early patch runs exposed interference from an enabled older copy and a test
reset mistake: Escape restores raw keys instead of clearing the current word.
The final scratch helper ends each word with navigation before clearing its
editor. The older copy was paused during isolated checks, then its enabled
setting was restored. Failed and skipped runs are not counted as passes.

The installed MSVC toolchain has a local PDB manager mismatch, so the delivered
portable binary uses the matching Qt/MinGW kit. MSVC-specific packaging remains
available but was not exercised for this update.

## Linux and macOS — previous verification, 30 October 2026

Fcitx 5 and InputMethodKit native adapters, opt-in build targets, installation
instructions and hosted build workflows are included. At that time local native
builds and desktop runtime behavior were **unverified**; the Omarchy section
above supersedes the Linux local build/callback status:

- The available WSL Arch environment lacks build dependencies. Disposable Linux
  container/dependency downloads were blocked by network/mirror failures. No
  host/WSL packages were installed, and the Fcitx addon was not compiled here.
- No macOS SDK/runtime was available, so InputMethodKit was not compiled or run.
- Hosted portability baseline: core builds/tests passed on Windows/MSVC,
  Ubuntu and macOS, and native Fcitx 5 (Ubuntu 24.04) and InputMethodKit (macOS)
  builds/tests passed on v0.2.0 release commit
  `83b1f3fe0d40acb0eb37b30b378d83baee7f0fd7` in [run 41117319424](https://github.com/peteVo/schnellerTyp-e/actions/runs/41117319424).
  See the v0.2.1 release notes for the patch's hosted run. Hosted builds/tests
  do not establish desktop runtime compatibility.

## Limits

Automatic selection uses offline word frequencies and one committed word of
language context. No general language-detection accuracy percentage has been
measured. The samples above do not establish compatibility with every editor,
browser, keyboard layout, elevated window, game or remote desktop client.
Common English words are protected in a fresh or English context; strong
German homographs such as `fuss`/`weiss` can still convert at a fresh start.
A pinned CC0 spelling list checks sharp-S candidates independently of folded
frequencies; the list is incomplete and is not a universal spellchecker.
Ambiguous words can still require context, Escape before Space or a personal
literal entry. Native adapters currently support saved built-in modes; custom JSON mode
selection falls back to Automatic there.
