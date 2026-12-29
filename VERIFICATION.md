# Verification

## Holiday branch • remote baseline 6344475

See [the PUD evaluation](docs/PUD-PILOT.md) and [the confirmed GTK transition runs](docs/GTK-DISPATCH.md#results-at-879a154). Both release gates remain open.
See [private daemon interruption and the outstanding final append](docs/GTK-DISPATCH.md#hosted-interruption-results-at-f53a083).


### R11 productive endings on development data at 879a154

Run `python tools/audit-suffix-transfer.py build/libschnellertype_core.a build/ud`
with the same app-off archive and pinned train files used below. The
development contrast digest must match. No dev, test or PUD partition
is scored. Project fixture inputs remain exclusions.

For each profile, group the natural development contrasts by previous
folded word and final three raw letters. Leave out all instances of the
current raw spelling. Require three distinct other spellings with a stem
before the ending and unanimous support for a changed ending. A plain
or conflicting spelling, or a change outside the ending, vetoes transfer.
Switch and disabled controls are probes only.

| Profile | Filtered positives | With stem | With three other stems | Correct transfers | Wrong transfers |
| --- | ---: | ---: | ---: | ---: | ---: |
| French | 994 | 912 | 14 | 0 | 1 |
| Spanish | 1,092 | 996 | 0 | 0 | 0 |
| European | 2,091 | 1,913 | 21 | 5 | 1 |

No proposed edits on 24,358 plain, 144 conflicting, 2,159 disabled or
796 switch rows. Profiles overlap. These are predictions on selected
misses, not runtime gains. The rule sometimes proposed the wrong
accent and covered only seven of 4,177 positives. Reject before
integration. No new policy, threshold search, held-out replay or
latency claim. A productive morphology model needs broader evidence
of shared inflections across distinct stems and unambiguous causal
contexts. File and Escape behavior was not exercised by this diagnostic.

### R11 matched eligibility contrasts at d8b3e95

**Reject the broader eligibility rule.** A language match does not tell
us whether the writer meant a common plain form or its accented neighbor.
Enabling just one additional accent option before ranking recovered 32
evaluation targets but changed 15 previously correct plain words. It
also changed four conflicting inputs on the development controls.

| Last word | Development cases | Native errors → trial | Evaluation cases | Native errors → trial |
| --- | ---: | ---: | ---: | ---: |
| Filtered positive | 4,177 | 4,177 → 3,741 | 498 | 498 → 466 |
| Matched plain | 24,358 | 29 → 186 | 13,346 | 3 → 18 |
| Conflicting intent, require raw | 144 | 10 → 14 | 10 | 0 → 0 |
| Other pairwise language enabled | 2,159 | 0 → 0 | 254 | 0 → 0 |
| English switch | 796 | 0 → 0 | 143 | 0 → 0 |
| File extension | 4,311 | 0 → 0 | 508 | 0 → 0 |
| Escape | 4,311 | 0 → 0 | 508 | 0 → 0 |

Evaluation gains/plain losses were 7/6 French, 9/3 Spanish and 16/6
European. These counts overlap across modes. Earlier output also differed
in 55 development and 33 evaluation cases, including two development
Escape cases. Prefix differences are ungraded, so final-word preservation
does not establish passage safety. This diagnostic deliberately selects
missed positives and cannot estimate overall precision.

Use the [pinned UD files](tests/quality/README.md#offline-word-context-experiment)
and matching Linux core archive from an app-off build. Run
`python tools/contrast-eligibility.py build/libschnellertype_core.a build/ud`.
Only the input column of existing quality fixtures is used to exclude
duplicates. No independent test split, fitted weights or copied sentences
are needed. The tool compiles temporary native session runners.

* Use train for development and dev for the separate evaluation. Assign
  lowercase folded spellings by the high bit of SHA-256 before selection.
  Require an observed plain counterpart in the same split. Replay up to
  two preceding words and the target. Require the target in the main
  dictionary, an empty conversion at final generation and unchanged output.
  Add natural plain contexts across four sources, the opposite pairwise
  profile, synthetic `please type`, file suffix and Escape controls.
* Deduplicate by profile, case-folded input and Escape. Conflicting labels
  require literal output, without passing the labels to the chooser. Reject
  repeated target spellings across sets and changed row hashes. The frozen
  manifests in the script cover 40,256 rows / 396 spellings and 15,267
  rows / 71 spellings. Earlier work used the same public treebanks. Only
  the contrast sets are new, and the short contexts can hide distinctions
  present in complete sentences.
* Require an exact active-language match, lowercase unprefixed word of
  two or more letters, a single accent option stronger than the local
  plain form and no plain English or opposite French/Spanish entry.
  Keep ranking and subsequent vetoes unchanged. Gate SHA-256
  `f0b73734178e8530cc64fde0b80de1a1aaefe7f9858e472c21f304c08a34833d`.

Stop here. The safety losses disqualify this gate before a full quality
replay or benchmark. Reopening it needs independent native-speaker
judgments on matched full-sentence contexts, including code-switches
and names. Ask which choice is defensible from the prefix alone and
where explicit correction is preferable. For identical causal inputs
with opposite intentions, preserve raw text. No personal typing logs.
### R11 daily error audit at 80a5804

**Keep the current selector.** Most missed accent spellings were present
but filtered before ranking. Even perfect final tie-breaking cannot
recover candidates that never reach the comparison.

| Daily profile | Exact positive passages | Incorrect words | Conflicting prefix | German | Missing accent option | Filtered | Offered but lost | Stage unknown |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| French/English | 94/150 | 65 | 2 | 0 | 1 | 56 | 5 | 1 |
| Spanish/English | 90/150 | 65 | 1 | 0 | 1 | 61 | 2 | 0 |
| European | 72/150 | 97 | 0 | 3 | 1 | 81 | 11 | 1 |

Count words within failed passages. European reuses pairwise text.
A conflict requires contradictory targets at the same word position
with identical typed input through Space, including final Escape status,
in the same profile across the frozen expansion. A causal editor cannot
satisfy both labels. Absence of a conflict does not establish intent.
The public word replay instead detects collisions in truncated histories.

Of the remaining French and Spanish misses, the expected form was among
the first two accent options for 62/63, 63/64 and 93/94 words respectively.
The staged probe replays the typed prefix in a scratch build, observing
the two accent conversions just before strongestRaw in chooseEuropean.
Filtered means neither offered the target. Offered includes downstream
vetoes and score margins. Unknown means no matching final lookup observed.
Expanding the dictionary alone would address few errors.

We tested a hashed logistic ranker on unchanged lowercase words of at
least two letters, using dictionary score gaps, edit positions, suffixes
and interactions with the preceding two words. Two 65,536-float tables
use 512 KiB. Only the pinned training splits supplied labels. The seed,
three passes and log(99) margin stayed fixed. These are simulated changes
over native output, without feeding revised text into subsequent decisions.

| Profile | Dev gains/losses | Test gains/losses | Additional switch losses dev/test | Frozen passage gains/losses |
| --- | ---: | ---: | ---: | ---: |
| French/English | 51/1 | 7/1 | 1/3 | 2/0 |
| Spanish/English | 17/2 | 5/0 | 0/1 | 5/0 |
| European | 70/3 | 13/1 | 3/5 | 1/1 |

Only one daily Spanish passage improved. European lost a disabled-language
case in holdout-070. No literal or recovery passage changed. Reject the
candidate. No runtime change or new latency claim. Next collect independent
development contrasts for *filtered* forms with matched plain and disabled
continuations. Test an eligibility decision before ranking against those
controls. Where identical prefixes require opposite choices, preserve raw
input and offer explicit correction. Require a full native replay and R00
latency comparison before shipping any replacement.

Use a matching Linux static core build and [pinned UD sources](tests/quality/README.md#offline-word-context-experiment).
The optional stage probe compiles a temporary copy of the chooser with
the test runner. It leaves the checkout and original runner unchanged.

```sh
runner=build/schnellertype_automatic_quality_tests
python tools/audit-restoration.py "$runner" build/ud dev
python tools/audit-restoration.py "$runner" build/ud test --stages build/libschnellertype_core.a
```

Python 3.12.14, 317,138 training comparisons. Both runs produced weight
SHA-256 `e8ae03ff60203028547dd014d8b1bb634d7c14781b4dd3d05e75097018fe47d1`.
No weights or treebank text distributed.

### Draft 10 dispatch follow-up at 773f34d

The Arch [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51915389088/job/160509969948)
passed. The Arch [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51915406441/job/160510031709)
built the package but the installed asynchronous comparison in scratch
trial `3s07x20p` produced `hhôm ` instead of `hôm `. The editor began
preedit before the selection notification. Both results matter because
a delayed notification alone would not establish a duplicated character.

On Ubuntu the installed [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51915389088/job/160509970138)
retained `@example.org` and the [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51915406441/job/160510032073)
retained `example.org`. Unmodified upstream retained `@example.org`
on both. All four failures reported composition before clearing. All four
private serialized comparisons across both distributions logged 207 GTK
passes each. These observations are from job logs. The artifact transfer
proxy returned HTTP 403, so exact callback timestamps were unavailable.
The scratch checker now emits at most 32 editor metadata events on order
failure. The existing exact output and order assertions still apply.

Separately, in the private patch, rebinding the same context could keep
an in-flight request, queued keys and cached GDK events for the old window.
Upstream 5.1.8 looks up forwarded keys by symbol, state and release flag,
so a matching old event can retain the wrong window and device. Invalidate
the async work and drain the cache on rebind or focus loss. A scratch test
of the patched cancellation functions with stand-in GTK ownership operations
failed the empty-cache assertion before this change and passed afterward.
The active copy stays owned by its callback. This addresses a separate
lifetime risk, with no claim that rebinding caused the observed failures.
The comparison patch is private and does not change installed GTK.


### GTK delivery

Reviewed Ubuntu [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51053331369/job/157630701726)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51053343439/job/157630742294)
at 32fce91 and [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51055017876/job/157636498648)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51055030431/job/157636542384)
at 6344475. In all four jobs both the installed and unmodified upstream
modules began replacement preedit before clearing. Selection notification
also arrived late in one installed and three upstream runs. Each private
serialized run logged 207 GTK passes. At 6344475 the push reported
`example.org` installed and `@example.org` upstream at the first address.

The offline replay in tests/test_linux_desktop.py uses the recorded
1db8ec2 callback order and a separate model of six queued letters. All
six late Backspace positions violate the clear check. Completing D-Bus
requests serially while still deferring unhandled keys to GDK permits
exactly this race. Keep the next request behind actual GTK dispatch,
including ForwardKey inside a batched reply. Invalidate pending work on
focus change. The private patch tests this architecture, but its fatal
queue limit and nested dispatch still need production review upstream.
Only the observer changed here. A nonempty length decrease also fails
the append-only address check, even if a later update reaches 18.

### R11 round thirty-three

The pinned three-word public test replay at 6344475 yielded the following
native results. Counts are exact hits/opportunities and changed literal
words, respectively. All twelve treebank hashes matched.

| Profile | French | Spanish | German | English edits |
| --- | --- | --- | --- | --- |
| French/English | 657/1016, 3 | disabled, 22 | disabled, 13 | 1 |
| Spanish/English | disabled, 23 | 580/822, 24 | disabled, 2 | 1 |
| German/English | disabled, 0 | disabled, 0 | 967/1118, 7 | 0 |
| European | 642/1016, 5 | 577/822, 23 | 963/1118, 11 | 2 |

The [distinct-context experiment](tests/quality/README.md#restoration-across-distinct-contexts)
used only train for support. On dev the individual French and Spanish
profiles each gained two words. European gained three of each. One
additional French change in each French-enabled profile remained wrong.
The history guard reduced gains to one each in individual profiles,
two French and one Spanish in European, retaining the wrong changes.

With the same policy on test, both French-enabled modes gained three
French words each (two guarded). No other changes on original or synthetic
switch samples. These are overlapping occurrences, not six distinct gains.
No Spanish gains on test. Reject promotion given limited coverage and
the unresolved development errors. This diagnostic simulates changes to
the final word only and cannot demonstrate passage or Escape safety.

Both 6344475 (-O2) and 9bc07db (-O3) passed 13/54 strict files with
byte-identical reports, exit 1. Totals were 2400/2879 positive,
2824/2824 literal, 1105/1132 ambiguous, 714/724 disabled and 625/625
recovery. Each file retains its own gate. No Windows, installed GTK
or physical acceptance inferred from these local Linux checks.

## December 22 follow-up

### Round thirty-three development

Use a short chain of grammatical cues for French prepositional phrases
and Spanish comparisons. For example, distinguish `par rapport à` from
`le rapport a`. Both `una más` and `una vez más` need to work. Only keep
the cue across one ordinary space at each step. Keep no phrase text.
The first attempt broke the shorter Spanish form and used an automatically
accented title as evidence for the next French preposition. Tests now
cover both paths, extra separators, file extensions, disabled profiles
and reset during a phrase. Proper names can still be misaccented.

On the three-word public development replay, French/English improved
from 2,467 to 2,481 of 3,878. Spanish/English improved from 2,133 to
2,137 of 2,909. European gained the same 14 and four respectively.
Plain-word change counts remained at nine and 48 in the individual
profiles and 14 and 55 in European. The separate training replay of
lowercase folded `a` and `mas` included 7,724 French, 7,095 Spanish,
3,572 English and 17 German occurrences. French gained 78 in the
individual profile and 79 in European. Spanish gained 20 in each.
Both Spanish-enabled modes also changed one unaccented `mas` after
`Una vez`, counted as a loss. No other losses or disabled-language gains.

### Round thirty-three results

All 54 strict reports at `6344475` matched `3c34789`, exit 1. The public
three-word test gained one French word in French/English (657/1,016)
and European (642/1,016). No other public scores changed. Both
[Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51055017876/job/157636498648)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51055030431/job/157636542384)
passed the 424 desktop checks and the separate 15 Qt transitions per
engine. Installed GTK left `example.org` or `@example.org` after the
queued replacement. Unmodified 5.1.8 lost the local part on both runners.
Preedit preceded the clear. Both Arch jobs passed. All four serialized
comparisons passed 207/207. The installed frontend still blocks release.

### Round thirty-four development

After an established French phrase and a plural form of être, require
the plural participle to lead both other spellings and its singular to
pass the existing infinitive, feminine and plural checks. Extra spaces
and opening quotes break the new cue. In Spanish distinguish a real
sentence start from a word without a clear language. Only a directly
adjacent subject pronoun at the start can introduce the new preterite
check. This keeps `A ella regalo flores` distinct from `Ella regaló flores`.

In the three-word development replay French/English gained one exact
word and European two. No other scores changed. On the training
partition the French auxiliary comparison gained 16 and 14 words
respectively, and both Spanish modes gained three after pronouns.
No losses observed on those comparisons. An earlier version changed
first-person verbs after prepositions. The revision matched the parent
on all 120 combinations of 20 prefixes, three pronouns and two modes.

Synthetic switches expose a tradeoff. After six bare French auxiliaries,
11,904 plain words per mode from the English list and the English,
Spanish and German development data had unchanged outputs. After six
complete French subject and auxiliary pairs, 66 of the same probes in
French/English and 72 in European changed. For instance `Ils sont
decides` now becomes `Ils sont décidés` even if an abrupt switch to
the English verb was intended. These are switch differences, not
accuracy gains. After the three Spanish subjects, the first version
changed six English controls. With an English veto, all 981 switch
probes per mode matched the parent. Escape remains available.

### Round thirty-four results

At `e00552b` all 54 reports matched round thirty-three (13/54, exit 1)
and the three-word public test was unchanged. On the [Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52487694434/job/162377724387)
the Qt Wayland editor aborted after 206 successful checks. As on
`5958342`, the last success was held-key repeat. The compositor
acknowledged both clear keys after pause. The editor failed the
`wl_proxy_unref` reference count assertion before the harness observed
the clear, so the harness stopped before typing the next word. The
[Ubuntu PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52487702897/job/162377753615)
passed 424/424. All 60 separate Qt password transitions were ordered.

Both Ubuntu jobs lost the address prefix on installed GTK and failed
on unmodified 5.1.8. The push also returned `hhôm ` instead of `hôm `.
The [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52487702897/job/162377752658)
returned `hôhôm `. In both duplicates the preedit started before GTK
reported selection. All four private comparisons passed 207/207.

### Round thirty-five development

The broad rule protected capitalized words after a cue for another
language. It also lost 54 correct German training examples in European
mode and a Spanish restoration. Require a clear French or Spanish cue
to suppress a German change. In the reverse direction, also require
German usage to favor the plain spelling over every indexed accent
alternative. See the [source and limits](src/core/auto/data/NOTICE-wordfreq.md#german-context-table).

Replay the final title-cased word after one to three words of context
from the public training partitions, with the original spelling as the
target when enabled and literal input otherwise. On 51,551 German
examples the revision gained two in French/English and eleven in
European. On 20,393 Spanish examples it gained one in European.
No losses observed. No change on 13,505 French or 8,907 English
examples. These counts measure individual words, not complete passages.

On the full three-word development replay European changed 13 plain
French words, 54 Spanish and nine German, down from 14, 55 and eleven.
Spanish/English changed one fewer German word and German/English
changed one fewer French and one fewer Spanish word. The number of
correct restorations was unchanged. A name and a noun can still share
the same spelling and context.

### Everyday writing results

At `3c34789` the strict runner exited 1 on all three builds. It passed
13/54 files, including 3/4 development and 10/50 independent. All earlier
reports matched round thirty-two. The four new files added 1,665 scenarios.
European reuses pairwise material, so these are not 1,665 distinct texts.

| Daily file | Positive at 5b782af | Positive now | Exact-conversion precision | Ambiguity preserved |
| --- | ---: | ---: | ---: | ---: |
| French | 73/150 | 94/150 | 94/123 | 50/50 |
| Spanish | 83/150 | 90/150 | 90/116 | 50/50 |
| German | 138/150 | 145/150 | 145/150 | 46/50 |
| European | 56/150 | 72/150 | 72/149 | 75/75 |

Each new file passed 150/150 literal, 30/30 disabled and 30/30 recovery.
Together they gained 51 positive and six ambiguous passages without losses
against `5b782af`. Across all 8,184 cases, 294 improved and two regressed.
The remaining 516 misses include 479 positive, 27 ambiguous and ten
disabled-language cases. All thresholds still apply per file.

### Selected replacement order

At `4f17470` the Ubuntu [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/51049516766/job/157617770710)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51049529388/job/157617812684)
produced `hhôm ` and `hohôm ` respectively on installed GTK. Unmodified
5.1.8 also duplicated input. Both builds failed Spanish delivery on both
runners. All 60 additional Qt transitions were ordered. The four private
GTK comparisons passed 207/207 each.

For traced addon bursts with Ctrl+A and no Backspace, start reading the
private GTK log after the committed marker. Require a selection notification
starting at zero before nonempty preedit. Permit one optional deletion and
one insertion of the expected length. The selection endpoints can change
during notification, so separately require the exact final text as before.
On archived traces through the Arch checks at `3c34789`, 1,058 successful
replacements met this condition, including 667 with serialized dispatch.
All 42 failures began composition before notification, 21 installed and
21 unmodified. Only trials with matching marker and result counts and
identifiable Ctrl+A events were included. This is a diagnostic guard.
The installed module still needs a fix.

### Round thirty-two results

At `4f17470`, both the original 50 strict reports and the public
three-word replay were unchanged from round thirty-one. No independent
gain. The strict gate still exited 1. The [daily writing files](tests/quality/README.md#everyday-writing-after-round-thirty-two)
were authored after that comparison. Verify their hashes, coverage
and uniqueness with `python tests/test_quality_inputs.py` before using
the full runner. This checks only inputs and cannot certify accuracy.

### Round thirty-two development

After a German cue, check a lower-case adjective against its stem in
the supplemental spelling table, or a capitalized compound against one
supplemental part and one common part. Reject competing English and
plain German spellings and ambiguous `ss`. Keep the standard candidate
competition and require the German engine to have rendered the umlaut.

Both German/English and European gained three words on the three-word
development replay. They gained 60 each on 15,693 German training words
containing a vowel digraph. No other outputs changed on either replay,
including the 25,709 English, French and Spanish training controls.
With six German prefixes, each profile also matched the parent on
14,946 English, 45,072 French and 15,354 Spanish switch comparisons
using development and dictionary spellings with digraphs.

### Grammatical context test results

At `1f95ac9`, replaying the frozen offline experiment against the
unchanged `b8052cd` engine gave the following deltas. The test split
contributed 125,964 additional synthetic switch controls per mode.
Neither method changed a miss to a different miss.

| Mode | Grammar gains | Losses | Switch losses | Guarded gains | Losses | Switch losses |
|---|---:|---:|---:|---:|---:|---:|
| French/English | 67 | 2 | 126 | 9 | 0 | 0 |
| Spanish/English | 19 | 2 | 3 | 8 | 1 | 0 |
| German/English | 1 | 0 | 0 | 1 | 0 | 0 |
| European | 90 | 4 | 129 | 18 | 1 | 0 |

The guarded variant still changed a previously correct Spanish word
and made unwanted changes in the development switches. Keep the
comparison offline and the original passage thresholds unchanged.

### Round thirty-one results

At `b8052cd` the native runner passed 13/50 strict files, 10/46
independent, exit 1. Four more passages were exact and none regressed
from `f205d89`. Round4 reached 117/160 French and 103/150 European.
Short Spanish reached 4/10. Against `5b782af` there were 237 gains and
two losses. Of 313 misses, 280 were positive, 23 ambiguous and ten
disabled. Literal and recovery cases all passed.

On the three-word public test replay French reached 656/1,016 in
French/English and 641/1,016 in European. Spanish reached 580/822
in Spanish/English and 577/822 in European. One more Spanish literal
changed in each, bringing the totals to 24 and 23. No other changes.

### Grammatical context experiment

The [offline comparison](tests/quality/README.md#grammatical-context-and-language-switches)
estimates parts of speech from training data and considers an accent
only when the native engine left a word as typed. The table shows
additional exact words and losses on development text. Switch losses
are additional unwanted edits in 214,113 separate synthetic controls
per mode. Each comparison starts from the same `b8052cd` native result.

| Mode | Grammar gains | Losses | Switch losses | Guarded gains | Losses | Switch losses |
|---|---:|---:|---:|---:|---:|---:|
| French/English | 248 | 3 | 135 | 28 | 2 | 4 |
| Spanish/English | 74 | 2 | 5 | 21 | 1 | 0 |
| German/English | 0 | 0 | 0 | 0 | 0 | 0 |
| European | 333 | 4 | 154 | 50 | 2 | 4 |

After a French phrase the model can change an English article to a
French preposition. A dictionary veto avoids these switches but still
confuses some present forms and participles. Neither model ships.

### Observed delivery at f205d89

On the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/51043607218)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/51043620842),
all 60 additional Qt transitions showed selection, clear and empty password
focus before synthetic typing. Minimum gap from focus to send was 119 ms.
All four private GTK jobs passed 207/207. Each of the 32 processes
published the initial empty state. All 392 subsequent normal-field setup
clears had an empty publication between start and acknowledgement by
the verifier. Ten publications on the Arch branch runner took at least
30 ms, the longest 87.5 ms. None crossed that threshold in the other
three private comparisons. This does not explain the earlier timeout.

Both Ubuntu jobs still failed queued input with the installed module and
the unmodified 5.1.8 build. Both lost address characters after starting
preedit too early. The plain keyboard and synchronous controls passed.

### Round thirty-one development

Test French prepositions after regular infinitives and plural verbs.
Require a known infinitive, present plural and matching participle in a
French phrase. Reuse feminine and plural agreement after avoir to
distinguish a participle from an English homograph. A first version
changed the adjective `double` in three training cases. Keep the
agreement bonus only for a close competitor or stronger participle.
In Spanish, check degree after `hay`, `lo` and the connecting words
`o`, `y`, `de`. The last three require preceding Spanish evidence.

For a switch diagnostic, combine all English dictionary words ending
in `e` with eight English article prefixes. Also put the article after
English words ending in `er` or `ent` with six prefixes each, including
French ones. The first version changed 94 articles in French/English
and 86 in European. Excluding attested English verbs and nouns from the
new French cue removed all differences in 38,194 comparisons per mode.

Against `f205d89` the three-word development replay gained nine French
and 23 Spanish restorations in the respective pairwise profiles and
European. No other word changed. A separate training diagnostic selects
lowercase `a`, `mas` and words ending in `e` following forms of avoir.
Among 10,078 French rows, 93 additional words were correct in French/English
and 92 in European. Both changed the Latin phrase `a posteriori` after
an infinitive. Among 7,331 Spanish rows, 118 additional words were correct
in Spanish/English and 116 in European. Six source occurrences of plain
`mas` changed in each, counted as errors. No changes in the 4,267 English
or 20 German controls or in the disabled language. These diagnostics
do not count toward the strict passage gate.

### Round thirty results

At `f3b9961` the strict runner still exited 1 with 13/50 files passing,
10/46 independent. Across 6,519 passages against `5b782af`, 233 became
exact and two regressed. Neither the strict results nor the separate
three-word public test counts changed from round twenty-nine. French
restored 650/1,016, Spanish 579/822 and German 967/1,118. European
restored 635, 576 and 963 respectively.

### Scratch publication and input order

The [plain Qt failure](https://github.com/peteVo/schnellerTyp-e/actions/runs/50870748725/job/157016638902)
had a confirmed second field, then acknowledgements for select-all,
Backspace and Tab. The last observation still showed the populated
second field with focus. No dummy password was sent. The rapid comparison
now checks for an empty source with focus **before** sending Tab, then
checks the empty destination with focus. The trace records selection
and clear events without their text.

In the [private GTK run](https://github.com/peteVo/schnellerTyp-e/actions/runs/50874024727/job/157028064310)
the fourth rapid trial timed out during setup. Backspace reached GTK at
801603174 µs. Its edit callback reported zero length at 801606399 µs,
but the verifier still saw four selected characters at the deadline.
The cause is unknown. Of 207 private checks, 195 passed and 12 did
not run after the setup error. The other three jobs passed 207 each.
Installed GTK independently lost part of the address in both Ubuntu
jobs and duplicated part of the replacement on push.

The scratch probes now replace their temporary observations atomically
without requesting durable storage on the UI thread. A failed write
stops the probe. Traced writes taking at least 30 ms are reported.
GTK schedules a sample after the clear callback returns so it can also
observe any insertion in the same edit. The periodic sample, three-second
deadline, backlog, preedit checks and exact text requirements remain.
This only changes the observers. It cannot order input in installed GTK.

## December 21 follow-up

### Round twenty-nine results

At `54833fd` all 50 strict reports were unchanged from `3d26f79`.
The separate three-word public test replay improved from 962 to 967
of 1,118 German restorations in German/English and 958 to 963 in
European. Edits to plain German stayed at seven and eleven respectively.
No other public counts changed.

### Round thirty development

When only the disabled language recognizes a less frequent word, try
preserving a common following plain word in that language. On the
three-word development replay French/English edited 75 of 27,975
Spanish words instead of 77. Spanish/English edited 50 of 24,036
French words instead of 52. Other native counts held. On the training
split, selecting contexts with a distinctive word scoring 3.75 to
4.49 in the prior three words prevented 14 changes on 59,901 Spanish
rows and 26 on 32,713 French rows. No other changes on this slice.

An abrupt switch is harder. Pair every distinct development spelling
and target also found by folded key in the disabled dictionary with
three synthetic prefixes per mode. French/English used `Trabajan`,
`viajan` and `escriben`. Spanish/English used `Cherchent`, `pensent`
and `ecrivent`. This intentionally assigns competing expectations to
identical prefixes. On 52,866 comparisons the initial phrase rule
missed 110 previously correct accents. Requiring a common literal
entry cut this to 19. Restricting the following word to lowercase
cut it to 14. The last policy prevented 15 disabled-language changes
and five other unwanted edits. No English changes. Prefer abstention
on this ambiguity. Keep these constructed comparisons separate from
the public and independent reports.

### Round twenty-eight results

At `3d26f79`, round4 French reached 116/160, short French 2/10
and verbs French 6/10. No losses. Of 6,519 passages, 233 improved
and two regressed against `5b782af`. The 317 misses included 284
positives, 23 ambiguity errors and ten disabled-language changes.
The gate still returned 1 with 13/50 strict files passing, including
ten of 46 independent files. All literal and recovery rows passed.

On the three-word public test replay Spanish/English improved to
579/822 and European Spanish to 576/822, two more restorations each.
All other counts held, including the separate apostrophe comparison.

### German compound and switch development

On the three-word development replay both enabled profiles restored
four more German words. The first attempt also changed a place name
in a synthetic switch and produced a partial umlaut edit on a German
training word with `ss`. Rejecting competing plain splits and `ss`
removed both changes. For each of six German prefixes, the two modes
then agreed with the parent on the following word in 2,491 English,
7,549 French and 2,564 Spanish cases per mode. These samples combine
development words and dictionary entries containing a German digraph.
They are switch controls, separate from the independent gate.

Among 15,693 German training words containing a vowel digraph there
were 93 more restorations per mode without other changes. On a
separate check for a preceding digraph, comparing the German spelling
when German is disabled prevented 23 unintended French and one
Spanish edit across 29,655 German training rows. No changes on the
French, Spanish or English training controls. On development text
French/English changed 15 of 8,946 German words, down from 19.

### Round twenty-seven

At `cfe5d9f`, the French travel group gained one positive, reaching
10/12. No passages regressed against `327afe0`. The gate still returned
1 with 13/50 files passing, ten of 46 independent. Against `5b782af`
there were 230 improvements and two regressions across 6,519 passages.
There were 287 missed positives, 23 ambiguity errors and ten changes
in disabled languages. The ordinary three-word public report was unchanged.

The separate `--after-apostrophe` diagnostic on the public test split
improved from 31 to 39 of 54 French restorations in both enabled profiles.
Both versions edited one of 272 plain French words and none of 265 English
words. These counts can overlap the ordinary public comparison and
do not contribute to any held-out passage score.

### Round twenty-eight development

Require the matching infinitive, feminine and plural after avoir for
four-letter French participles. Compare agreement against the plain verb
after être in established French. Carry evidence through a participle
to the following preposition. Test Spanish comparisons after forms of
ser and negative words, including conflicts with French and German.
On the three-word development replay French/English gained 15 restorations,
European gained 13 French ones and each Spanish profile gained six.
There were no increases in plain-word edits.

An additional training-split check compared lowercase `a` and `mas`
plus words ending in `e` immediately after selected auxiliaries.
Across 12,171 French and 7,351 Spanish rows this gained 94 and 33
restorations respectively in pairwise mode, 91 and 32 in European.
No other changes, including 4,298 English and 21 German controls.
This is a targeted development check, separate from the independent gate.

### Qt focus snapshots

The [cd0272d push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50767915501/job/156663120555)
stopped at the password precondition on trial five with the addon
and trial two with plain Fcitx. Neither trial sent the dummy password.
The last recorded events in `2orjy7ez` and `flc6hgqx` were compositor
acknowledgements of Tab. The failure message did not distinguish an
incorrect focus from a nonempty field. Both [PR controls](https://github.com/peteVo/schnellerTyp-e/actions/runs/50767924940/job/156663150334)
passed. The cause on the affected runner remains unknown.

The Qt probe previously published only on a 30 ms timer. A local
offscreen test checked its state 10 ms after startup and then after
processing queued focus notifications between three scratch fields.
The parent had no initial snapshot at that point. With publication
queued after each focus change, the initial read and 15 cycles passed.
This tests the observer separately from Wayland. The hosted timing,
source and target checks and exact password assertion remain unchanged.
In automatic traced Qt Wayland tests the editor reports a monotonic
timestamp, the field name and two empty flags on focus changes.
The new trace is disabled in manual mode.

At `327afe0` both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50867337419/job/157004775826)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50867348370/job/157004812401)
passed the 424-check matrix and 15 extra Qt trials per engine.
All 60 transitions to the password field with both fields empty
preceded the first dummy text send by 118,917 to 120,072 µs.
This verifies the order on those runs. Earlier intermittent Qt failures
remain unexplained. Both workflows passed seven of eight jobs.
Installed Ubuntu GTK lost the prefix of `manana@example.org` on both.
Unmodified 5.1.8 returned `m@example.org` and `@example.org` respectively.
The PR also reproduced `hôhôm ` on unmodified 5.1.8. All four private
serialized comparisons passed 207/207 with six forwarded Tabs each in
the focus test. Both Arch installed checks passed.

### Round twenty-six

At `06bfe48` the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50769394141)
passed seven of eight jobs and the [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50769401595)
passed six. Ubuntu's installed GTK module delivered `mañana@example.org`
and `example.org` respectively. Both traces show replacement preedit
before the selection cleared. The Arch PR also duplicated input as
`hohôm `. Both Ubuntu desktop matrices passed 424/424, including the
original Qt dummy field. The separate Qt repeats passed 15/15 with
each engine on each runner. All four private comparisons passed 207/207.
The installed async path remains a release blocker.

The strict gate passed 13/50 files, including 10/46 independent,
exit 1. Six more passages were exact with no losses from `cd0272d`.
On round4, French reached 115/160 and European 102/150. On short,
Spanish reached 2/10 and European 5/10. Other passage scores held.
The public test partitions gained one French restoration in French/English
and four Spanish restorations in both enabled profiles. No increase
in the number of changes to plain words on these partitions.

Against `5b782af` on all 6,519 passages, 229 became exact and two
regressed. Of 321 misses, 288 concern positive conversions, 23 ambiguity
and ten disabled languages. All literal and recovery rows passed.
Of 182 missed French/English and Spanish/English positives, 104 had
an attested plain competitor and 64 had multiple accented candidates
for the single missed word. Seven lacked the expected dictionary form.
The remaining seven involved a competing change, an unintended edit,
a sole accent candidate or multiple words. Expanding vocabulary alone
cannot address the bulk of these errors.

### Short-word development

The prior three-word replay missed 602 French prepositions typed as
`a` and 149 Spanish occurrences of `más` on development text. A single
word can also be the verb `a`, the English article or the conjunction
`mas`. The first experiment reused the existing grammatical cue. It
mistook the noun in `Cet été a été sec` for a verb and changed a quoted
Spanish label. A separate direct-adjacency check fixed both and lets
the longer-lived grammar tests keep their original behavior.

On the public development partitions the revised rule gained five French
and 19 Spanish restorations in both pairwise and European, with no change
to the aggregate count of plain-word edits. Authored development scores
were unchanged, including French at 144/152.

For a separate diagnostic, select every lowercase folded `a` and `mas`
from the four UD **training** partitions with the same three preceding
words. Across 7,724 French, 7,095 Spanish, 3,572 English and 17 German
occurrences, French/English restored 48 and Spanish/English 134.
European restored 45 French and 134 Spanish. Two French and five Spanish
source spellings no longer matched in each enabled mode. All seven
count as mismatches even where the source appears to omit an accent.
No English, German or disabled-language token in this slice was edited.
These diagnostics are separate from the independent gate.

### Replacement preedit after a timely clear

On the [unmodified GTK 5.1.8 comparison](https://github.com/peteVo/schnellerTyp-e/actions/runs/50763965574/job/156649983363)
at `15fa338`, trace `gs7jp2m1` shows an additional failure mode.
GTK received @ at 1213492434 µs, replayed Backspace at 1213493817
and reported an empty field at 1213493999. Preedit went from one to
seven characters before dropping to zero at 1213495203 with no
intervening document insertion. Only `example.org` survived. A timely
clear alone cannot prove that the queued input reached the document.

The queued Spanish addon comparison now requires uninterrupted preedit
through the first address in addition to the existing clear order and
exact document checks. It permits batched callbacks. A reset or document
edit before the address reaches 18 characters fails even if the next
word reaches that length. The trace is checked on timeout too.

Across retained synthetic backlog traces, the extra check identified
two interruptions after a timely clear, one at four characters on an
installed module and one at seven on the unmodified build. Existing
order checks caught 28 late clears on installed modules and 15 on
unmodified builds. Twelve installed trials, 240 private serialized and
56 synchronous trials passed both trace checks. These are diagnostic
samples from multiple commits, not an estimate of failure rates.

### Short-word baseline

At `cd0272d` the runner verified 50 manifests and passed 13 files,
including ten of 46 independent files. Exit 1. The four new reports
had 1/10 French, 0/10 Spanish, 10/10 German and 4/10 European positives.
All 64 new literal, ambiguous, disabled and recovery rows passed.
There were no changes on these 104 new cases compared with `5b782af`.

### Round twenty-five

At `791f2db` the strict runner exited 1, with 12/46 files passing
including 9/42 independent. Compared with `15fa338`, two more passages
were exact with no losses. Round4 French reached 113/160 positives,
113/122 conversion precision. Round4 European reached 101/150 positives,
101/147 conversion precision. There were 269 positive misses, 23 ambiguity
failures and ten disabled-language failures. Literal and Escape rows passed.

On the public development partitions, the three-word replay gained five
French and nine Spanish restorations in the pairwise profiles and six
French and eight Spanish in European. On the separate public test partitions
only Spanish improved, to 573/822 in Spanish/English and 570/822 in
European. No additional changes to plain words in either aggregate.
The [short-word group](tests/quality/README.md#short-words-in-everyday-sentences)
was authored later and is excluded from all results above.

### Round twenty-four

At `15fa338` all 46 frozen reports matched the previous passage
results, with 12 passes and exit 1. The public German test partition
with three preceding raw words gained one restoration in German/English
(962/1,118) and five in European (958/1,118). Changes to plain German
words held at seven and eleven respectively. All other native counts
were unchanged. French stayed at 649/1,016 and 635/1,016 in pairwise
and European. Spanish stayed at 572/822 and 569/822.

The [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50763956573/job/156649950634)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50763965574/job/156649983363)
each passed seven of eight jobs. Both Ubuntu runners passed 424 desktop
checks and all four rapid password controls. After queued selection and
clear, installed GTK kept only `@example.org` and `m@example.org`
respectively. Both unmodified builds duplicated the first letter in
`hhôm `. Both Arch jobs passed. The private frontend passed all 207
checks in each of the four jobs, including six forwarded Tabs each.

### French agreement and Spanish vocabulary

On development data the first extension to French passive forms also
changed English words after bare `est` or `sera`. With each prefix,
the comparison used all 3,169 English dictionary words ending in e
with at least five letters. The first attempt changed seven and 29
respectively in both French/English and European. Requiring established
French context and a lowercase auxiliary for the new inference matched
the parent on all 12,676 comparisons. The existing passive check still
applies without that extra context.

The initial Spanish expansion changed `Yo acondiciono` to an incorrect
third-person past tense. The revised generator retains the higher
frequency floor for final stressed vowels. All 2,155 additional forms
were tested after `Una`, alone, after `Save`, capitalized after `Una`
and with a .pdf extension after `Una`. Both Spanish/English and European
restored the first spelling and preserved the other four. These are
dictionary consistency checks. They do not measure independent accuracy.

### Results with callback ordering checks

At `2f10718` the [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50699750722)
passed six of eight jobs and the [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50699758025)
passed seven. The Ubuntu installed module lost the first six letters
of the synthetic address in both runs. The push also returned `hhôm `
on Ubuntu and `hohôm ` on Arch instead of `hôm `. Both Ubuntu desktop
matrices passed 424 checks each. The private asynchronous comparison
passed 207/207 on each of the four runners. Each included ten queued
Spanish clear trials with confirmed deletion before preedit and six
forwarded Tab presses in the focus comparison. The production gate
remains open.

### European language selection experiments

An offline experiment selected a pairwise engine using the current
word and up to three preceding words, with a weight of 0.7 per step
back. It used the existing frequency tables and character trigrams
for uncommon words. At a three-unit lead in log scores it gained eight
European restorations on the public development partitions without
losing an exact word. Starting each word immediately after three
words from another language instead lost 1,151 correct conversions
and introduced 89 unwanted edits. A conservative variant that could
only replace abstentions and required a full Zipf unit over every
plain spelling gained nothing at this margin. Neither model ships.

Carrying German context through a tied short word gained two German
restorations in German/English and five in European. But it also
changed English words and names including `gross` and `Mueller`.
The narrower rule requires an umlaut and retains competition from
plain words. The comparison used 2,491 English digraph inputs drawn
from the English frequency table and English development data with
case variants, after each of four prefixes in both modes. All 19,928
outputs matched the parent revision. This checks for new changes,
not the correctness of all parent outputs.

### GTK selection and preedit order

On the [Ubuntu push at 1db8ec2](https://github.com/peteVo/schnellerTyp-e/actions/runs/50697483724/job/156438534082)
the installed module produced `mañana@example.org` from the literal
`manana@example.org`. The scratch editor trace in `__o065ha` shows
the original Backspace at 764143922 µs, preedit length six at
764145407, replayed Backspace at 764145516, field length zero at
764145670, field length six at 764145699 and the first @ at 764145961.
The field already contained the composed word before @ arrived. The
engine cannot recover a technical token across this commit boundary.
In the private serialized comparison `c2vz23c_` the field reached zero
at 799102587 before replacement preedit began at 799105755. Compare
times only within each trace.

The Spanish backlog probe now checks both exact output and the order
of editor callbacks for each traced addon trial. It starts reading the
log after confirming the committed marker, so a clear from an earlier
trial cannot count. It requires an empty field before the first
nonempty replacement preedit. A raw key press, compositor response
or empty preedit alone cannot satisfy that condition. This check uses
the existing private synthetic traces and adds no synchronization
between the queued keys. The plain keyboard comparison has no addon
preedit and retains its exact output assertion.

### Round twenty-three

At `2063783` the strict runner exited 1. Twelve of 46 files passed,
including nine of 42 independent files. Spanish gained one more exact
passage on holdout-070 (147/158 positives, 147/150 precision). No
passage regressed from round twenty-two. Across 6,415 scenarios there
were 271 positive misses, 23 ambiguity failures and ten disabled-language
failures. Literal and Escape rows passed. Compared with `5b782af` the
policy gained 221 passages and lost two.

With three preceding words on the public test partitions, French
restorations rose by four to 649/1,016 in French/English and 635/1,016
in European. All other native counts stayed unchanged. The Spanish
development improvement did not carry over to those test partitions.
In three paired Windows benchmark runs the maximum median p99 was
6.2 µs. Nine of eleven checksums matched R00. Compared with round
twenty-two the only changed line was French/English. It now restores
`a préparé` like European.

### Round twenty-two

At `2445f37` all 46 reports and diagnostics matched round twenty-one
byte for byte across the core and both Windows kits. The strict runner
still exited 1. On the separate public test partitions with three words
of history, unwanted edits to Spanish in French/English fell from 23
to 22 of 9,169. Unwanted edits to French in Spanish/English fell from
25 to 23 of 6,512. All other native counts were unchanged.

### Round twenty-one

At `1db8ec2` the three Windows builds agreed on all 46 reports and
diagnostics. The strict runner exited 1. Of 6,415 passages, 272 positive,
23 ambiguous and ten disabled-language cases failed. Literal and Escape
recovery rows passed. Compared with `5b782af`, 220 became exact and
two regressed. Neither regression was new in this round.

French gained one positive on round4 (112/160) and two on the verbs
file (5/10). No other passage changed status. Twelve files passed,
including nine of 42 independent files. With three preceding words on
the public test partitions, French gained two restorations in each mode
(645/1,016 pairwise and 631/1,016 European). Unwanted changes to plain
French stayed at three and five. Other native counts were unchanged.

### Forwarded Tab comparison

At `6ea2bd0` both Ubuntu jobs ([push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50696796952/job/156436355169)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50696804086/job/156436378043))
and both Arch jobs ([push](https://github.com/peteVo/schnellerTyp-e/actions/runs/50696796952/job/156436355043)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50696804086/job/156436378104))
passed all 207 serialized checks each. Each private editor logged six
inline Tab presses in the focus comparison. This covers the separate
forward-key signal while the client is processing a reply. All four
private runs used asynchronous handling. On Ubuntu both installed and
matched upstream modules still lost the beginning of the synthetic
address. The PR upstream comparison also duplicated part of a word.
Neither build installs the experimental module.

### New conversation passages

At `c881e47`, the [104 new passages](tests/quality/README.md#travel-and-everyday-conversation)
scored as follows on the locked round twenty engine. All four files
preserved all four literal, four ambiguous, four disabled-language and
two Escape cases. The new tests do not replace any earlier file.

| Profile | Positive | Exact conversion precision | File |
|---|---:|---:|---|
| French/English | 9/12 | 9/9 | Below target |
| Spanish/English | 11/12 | 11/11 | Below target |
| German/English | 12/12 | 12/12 | Passed |
| European | 12/12 | 12/12 | Passed |

Across 6,415 cases, 217 gained and two regressed compared with `5b782af`.
12/46 files passed, including 9/42 independent files. Exit 1.

### Round twenty

At `6227ef4`, the MinGW core and both Windows desktop builds returned
identical reports and diagnostics for all 42 files. The strict runner
exited 1. Ten files passed, including seven of 38 independent groups.
Across 6,311 passages there were 271 positive misses, 23 ambiguity
failures and ten disabled-language failures. Literal and Escape recovery
rows all passed. Relative to `5b782af` there were 213 gains and two
losses. The two remaining regressions involve the English and French
spellings of trainee and a Spanish accent on a French noun after a
shared article.

All seven gains over round nineteen came from holdout-070, with no
new losses. French reached 137/160 positives with precision 137/139,
Spanish 146/158 with 146/149 and European 87/108 with 87/110.
German remained at 149/160 with 149/150. The separate public tests
with three preceding words showed two more French and two more
Spanish restorations in both pairwise and European modes. All
unintended edit counts stayed unchanged.

### GTK focus and forwarded keys

At `6227ef4` the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50668170416/job/156345935528)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50668174888/job/156345950552)
both passed seven of eight jobs. The installed GTK module returned
`@example.org` or `m@example.org` for the synthetic address. The PR
also retained the selection marker. Both original desktop matrices and
the new Qt Wayland comparisons passed. Passing later comparisons cannot
explain the [earlier missing Qt input](https://github.com/peteVo/schnellerTyp-e/actions/runs/50665463377/job/156337514324).

The [earlier private GTK test](https://github.com/peteVo/schnellerTyp-e/actions/runs/50666644017/job/156341197649)
committed the source word but left the focused destination empty.
The trace showed an extra Tab press with the ignored flag. Fcitx can
[emit forwarded keys while finishing a batched reply](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/fcitx-gclient/fcitxgclient.c).
The [second dispatch path](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L1299-L1306)
still queued that event with GDK. The private comparison now checks
the original context before unpacking replies and dispatches explicitly
forwarded keys while that request is active. The focus run requires
six forwarded Tabs in addition to the existing 24 text checks.
This tests an ordering hypothesis. The installed client remains unchanged.

## December 20 follow-up

### Round nineteen

At `95e798b`, 10/42 strict files passed, including 7/38 independent
files. Exit 1. Across 6,311 passages the runner reported 278 positive
misses, 23 ambiguity failures and ten disabled-language failures.
All literal and recovery rows passed. Compared with `5b782af` on
these same inputs, 206 passages improved and two regressed.

Relative to `7ee1712` ten more passages were exact and none regressed.
In holdout-070 German, positives rose to 149/160 with 149/150 precision.
European reached 85/108 with 85/109 precision. German vocabulary
reached 20/20 positives and 20/20 precision.

| Set | Positive | Literal | Ambiguous | Disabled | Recovery | Exact conversion precision |
|---|---:|---:|---:|---:|---:|---:|
| umlauts DE | 11/12 | 4/4 | 3/4 | 4/4 | 3/3 | 11/12 |
| umlauts European | 12/12 | 4/4 | 4/4 | 4/4 | 3/3 | 12/12 |

With three prior words on the separate public test partitions,
German restorations increased by 12 in each mode to 961/1,118
in German/English and 953/1,118 in European. Unintended changes
on the 10,358 German literals stayed at seven and eleven respectively.
All other native counts were unchanged.

### Round eighteen

At `7ee1712` all 40 language reports and diagnostics were identical
on the MinGW core, MinGW desktop and MSVC desktop builds. The strict
runner exited 1 with 9/40 files passing, including 6/36 independent
files. Compared with `5958342` the Spanish holdout-070 positives rose
to 145/158 with precision 145/148. There were no losses. Across all
6,257 passages, 194 gained and two regressed compared with `5b782af`.
There were 287 positive misses, 22 ambiguous and ten disabled-language
failures. Every literal and recovery row passed.

| Set | Positive | Literal | Ambiguous | Disabled | Recovery | Exact conversion precision |
|---|---:|---:|---:|---:|---:|---:|
| articles FR | 7/10 | 3/3 | 4/4 | 4/4 | 2/2 | 7/7 |
| articles ES | 9/10 | 3/3 | 4/4 | 4/4 | 2/2 | 9/9 |
| articles DE | 4/4 | 2/2 | 2/2 | 2/2 | 2/2 | 4/4 |
| articles European | 6/6 | 2/2 | 2/2 | 2/2 | 2/2 | 6/6 |

Using the same three prior words as round seventeen on the public
test partitions, Spanish restorations increased to 570/822 in Spanish
mode and 567/822 in European. All other native counts were unchanged.

### Round seventeen

At `5958342`, the [frozen phrase tests](tests/quality/README.md#shared-words-in-phrases)
and earlier groups gave 7/36 strict passes, exit 1. Four independent
files passed, all German. Against `aebbaec` on 6,185 passages, three
disabled phrases became exact, with no losses. The earlier switch FR
set reached 12/12 disabled and 11/11 precision. Borders ES reached
10/12 disabled and 11/13 precision. There were 284 positive misses,
22 ambiguous and ten disabled, with all literal and recovery rows exact.

| Set | Positive | Literal | Ambiguous | Disabled | Recovery | Exact conversion precision |
|---|---:|---:|---:|---:|---:|---:|
| phrases FR | 7/8 | 3/3 | 3/3 | 10/12 | 3/3 | 7/9 |
| phrases ES | 5/8 | 3/3 | 3/3 | 11/12 | 3/3 | 5/6 |
| phrases DE | 6/6 | 2/2 | 2/2 | 4/4 | 2/2 | 6/6 |
| phrases European | 5/6 | 2/2 | 2/2 | 4/4 | 2/2 | 5/5 |

Use the [published word test](#alternative-language-models) with
`--history 3` on both revisions to measure the longer cue. Each replay
starts from reset and accepts at most three preceding raw words before
the scored word. In French mode the count of unintended changes to
Spanish fell from 24 to 23 of 9,169. In Spanish mode changes to French
fell from 32 to 25 of 6,512. Restorations held at 641/1,016 French,
569/822 Spanish and 949/1,118 German in pairwise modes. European had
627, 566 and 941 respectively. Other native counts were unchanged.

### Rounds fifteen and sixteen

At `e2d73b8`, the [strict runner](tools/verify-automatic-quality.py)
verified all 32 hashes and counts, passed 6/32 files and exited 1.
Only three of the 28 independent files passed every threshold, all
German. Relative to `5b782af` on the same 6,095 passages, 186 became
exact and two regressed. French retained `trainee` where `traînée`
was expected. European changed French `Un indice` to Spanish `Un índice`.
Of 310 misses, 279 were positive conversions, 22 ambiguous forms and
nine disabled languages. Every literal and Escape recovery case passed.
These are whole-passage results, including switches within a sentence.

| Set | Positive | Literal | Ambiguous | Disabled | Recovery | Exact conversion precision |
|---|---:|---:|---:|---:|---:|---:|
| borders FR | 9/12 | 4/4 | 4/4 | 11/12 | 4/4 | 9/11 |
| borders ES | 11/12 | 4/4 | 4/4 | 9/12 | 4/4 | 11/14 |
| borders DE | 12/12 | 4/4 | 4/4 | 11/12 | 4/4 | 12/13 |
| borders European | 11/12 | 4/4 | 4/4 | 8/8 | 4/4 | 11/11 |
| verbs FR | 3/10 | 3/3 | 5/5 | 3/3 | 3/3 | 3/3 |
| verbs ES | 7/10 | 3/3 | 5/5 | 3/3 | 3/3 | 7/7 |
| verbs DE | 10/10 | 3/3 | 5/5 | 3/3 | 3/3 | 10/10 |
| verbs European | 5/10 | 3/3 | 5/5 | 3/3 | 3/3 | 5/5 |

After freezing the boundary sets at `bcb6d8a`, round fifteen protected
eight more disabled-language passages with no losses. Seven were on
the new sets and one was on switch DE, now 6/6 disabled and 12/12
precision. After freezing the verb sets at `b245015`, round sixteen
restored twelve more passages without a loss. Eight were on the new
sets. The other four increased round4 positives to 111/160 FR, 126/160 ES
and 100/150 European, with precision 111/120, 126/129 and 100/147.
All earlier hashes and targets remain unchanged.

On the separate published word test, French/English changed 13 of
11,476 German words instead of 36. It restored 633/1,016 French words
and Spanish/English restored 567/822 Spanish words. European restored
601/1,016 and 561/822 respectively. Other native counts were unchanged
from round fourteen. This two-word experiment cannot measure the
longer German adjective cue, which has separate engine tests.

### Dictionary lookup cost

Alternating the same [typing benchmark](tools/benchmark-typing.cpp)
between `e2d73b8` and the ASCII lookup optimization gave the following
medians over nine runs per build. Each run replayed 348,400 events
in a MinGW Release build. All output checksums matched between these
two builds. The [separate comparison with R00](#december-19-follow-up)
has a known European difference. Timings are in microseconds per key.

| Profile | p50 before → after | p95 before → after | p99 before → after |
|---|---:|---:|---:|
| French/English | 0.5 → 0.3 | 1.1 → 0.8 | 1.7 → 1.2 |
| Spanish/English | 0.5 → 0.3 | 1.1 → 0.7 | 1.7 → 1.3 |
| German/English | 1.0 → 0.7 | 3.1 → 2.3 | 4.5 → 3.4 |
| European | 1.4 → 1.1 | 3.9 → 2.9 | 5.8 → 4.4 |
| Automatic | 1.2 → 1.0 | 3.9 → 3.2 | 5.7 → 4.6 |
| Vietnamese/English | 0.6 → 0.6 | 1.7 → 1.6 | 2.5 → 2.3 |

### Both GTK input paths

At `63633ca`, the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50630155539)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50630163062)
passed seven of eight jobs each. All four serialized builds passed
**207/207** with synchronous mode unset. Each retained the original
175 checks and added eight rapid and eight Spanish assertions for each
of the GTK filter and snooper routes. The harness requires the dispatched
event's route in the callback marker. The private module requests
surrounding text after the previous shortcut finishes and rechecks focus
after the editor callback. The installed Ubuntu clients returned
`manaexample.org` and `manan@example.org` for `manana@example.org`.
Unmodified 5.1.8 returned `mana@example.org` and `@example.org`.

### Earlier delivery and vocabulary measurements

**Release blocked.** Both hosted Arch clients duplicated the first
letter of the replacement at `37658f1`. Both Ubuntu clients lost text.
The [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50605543688)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50605547909)
each passed six of eight jobs. The installed asynchronous GTK 3
module produced `hhôm ` on Arch and shortened `manana@example.org`
to `@example.org` and `mana@example.org` on Ubuntu. The Ubuntu PR also
produced `hômhôm `. The unmodified 5.1.8 build failed on both Ubuntu
runners. The private serialized build passed 175/175 on all four runners.

### Rounds thirteen and fourteen

The [strict runner](tools/verify-automatic-quality.py) verified all 24
files and exited 1 on both `b180901` and `37658f1`. Five of 5,859
passages became exact and none regressed. Among 290 remaining misses,
263 involve positive conversions, 22 ambiguous forms and five disabled
languages. All literal and Escape recovery cases passed. Three development
files and one of the twenty independent files passed every target.

The following four sets were frozen at `14a1045` before either change.
Neither round changed these scores.

| Vocabulary | Positive | Literal | Ambiguous | Disabled | Recovery | Exact conversion precision |
|---|---:|---:|---:|---:|---:|---:|
| French | 18/20 | 8/8 | 8/8 | 6/6 | 6/6 | 18/18 |
| Spanish | 17/20 | 8/8 | 8/8 | 6/6 | 6/6 | 17/18 |
| German | 19/20 | 8/8 | 8/8 | 6/6 | 6/6 | 19/19 |
| European | 16/20 | 8/8 | 8/8 | 6/6 | 6/6 | 16/17 |

On the [earlier sets](#december-19-follow-up), holdout-070 Spanish
rose from 143 to 144/158 with precision 144/147 at `7e600da`. German
rose from 137 to 141/160 with precision 141/142 at `37658f1`. Other
scores held. French development still missed its target at 144/152.

On the [separate published word test](#alternative-language-models),
pairwise French rose from 626 to 630/1,016 and Spanish from 564 to
566/822. German rose from 939 to 949/1,118. European rose from 594 to
598, 558 to 560 and 935 to 941 on those same partitions. All sixteen
native counts of unintended literal edits held steady. Word tests and
passage evaluations have different units and remain separate.

## December 19 follow-up

**Release blocked.** The installed GTK 3 client still loses or duplicates
input and 16 of 16 independent language evaluations miss at least one
target. The [draft PR](https://github.com/peteVo/schnellerTyp-e/pull/9)
tracks CI and local portable archives for the current revision.

### Queued GTK focus

At `e9e7333` the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50539864216)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50539870304)
each passed 175/175 private serialized checks on both Ubuntu and Arch.
That includes 24/24 rapid, 24/24 Spanish clear, 24/24 queued Tab and
103/103 profile checks per job. Unmodified 5.1.8 on both Ubuntu runners
also passed the new Tab checks but failed the Spanish test. The installed
Ubuntu branch changed the technical token to `mañana@example.org` and
the PR kept only `m@example.org`.
The installed Arch branch produced `hhôm ` instead of `hôm `.
See the [comparison and limits](#private-gtk-3-frontend-comparison).

### Rounds eleven and twelve

Compare `d30cb80` with `07075a3`. The two new pairs of files were
frozen at `1a76d91` and `dae8608` before their respective policy changes.
The [strict runner](tools/verify-automatic-quality.py) verified all
20 manifests, including the original sixteen. Both revisions passed
3/20 files and exited 1. Across 5,667 passage scenarios the newer
engine gained eight exact results and lost none. Five gains preserved
disabled languages and three preserved ambiguous words.

| Additional set | Positive | Literal | Ambiguous | Disabled | Recovery | Exact conversion precision |
|---|---:|---:|---:|---:|---:|---:|
| switch FR | 11/12 | 6/6 | 6/6 | 10 → 11/12 | 4/4 | 11/12 |
| switch ES | 11/12 | 6/6 | 6/6 | 12/12 | 4/4 | 11/11 |
| switch DE | 12/12 | 6/6 | 11 → 12/12 | 5/6 | 4/4 | 12/13 |
| switch European | 12/12 | 6/6 | 9 → 11/12 | 6/6 | 4/4 | 12/13 |

On the [earlier sets](#december-19-language-evaluation), disabled-language
scores improved to 32/32 for holdout-070 ES and round4 FR, 31/32 for
round4 ES and 8/8 for transfer FR. Corresponding exact conversion precision
became 143/146, 110/119, 124/127 and 25/25. Other scores were unchanged.

On the separate [published word test](#alternative-language-models),
French mode changed 24 of 9,169 disabled Spanish words instead of 40.
Spanish mode changed 32 of 6,512 disabled French words instead of 40.
European mode changed 10 French and 26 Spanish literals instead of 12
and 28. It restored 594/1,016 French words, down one. The new rules
favor abstention when the same prefix can require different spellings.
All other native counts matched. No experimental model ships.

The three alternating R00 comparisons at 139,360 keys per mode matched
10/11 output checksums. European retained the previously reviewed
`a préparé` change. Highest median p95/p99 was 6.3/8.9 µs. A second
measurement used nine alternating pairs at 348,400 keys per mode.
Legacy median p50 times in µs were vi 0.1 → 0.1, de 0.1 → 0.1,
auto 1.4 → 1.0 and auto-vi-en 0.7 → 0.5. French/English and
Spanish/English both moved from 0.3 to 0.4, one timer increment.
Standalone French and Spanish stayed at 0.1. These measure engine work
only. Timing varies with machine load.

## December 19 language evaluation

Compare the pre-resume `5b782af` with `d30cb80`. The first expanded
evaluation preceded this campaign extension. The [second](tests/quality/README.md#december-19-independent-evaluation)
was frozen at `fc0f547` before the new rules, and the [supplementary
set](tests/quality/README.md#related-word-forms-and-language-changes) at
`572235c` before rounds eight and nine. SHA-256 values and counts matched
all sixteen files including development. Each positive requires an exact
whole passage. Precision divides exact positives by all changed passages,
including partial conversions. The positive fraction is recall. Ambiguity
measures exact abstention.

| Set and profile | Previous positive | Candidate positive | Precision | Literal | Ambiguous | Disabled | Recovery |
|---|---:|---:|---:|---:|---:|---:|---:|
| holdout-070 FR | 123/160 | 133/160 | 133/135 | 176/176 | 54/55 | 32/32 | 32/32 |
| holdout-070 ES | 117/158 | 143/158 | 143/147 | 176/176 | 52/55 | 31/32 | 32/32 |
| holdout-070 DE | 135/160 | 137/160 | 137/138 | 176/176 | 54/55 | 32/32 | 32/32 |
| holdout-070 European | 67/108 | 84/108 | 84/108 | 176/176 | 87/91 | 32/32 | 33/33 |
| round4 FR | 104/160 | 110/160 | 110/120 | 170/170 | 50/50 | 31/32 | 32/32 |
| round4 ES | 119/160 | 124/160 | 124/128 | 170/170 | 50/50 | 30/32 | 32/32 |
| round4 DE | 160/160 | 160/160 | 160/168 | 170/170 | 42/50 | 32/32 | 32/32 |
| round4 European | 88/150 | 99/150 | 99/147 | 170/170 | 75/75 | 32/32 | 36/36 |
| transfer FR | 21/28 | 25/28 | 25/26 | 12/12 | 12/12 | 7/8 | 8/8 |
| transfer ES | 24/28 | 25/28 | 25/29 | 12/12 | 11/12 | 6/8 | 8/8 |
| transfer DE | 27/28 | 27/28 | 27/28 | 12/12 | 11/12 | 8/8 | 8/8 |
| transfer European | 19/28 | 23/28 | 23/30 | 12/12 | 10/12 | 8/8 | 8/8 |

**All twelve independent runs exited 1.** German reached 160/160 in
round4 but changed eight ambiguous inputs. Across all 5,507 scenarios,
136 became exact and one regressed. French gained eleven earlier positives
and lost one when `traînée` and `trainée` competed and the engine abstained.
Rounds eight and nine gained seven exact cases over `f79ac3c` without a
loss. None of those gains were on the supplementary set. Compare builds
within each row. European passages share material with the other sets.

Development positives reached 144/152 French, 150/157 Spanish, 151/151
German and 102/105 European. Other development categories passed.
The strict [wrapper](tools/verify-automatic-quality.py) exits 1 with
3/16 files passing. A prefix audit found incompatible outputs at one
distinct initial word boundary per pairwise profile and two for European.
For example, the same `La reunion ` can precede either a French or a
Spanish continuation. This explains some abstentions. It does not show
that the accuracy targets are unattainable.

Older fixed final positives were 34/34 French, 43/43 Spanish and 38/38
German. An earlier French miss is `au marche`. Press Escape before
committing a word for literal spelling, or enter the intended accent
directly.

### Alternative language models

The [offline comparison](tests/quality/README.md#offline-word-context-experiment)
was frozen at `793898f` before scoring the published test partitions.
Each result below is exact restorations **and** unwanted literal changes
for individual words. More restorations and fewer changes are preferable.
These measurements do not count as passage test results.

| Profile and text | Opportunities | Literals | Native | Word pair | Pair with fallback | Conservative |
|---|---:|---:|---:|---:|---:|---:|
| French, FR | 1,016 | 5,496 | 626 and 3 | 714 and 4 | 727 and 5 | 626 and 3 |
| Spanish, ES | 822 | 8,347 | 564 and 23 | 598 and 24 | 639 and 28 | 571 and 24 |
| German, DE | 1,118 | 10,358 | 939 and 7 | 939 and 7 | 940 and 7 | 940 and 7 |
| European, FR | 1,016 | 5,496 | 595 and 12 | 687 and 13 | 699 and 14 | 595 and 12 |
| European, ES | 822 | 8,347 | 558 and 28 | 593 and 26 | 633 and 31 | 565 and 29 |
| European, DE | 1,118 | 10,358 | 935 and 11 | 935 and 11 | 936 and 11 | 936 and 11 |

On 17,787 English literal words the native and conservative counts of
unwanted changes were 1, 1, 0 and 2 for French, Spanish, German and
European respectively. The fallback model changed 2, 4, 0 and 3.
It also increased changes to disabled Spanish in French mode from 40
to 48 and disabled French in Spanish mode from 40 to 47.

The conservative method gained 13 French and 43 Spanish restorations on
development text with no additional changes to plain words. On test text
its French gain disappeared and it introduced an extra Spanish change.
None of these models ship. The original targets, corpora and runtime
language choices remain in force.

## 0.7.0 Windows portable candidate

**Release blocked.** [Draft PR #9](https://github.com/peteVo/schnellerTyp-e/pull/9)
targets the open Linux PR #8. The tested code revision is
`d30cb80f6273e9790b420435f22b3bddf920c905` on `feat/retro-workstation`, which
includes Linux 0.6.1 source `5a82ea16ae25f5ed75dd17c74c5b7cd398ad7e8e`.
The GTK reproduction and the independent language scores above are open gates.
The ZIPs include the Shift guard, contrast, service status, retry and
language changes. The [draft PR](https://github.com/peteVo/schnellerTyp-e/pull/9)
tracks the current source, workflow results and local package checksums.

Windows x64 build 10.0.26300 used Qt 6.11.2, libuiohook 1.2.2 at
`23acecfe207f8a8b5161bec97a8a6fd6ad0aea88`, fresh Release directories and
warnings as errors. Core passed **16/16** in `build/core-d30cb80`.
MinGW and MSVC passed **29/29 each** in `build/candidate-d30cb80` and
`build/msvc-d30cb80`. Both built the interactive probe without running it.
All sixteen strict quality reports matched the locked evaluation byte for
byte on each build. Both desktop kits passed 25 repeated synthetic
delivery runs. The extracted apps passed simulated service checks at
125%, 150% and 200% effective scaling.

| Kit and local archive | Bytes | SHA-256 |
| --- | ---: | --- |
| MinGW 13.1.0, `build/rc-d30cb80/schnellerTyp-e-0.7.0-windows-x64-mingw.zip` | 45,193,168 | `eb939d13d98da8d02b2e1258b6c37958cc44e1780dcc2b9893cebbcac6f53798` |
| MSVC 19.52, `build/rc-msvc-d30cb80/schnellerTyp-e-0.7.0-windows-x64.zip` | 50,374,033 | `5aba6802e8c24bd2162666cf22e8811992e26a57d480ac752a22b477585584e4` |

The verifier checked SHA-256, x64 headers, release layout and licenses.
Each extracted app passed **426/426 checks** with capture stopped, spaces and
Unicode in the extraction path and a Windows-only PATH. The summaries are
`portable-verification.json` in `build/rc-check-d30cb80` and
`build/rc-check-msvc-d30cb80`. Static PE import scans resolved all imports
on this host across 78 MinGW and 82 MSVC images. Both archives are unsigned.
The MinGW deployment tool reported missing optional D3D12 compiler DLLs.
Software rendering passed. Hardware rendering remains unverified.

Each desktop kit produced 204 isolated PNGs, including first use, the six
pages at 640×560, 820×740, 920×720 and 1024×768, confirmation, failed save
and tray badges. Standard profiles passed 426 checks each at 100% light and
dark, 125% light, 150% dark and 200% light. Large dark text passed 450 checks
and high-contrast System colors passed 428. Review included keyboard and
pointer navigation, accessible names, scroll-to-focus, the selected language,
Vietnamese input and the recovery action after a failed save. The detached
menu and synthetic display tests leave real taskbar and monitor behavior open.

Across the five workstation surfaces, the lowest measured text contrast
was 4.53:1 in Light and 4.88:1 in Dark. Border minima were 3.09:1 and
3.19:1, focus minima 4.39:1 and 7.29:1 and selected text 10.29:1 and
8.26:1 respectively. These measurements cover the palette values.
System colors and actual assistive technology still need physical checks.

The Quick smoke suite checks the rendered controls' text and
background colors and opacity, including disabled actions and the German
and Vietnamese options that depend on other switches. It captures
`disabled-vi-minimum.png` and `disabled-de-minimum.png` after scrolling.
Look for the prerequisite at the end of each label, a visible saved value
and no clipping at the lower edge of the viewport.

An isolated upgrade check wrote the profile through the published 0.4.0
Settings implementation. 0.7.0 read the legacy mode, capture preferences,
shortcut, VNI and personal literal settings with default appearance and no
application rules. After it saved the two new settings, the 0.4.0 reader
reopened the same profile and verified its original values. This used a
private INI file in a Unicode path.

Three alternating R00 and d30cb80 benchmark pairs replayed 139,360 keys
per profile per run. Ten checksums matched. The sole European difference
was a correct participle in `L'étudiante a préparé un gâteau au café.`
The median p50 times in µs changed from 1.4 to 1.0 in Automatic and 0.7
to 0.6 in Vietnamese + English. The largest median p95 and p99 were
6.5 and 9.9 µs in the hidden experiment. These timings cover the core.

At d30cb80 the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50499456872)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50499462571)
each passed 7/8 jobs. Ubuntu passed 21/21 native tests, 424/424 across
four clients, 103/103 each on the two GTK matrices and 15/15 each on
the rapid dummy password comparisons. Both installed GTK clients
produced `@example.org` after the queued Spanish clear. Both serialized
comparisons passed all 151 checks. See the [ordering evidence](#private-gtk-3-frontend-comparison).

### Earlier hosted packages

The [5398853 branch workflow](https://github.com/peteVo/schnellerTyp-e/actions/runs/50311108869)
passed core 16/16 on Ubuntu, Windows and macOS, Clang ASan/UBSan 16/16 and
Arch native CTest 21/21. Arch built
`schnellertype-e-fcitx5-0.7.0-1-x86_64.pkg.tar.zst` from the same revision
with GCC 16.2.1, Fcitx 5.1.25 and Qt Base 6.12.1. The package was 3,158,992
bytes, SHA-256 `9da98ea9e8311f7f1829b954feb3517fc13069a92ea317b943fba04f79f2d682`.
The runner retained the checksum and layout evidence. No package was installed.
The macOS adapter passed 18/18 and the hosted bundle's Mach-O minimum was
macOS 26.0. Registration and native typing remain physical tests.

At `5398853`, seven of eight jobs passed on both the branch and PR.
Windows Qt 6.8.3 passed 28/28. On Ubuntu the
[branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50311108869/job/155189311665)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50311118319/job/155189345589)
passed native CTest 21/21, four clients 424/424, independent GTK matrices
103/103 each, 39 connected and five disconnected settings checks, including
invalid rule recovery, and both 15/15 dummy password comparisons.
The three rapid checks passed 24/24 each. The branch appended `hôm `
to the marker instead of replacing it. The field grew 194 µs before
GTK replayed Ctrl+A. The PR passed this queued test. Both failed the
separate asynchronous Spanish clear test. The paced, plain keyboard and
synchronous controls passed 8/8, 4/4 and 8/8 respectively.

The new `desktop-smoke-capture` scenario exercises the running Quick
interface and detached tray menu with synthetic service actions. It checks
failure during pause, denial, nested requests, retry, preserved pause and
restart. It requires the same isolated no-hook, no-tray launch as the other
desktop tests and checks that the native service stays stopped.

Reproduce the build and smoke with the [local packaging instructions](RELEASE.md#local-windows-070-candidate).
A clean Windows machine, actual hook operation and physical accessibility
checks remain pending. [Physical acceptance](PLATFORMS.md#physical-acceptance-and-approval)

### Service recovery and queue tests

At `3e8fef6` both Windows kits passed 29/29 suites. The simulated service
passed 18 checks, including tests at 125%, 150% and 200% in each extracted
archive. Each archive passed 426/426 standard checks with capture stopped.
The [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50363586629)
passed six jobs and the [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50363596905)
passed seven. Both Ubuntu jobs lost letters after the queued Spanish clear.

Run `ctest --test-dir <build> -R "^windows-delivery-synthetic$" -V` on
Windows to check the subsequent queue fix. The replay holds a translated
key across a pause, resume or application rule reload. A stale first
`a` followed by a fresh `a` must leave the fresh key alone. Two fresh
letters in the Vietnamese override must queue one replacement with `â`.
The replay checks that current Ctrl+A cancels it and stale Ctrl+A cannot.
It also checks two queued Backspaces and a target change without starting
the hook. The same test replays the interactive probe's 150 cases across
12 mode and input method combinations plus the 20-line stress case.
It applies queued edits to a string immediately or after all translated
keys have arrived. It checks the destination, edit generation, erase
bounds, pending press count, tagged acknowledgements and final text.
It does not use a worker thread, OS keyboard layout, live hook or SendInput.
The live timing limits in [Platforms](PLATFORMS.md) still apply.

All four profiles missed the original independent positive gate and
changed some valid raw spellings. The [updated results](#december-19-language-evaluation)
include both new sets. The Linux compound-commit changes address reproduced AltGr
reordering. Queued shortcut delivery can still lose or duplicate text.
[Traces and CI links](docs/DEVELOPMENT-LOG.md)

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
Both controls passed 8/8. The [GTK 3 frontend at 5.1.8](https://github.com/fcitx/fcitx5-gtk/blob/5.1.8/gtk3/fcitximcontext.cpp#L630-L641)
queues unhandled events in the asynchronous callback. The addon cannot assume
that the application has acted on a forwarded shortcut before its next commit.
This affects the tested Arch stack as well as Ubuntu. A passing comparison
with synchronous processing does not establish a general fix. Keep this
release gate open pending a frontend ordering fix or verified mitigation.
The owner can forward the synthetic reproduction to fcitx5-gtk with the
version list, trace and plain/synchronous controls from the Arch artifact.
Retest the original asynchronous path before clearing the gate.

At `3e8fef6` the [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50363586629/job/155371744565)
and [Ubuntu PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50363596905/job/155371779051)
both produced `hômhôm ` after one original `hoom ` sequence. GTK replayed
Ctrl+A 135 µs and 109 µs respectively after preedit reached length three.
Both editor traces show the same field lengths in sequence, 14, 17, three
and seven. The two controls passed 8/8 each. The same test passed on the
Arch PR and Ubuntu branch. These observations cannot establish which
call inserted the first copy. Suppressing every preedit commit on reset
would risk losing legitimate compositions and would leave the earlier
append case unresolved.

### Private GTK 3 frontend comparison

The [pinned GTK frontend](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L630-L641)
queues unhandled events for GTK to deliver later. A selection change can
reset the input method. Replaying a shortcut directly at the completion
callback still lost text in [the first experiment](https://github.com/peteVo/schnellerTyp-e/actions/runs/50471507459/job/155733418307).
Subsequent keys had already reached the daemon.

The [private comparison patch](tools/gtk3-dispatch.patch) keeps one D-Bus
request in flight per focused context. It lets GTK process the rejected
event, including any selection reset, before sending the next request.
Both snooper and filter paths use the queue. Focus loss discards unsent
events and invalidates the outstanding callback. The GTK main loop remains
asynchronous. No sleeps, synthetic selection handling or system changes.

At `9e6ade6` the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50472888845/job/155737762046)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50472894155/job/155737778954)
each passed 24/24 rapid queued checks, 24/24 Spanish clear checks and
103/103 profile checks with serialized dispatch. Both installed frontend
tests still produced `example.org` in place of `manana@example.org`.
In the private branch trace `jcjogj8l`, the first queued selection changed
at 949154937 µs, the field cleared at 949157837 and new preedit began at
949160021. The asynchronous callback marker was present and sync was unset.

At `f79ac3c` the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50474489833/job/155742723510)
and [pull request](https://github.com/peteVo/schnellerTyp-e/actions/runs/50474494487/job/155742738245)
compared the same GTK 5.1.8 source with and without serialization. Each
scratch process mapped the selected module with sync unset.

| GTK 3 module | Queued replacement, expected `hôm ` | First token after clear, expected `manana@example.org` |
| --- | --- | --- |
| Ubuntu installed | Branch `hômreplace 12345 hôm `, PR 8/8 | Branch `manan@example.org`, PR `mañana@example.org` |
| Unmodified 5.1.8 | Branch `hôhôm `, PR `hhôm ` | Branch `m@example.org`, PR `@example.org` |
| Serialized 5.1.8 | 24/24 on each runner | 24/24 on each runner |

Both serialized profile matrices also passed 103/103. Both Arch jobs
([branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50474489833/job/155742723522),
[PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50474494487/job/155742738493))
retained the marker in `replace 12345 hôm ` with the installed module.
The matched comparison isolates the dispatch change on Ubuntu. The
private Arch comparison uses the same patch and an unprivileged user.
At 059851c the [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50498648301/job/155816817732)
and [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50498653556/job/155816833394)
each passed the same 151 serialized checks on Fcitx 5.1.25, fcitx5-gtk
5.1.8 and GTK 3.24.52 with synchronous mode unset. The installed PR
client still retained the old marker. Installed delivery remains a
release blocker.

Use the Linux desktop probe build and dependencies from the Ubuntu job,
including extra-cmake-modules. With the pinned fcitx5-gtk checkout available
at `build/fcitx5-gtk-src`, run the two commands separately.

```sh
bash tools/verify-gtk-order.sh build build/fcitx5-gtk-src upstream
bash tools/verify-gtk-order.sh build build/fcitx5-gtk-src serialized
```

Both use an archived source copy and a private module cache for the scratch
editor. The harness verifies that the editor mapped the intended module.
The additional `--gtk-focus` comparison queues `hoom` and Tab together
six times. Each burst ends at Tab. After confirming the second scratch
entry has focus, check the first entry for a single `hôm` and the second
for an empty value. Type `tooi ` in the second entry, require `tôi `,
then clear it and return to verify the original word. These 24 assertions
are separate from rapid replacement, Spanish clear and profile checks.
CI runs the unchanged pinned control when the installed Spanish step fails.
Every failing replay returns nonzero. The patch is research evidence only.
The original prototype aborted on overflow. The [private boundary checks](docs/GTK-DISPATCH.md#private-boundary-checks)
now report rejected events and fail the comparison. Lossless backpressure,
real disconnect recovery and other GTK applications remain unverified.
Do not install this test module. The addon alone cannot order events already
queued by a foreign client. No upstream submission has been made.

### Spanish clear and missing input

The [Linux 0.6.1 failure](https://github.com/peteVo/schnellerTyp-e/actions/runs/47366939084/job/145159171821)
started the address with `na@` instead of `manana@`. The French text in the
second field was left by the previous scenario. There was no event trace.

To reproduce the transition from Spanish compose Undo to the technical
sample, use the original 20 ms key interval and the original 100 ms pause
after Ctrl+A and Backspace. This focused case skips the empty-field check
used to isolate independent matrix cases. Only the queued variant suspends
the private GTK editor through the first word.

```sh
python3 tools/verify-linux-desktop.py --build-dir build --clients gtk-wayland \
  --gtk-delivery-repeats 2 --gtk-spanish-clear --key-delay-ms 20 --trace-input
```

Repeat separately with `--gtk-delivery-backlog`, then with that flag plus
`--engine keyboard` and finally with that flag plus `--gtk-sync`.
The last comparison sets `FCITX_ENABLE_SYNC_MODE=1` only in the private
session. Keep the asynchronous test enabled.

At `905ae34` both Ubuntu runs passed the paced addon (8/8), queued plain
keyboard (4/4) and queued synchronous addon (8/8). The queued asynchronous
addon failed the first replacement in each run. The normal field stayed
focused. Times below are monotonic microseconds within each scratch log.

| Run | Observed order | Start of actual field |
| --- | --- | --- |
| [Branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50014694549/job/154172764617) | All six original letters arrived by 731218272. Preedit reached six at 731219331, cleared at 731219452 and GTK replayed Backspace at 731219519. | `@example.org` |
| [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/50014703534/job/154172797808) | The original @ arrived at 692696658. GTK replayed Backspace at 692698259 after a six-character preedit. The field grew from zero to six before preedit cleared. | `mañanaexample.org` |
| [Branch at 1a67ed3](https://github.com/peteVo/schnellerTyp-e/actions/runs/50016662466/job/154179415612) | The original @ arrived at 1616576119. Preedit reached seven at 1616578810 and cleared at 1616578861. GTK replayed Backspace at 1616578932. | `example.org` |

The PR at `1a67ed3` also lost the full `manana@` prefix. The paced addon,
queued keyboard and queued synchronous addon passed in both runs.

On the [5398853 branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/50311108869/job/155189311665),
preedit reached six, cleared and restarted at length one. GTK replayed
Backspace 123 µs after that restart. The result began with `@example.org`.
The [PR job](https://github.com/peteVo/schnellerTyp-e/actions/runs/50311118319/job/155189345589)
received all seven original presses too. Preedit reached one before Ctrl+A
replay and seven before Backspace replay. The result began with `mexample.org`.

These traces reproduce prefix loss without establishing the exact event
order on the original tag. In the [GTK 3 frontend](https://github.com/fcitx/fcitx5-gtk/blob/5.1.8/gtk3/fcitximcontext.cpp#L1187-L1201)
a reset can commit preedit. [Explicit forwarding](https://github.com/fcitx/fcitx5-gtk/blob/5.1.8/gtk3/fcitximcontext.cpp#L1299-L1305)
also queues a GTK event. The addon has no reliable signal that the editor
acted on Ctrl+A or Backspace. Swallowing the keys would break ordinary
selection and deletion. Include both synthetic field traces when reporting
the issue upstream. No report has been submitted.

At `5cdcee1`, both hosted runs passed all eight jobs. Ubuntu recorded
424/424 across four desktop clients, both independent GTK passes at 103/103,
37 live and five disconnected settings checks and both rapid password
comparisons at 15/15. All three 5 ms GTK comparisons passed 24/24 and all
three queued runs passed 8/8. The earlier async failure remains a release blocker.
[PR run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49871284617) · [Branch run](https://github.com/peteVo/schnellerTyp-e/actions/runs/49871263131)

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

A fresh comparison at `905ae34` used the same R00 harness and three paired
runs of all eleven profiles. All output checksums matched. The candidate's
highest median p95/p99 was 7.6/10.0 µs in the hidden experiment. The four
legacy medians did not increase. With the same isolated 100 ms launch probe
in private source snapshots the median rose from 187 to 205 ms. Peak working
set rose from 45,512 to 54,584 KiB (+19.9%). Each 2.5-second idle sample
measured zero CPU ticks. The later `1a67ed3` native rule validation change
did not touch the core or benchmark. The table above retains the earlier
measurements. Raw results stay in `build/retro-evidence/windows-typing-benchmark-905ae34.csv`
and `build/retro-evidence/windows-app-benchmark-905ae34.csv`.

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

Automatic selection uses offline word frequencies and short-lived
language and grammar cues. No general language-detection accuracy percentage has been
measured. The samples above do not establish compatibility with every editor,
browser, keyboard layout, elevated window, game or remote desktop client.
Common English words are protected in a fresh or English context; strong
German homographs such as `fuss`/`weiss` can still convert at a fresh start.
A pinned CC0 spelling list checks sharp-S candidates independently of folded
frequencies; the list is incomplete and is not a universal spellchecker.
Ambiguous words can still require context, Escape before Space or a personal
literal entry. Native adapters support saved built-in modes. A saved custom
JSON profile passes input through literally unless an applicable supported
per-application rule takes precedence.

## Disposable Debian desktop from ead0d6e

GCC 14.2 Release Werror, Qt 6.8.2, libuiohook 1.2.2 (23acecf).
Use a dummy private X server with hardware input disabled, private HOME,
XDG paths and D-Bus. The pinned hook library built with Xt needs a display
even at shutdown with capture off. Without DISPLAY its destructor reported
missing display information and the duplicate child failed to exit cleanly.
No global hook or system tray was started.

- App CTest 25/25. Run the app with --no-hook --no-tray --smoke-test
  and a fresh output path, QT_QPA_PLATFORM=offscreen and QT_QUICK_BACKEND=software.
  Light and dark 411 each, large text 434, System colors 413, first launch
  11 and simulated capture status 18. Additional QT_SCALE_FACTOR values
  1.25, 1.5 and 2 each passed 411. Early runs sampled stale geometry,
  including an 820-wide screenshot with a clipped right edge. Capture now
  requires frameSwapped. The original layout assertions remain intact.
- Verified isolated duplicate handoff, quit and close, invalid profile
  recovery, failed atomic save and keyboard retry preserving unrelated
  options, detached tray checkmarks and pause, focus scrolling and palette
  contrast. Native settings tests 66/66. Reviewed sample screenshots from
  204 Qt Quick captures including 640×560, 820×740, 920×720 and 1024×768.
- Native CTest 21/21. Private live settings 44/44, unavailable 7/7.
  Reviewed compact Widgets screenshots including long application IDs.
  The Linux legacy desktop defers overrides to Fcitx. Windows effective
  focus, physical tray, display scaling and screen reader use remain unverified.
  See docs/GTK-DISPATCH.md for both corrected disconnect runs.
