# Verification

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

### Round thirty-five adapter regression

The 54 reports and public three-word test were unchanged at `e5ce5da`,
but [Ubuntu](https://github.com/peteVo/schnellerTyp-e/actions/runs/52490668695/job/162387727014)
and [Arch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52490675115/job/162387751004)
both caught a regression in the Fcitx application override test. In
German/English the new name rule blocked the change from `Strasse` to
`Straße` after a Spanish or French cue. A shared engine test reproduced
the failure without Fcitx. Keep the prior decision when case folding
and expanding sharp S produce the same dictionary key. This preserves
the original adapter assertion and all development replay counts.

### Qt Wayland clear after resume

The [f89c001 Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/53113115908/job/164471260969)
completed 207 checks. The scratch editor exited with status -11 while
clearing the normal field just after Fcitx resumed. The paused word
was already correct. Selection occurred at 248283262 µs. The
compositor acknowledged the second key at 248323302 µs but the
editor never reported a clear. The editor log contains no stack.
This occurred one transition later than the previous two aborts.

The traced Qt Wayland runs now check selection followed by a single
clear after both commands, including in the full matrix. The normal
scratch field logs entry and return for select and erase, without
recording the input. A local offscreen Qt test exercised both commands
and confirmed the second field did not log them. Replaying all eight
Ubuntu artifacts at 06a1ec6, f89c001, 89900f1 and fcc365b confirmed
112/112 pause clears and 111/112 resume clears. The failed resume
was the missing clear above. The cause remains open.

On both Ubuntu runs at each of `5534d5a` and `f26f88c`, check the
interval from the start of each command to the verified clear.
All 56 pause and 56 resume intervals had select entry, full selection,
select return, erase entry, empty text and erase return in order.
Each run also passed 424 desktop checks and 30 ordered dummy-field
transitions. All eight Ubuntu and Arch jobs passed 267 serialized
and 132 batched private GTK checks each. All four Ubuntu jobs still
failed installed GTK delivery. Both runs for each revision passed
seven of eight jobs.

### Comparing Qt Wayland pause and resume

The [first](https://github.com/peteVo/schnellerTyp-e/actions/runs/50633749165/job/156238193494)
and [second](https://github.com/peteVo/schnellerTyp-e/actions/runs/52487694434/job/162377724387)
Qt Wayland aborts followed held-key repeat and preceded a successful
pause check. The second trace ends after the compositor acknowledged
both clear commands. In the dedicated comparison, require the normal
editor to observe one full selection followed by a clear before sending
the next synthetic word. Confirm literal typing while paused and verify
the active profile again after resume. Record only selection and clear
markers and monotonic times for these callbacks.

With the Ubuntu job's private desktop dependencies and probe build, run
both commands in separate sessions. Each run contains six cycles and
18 output checks. Fail at the first error. These are additional to
the original matrix and dummy password transitions.

```sh
python3 tools/verify-linux-desktop.py --build-dir build --clients qt-wayland --qt-pause-repeats 6 --trace-input
python3 tools/verify-linux-desktop.py --build-dir build --clients qt-wayland --qt-pause-repeats 6 --engine keyboard --trace-input
```

The shared repeat check now requires three or more copies of the held
letter followed by exactly one space. All 427 previously successful
archived outputs had this shape. A string of spaces or a split sequence
could pass the previous test. A successful replay cannot explain a
past process abort.

### GTK queued replacement timing

The [Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52618422217/job/162826396740)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52618429935/job/162826422054)
at `ad6c273` passed 424/424 desktop checks each. All 60 separate Qt
transitions were ordered. Installed GTK returned `example.org` and
`@example.org` on the separate queued clear. Unmodified 5.1.8 returned
`example.org` and `mexample.org`. All four private runs passed 207/207.

For `6344475`, `e00552b` and `ad6c273`, compare queued Ctrl+A and
five input characters at 5 ms on both runners. Use the last text
acknowledgement before resuming the editor in `input-trace.json` and
the first four-character edit in `gtk-wayland.log`. Require the
existing exact result and selection order in that interval through
the matching snapshot. Include the two forced dispatch routes in the
private totals. Count attempts that reached the replacement check.
Some installed runs stopped before their second trial.

| Frontend | Ordered exact / attempted | Median ms | 95th percentile ms |
| --- | ---: | ---: | ---: |
| Ubuntu installed | 11/12 | 1.67 | 2.11 |
| Ubuntu unmodified 5.1.8 | 32/33 | 1.71 | 2.25 |
| Ubuntu installed synchronous | 12/12 | 3.98 | 34.21 |
| Ubuntu private serialized | 60/60 | 7.35 | 9.05 |
| Arch installed | 8/10 | 2.08 | 2.46 |
| Arch installed synchronous | 12/12 | 4.77 | 5.24 |
| Arch private serialized | 60/60 | 9.75 | 11.06 |

Only successful trials have timings. Use nearest rank for the percentile.
These small samples measure the time to process the queued burst,
including rescheduling the stopped editor. They cannot establish
per-key latency in daily use. Serialization adds a visible cost in
this comparison and still needs review before deployment.

### Round thirty-six development

Check the number of a French participle after être and the number of
a Spanish noun after a determiner. Use these only for the following
preposition or comparison. See the [typing rules](docs/MULTILINGUAL-SPEC.md).
All results below compare with `ad6c273`.

On the public development replay with three preceding words,
French/English rose from 2,482 to 2,486 of 3,878. European rose from
2,433 to 2,436. Spanish/English rose from 2,137 to 2,146 of 2,909
and European from 2,107 to 2,116. Plain edits and other languages
were unchanged.

Replay lowercase `a` and `mas` with a nonempty prefix from the training
partitions. Among 6,102 French examples, French/English gained 31
and European 25 without losses. Among 6,595 Spanish examples, both
Spanish modes gained 91 and lost three. These include an unaccented
`mas` before an adjective. Count every difference from the original
as a loss even if a comparison reading seems plausible. No changes
on 3,362 English or 14 German examples or with the language disabled.

For a separate switch test, pool the English frequency keys and
unchanged lowercase spellings from the other three development
languages. Follow three French subject and verb combinations with
a potential inflection and `a`, or five Spanish determiners with a
potential noun and `mas`. Count changes to the last word without
assuming a particular language was intended.

| Mode | Switch probes | Initial changes | After agreement and dictionary checks |
| --- | ---: | ---: | ---: |
| French/English | 6,291 | 142 | 26 |
| European, French cues | 6,291 | 132 | 23 |
| Spanish/English | 40,230 | 669 | 9 |
| European, Spanish cues | 40,230 | 608 | 9 |

For example, English `invites` is also a folded spelling of French
`invités`. After `Ils sont` the engine can infer the French reading
and supply the preposition even when an English article was intended.
These switches remain a limitation. No switch result contributes
to the passage accuracy scores.

### Qt pause comparison results

At `fbb7841` the [Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52619839376/job/162831254956)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52619845504/job/162831276530)
each passed 424 desktop checks, 18 pause checks per engine and
15 dummy password transitions per engine in both Qt and Chromium.
In all 24 extra pause cycles the normal field reported selection
then clear between `pause_start` and `pause_clear_verified`. The time
from invoking pause to the clear callback ranged from 23.36 to
24.72 ms including the 20 ms key delay. No abort in those cycles.
The intermittent Qt abort remains unexplained.

On the separate Spanish comparison, installed GTK left `@example.org`
and `manan@example.org`. Unmodified GTK 5.1.8 left `example.org` and
`@example.org`. The Arch PR duplicated the first letter. All four
private comparisons passed 207/207. Keep the installed frontend gate.

### Round thirty-six results

At `6271ee2` the 54 strict files still returned exit 1 with 13 passing.
Round4 Spanish rose to 127/160. Short Spanish and short European
rose to 5/10 and 6/10. No new losses. Relative to `5b782af`, 297 passages became
exact and two regressed. Of 513 misses, 476 were positives, 27 ambiguity
cases and ten disabled-language cases. All literals and recoveries passed.
The public test gained two French words (659/1,016 in French/English,
644 in European) and one Spanish word (581/822 in Spanish/English, 578
in European). No other public changes.

### Round thirty-seven development

An early attempt to protect the disabled language across a preposition
and article broke the existing repeated connector check. Restrict the
extra veto to competing accent placements. Short opening words also
caused two losses on Spanish training text. Require at least five
letters with no internal capitals and direct adjacency at each step.

In the public three-word development replay, unwanted edits to Spanish
in French/English fell from 75 to 67 and edits to French in Spanish/English
from 50 to 48. No other scores changed. On the training partition,
filter to a three-word prefix ending in a supported preposition and
article. The revision prevented 45 edits on 5,326 Spanish examples
and 18 on 2,601 French examples. No changes on twelve German cases.
There were no matching English examples. No losses in this diagnostic.

An abrupt switch can still be missed. Combine five foreign opening words,
three prepositions and two articles per mode with every primary accent
spelling scoring at least 4.00 Zipf, keeping the highest per key.
Results matched the parent on 47,940 French and 36,300 Spanish controls
outside the group with competing accents. In the 570 probes per mode
with different accents, the engine kept 150 more French and 210 more
Spanish inputs plain across five and seven spellings respectively.
These are losses if the writer intended to change languages. Explicit
accents remain available. These constructed probes do not measure the
frequency of such switches in ordinary writing.

### Round thirty-seven results

At `fe6d8be` the three builds passed 13/54 files, exit 1. Compared
with round thirty-six, one disabled-language passage in each of
phrases-fr and phrases-es became exact. No losses. Relative to
`5b782af`, 299 gains and two losses across 8,184 scenarios. The
511 misses comprise 476 positive, 27 ambiguous and eight disabled
cases. All literal and Escape cases passed. On the separate public
test the sole change was a drop from 22 to 20 unwanted edits to
Spanish text in French/English.

### Round thirty-eight development

The ordinary German supplement supports derivation. To avoid expanding
that search, check rarer capitalized nouns only as whole words in German
context. Require an independent spelling list to support both the
capitalized noun and a possible inflection. The original 4,685 context
entries and 1,333 protected keys remain byte-identical.

On the public three-word development replay German/English restored
701/804 instead of 699 and European restored 700 instead of 698.
Unwanted plain changes stayed at eight and nine respectively. No other
changes. On training words containing ae, oe or ue regardless of case,
48 and 45 gains out of 15,693 German examples, with no losses. No
changes on 8,586 French, 16,186 Spanish or 937 English examples.

For a separate coverage check, replay each of the 2,840 generated
spellings as a capitalized digraph form after Die. Both modes restored
2,817, up from 1,984. All 833 changes per mode were exact. Both left
every filename with .pdf and every word after Open unchanged. No
differences from the parent on lowercase input, bare nouns or after
Es war in. These synthetic checks measure table coverage only.

### Round thirty-eight results

At `fd2aa45` the strict exit remained 1 with 13/54 passing and no
changed outcomes. On the separate public test German/English and
European restored 970 and 966 of 1,118 respectively, up three each.
Unwanted changes stayed at seven and eleven. No other counts changed.

Both [push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52624740176)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52624745617)
passed six of eight jobs. Both installed Arch runs duplicated part of
the synthetic Vietnamese replacement. Ubuntu accented the literal
address on push and lost its local part on the PR. Unmodified 5.1.8
also lost text on both. The four private serialized runs passed 207
checks each with sync unset. Each Ubuntu matrix passed 424/424.
Verified selection and clear order in 60 Qt password transitions and
24 pause cycles across the two Ubuntu artifacts.

### Round thirty-nine development

In European mode the French plural article and German genitive
`des` have similar frequencies. Singular and plural agreement alone
changed English verbs after the name Des. A noun suffix reduced this
problem but still changed verbs such as petitions and complements.
Check the corresponding English past tense and exclude competing
Spanish and German spellings. A personal literal has no dictionary
score and cannot supply the article cue.

Replay lowercase words of six or more letters ending in s from the
primary plain tables. In 4,753 English probes after sentence-initial
Des, extra edits fell from 103 to 44. These remain a risk on a switch
to English, though they are also ordinary French plural nouns.
Changes fell from three to zero on 2,108 German and from 22 to zero
on 6,797 Spanish probes. No differences on the same words after
Open des, Die Wahl des, Los des or after Des and extra whitespace.

On training words in lowercase ending in s after des or Des, twelve
gains on 3,036 French examples, no losses. No changes on one Spanish
and eight German examples. No English examples matched. On public
three-word development text European restored 2,438/3,878 French
words, up two. Plain edits stayed at 13. No other scores changed.

### Round thirty-nine results

At `bb2688f` core, MinGW and MSVC returned identical strict results,
13/54 passing, exit 1. No changes from round thirty-eight. On the
separate public test European restored 646/1,016 French words, up
two. Five plain words changed, as before. All other counts held.

Across the 54 files, group by mode and exact input through each
space, including the runner's final space. Skip the final boundary
on recovery rows because Escape changes the key sequence. Compare
the required spelling of the word at each boundary. Nine of 38,644
distinct prefixes require conflicting spellings. Three conflicts
occur in each of French/English and Spanish/English, one in
German/English and two in European. Prioritizing categories with
zero allowed misses forces at least one positive miss each on
transfer-es, transfer-de and transfer-european, consuming the full
allowance in each. The conflicts alone do not rule out the targets.
No text from this audit is used for training or rule selection.

### Round forty development

Compared with bb2688f, extend adjacent grammatical cues before French
`à` and Spanish `más`. Use the public training windows with up to three
preceding words, nonempty history and folded target `a` or `mas`.
On 6,102 French windows, French/English gained 58, European 57, no
losses. On 6,595 Spanish windows each gained 43 and lost three. The
training text contains both spellings following the same two words.
Count all mismatches against the supplied text. No change for disabled
languages, 3,362 English windows or 14 German windows.

Stress the option of switching to literal text immediately after a
plausible phrase. Combine a French subject with lowercase foreign
vocabulary ending in e, then a. Of 12,525 combinations, 72 additional
edits in French/English and 66 in European. Some are also ordinary
French verbs. After a Spanish copula with a short intervening word,
nine additional edits in each of 6,564 combinations. Following a
number or un, requiring masculine agreement after un removed all
three additional edits across 45,049 combinations. These deliberately
ambiguous probes are separate from the quality targets.

On public development text French/English restored 2,490/3,878,
European 2,442, up four each. Spanish/English restored 2,151/2,909,
European 2,121, up five each. Plain edits stayed at 9, 13, 48 and
54 respectively. Other native counts held.

### Round forty results

At `0e59d63` one more Spanish passage in the short-word report was
exact, 6/10. No new failures. All three local builds reported 13/54,
exit 1. Across 8,184 cases, 475 positive, 27 ambiguous and eight
disabled-language misses remain. All literal and recovery cases passed.
On the separate three-word public test, French/English restored
660/1,016, Spanish/English 583/822, European 647 and 580 respectively.
Both French counts gained one, both Spanish counts two. No change
to plain edits, disabled languages or German.

An offline spelling experiment used [these French and Spanish
dictionaries](https://github.com/wooorm/dictionaries/tree/8cfea406b505e4d7df52d5a19bce525df98c54ab/dictionaries)
to check words with exactly two competing forms in the frequency data.
Approximate membership with dictionary roots and one prefix or suffix.
Exclude lowercase and title-case dictionary matches for the plain
form, and competing English, German or other Romance frequency entries.
Require a lowercase word of at least four letters, accent score at
least 300 and at least the raw score. Exclude î and û variants.
Require the preceding word to score at least 375 and lead other
languages by 80. Apply only to unchanged native output.

On training windows this added 93 correct French restorations and
eight unwanted changes per applicable mode. Spanish gained 80 and
lost ten. On development text French gained eleven with no losses,
but ten were ligatures and existing tests protect plain spellings.
Spanish gained four and lost two. Missing a dictionary match cannot
rule out a valid spelling. Rejected before test evaluation. No
external dictionary, derived table or runtime dependency added.

### Round forty-one development

Compare with 0e59d63 on the same training windows as round forty.
The first verb comparison gained 66 French restorations in the
pairwise mode and 63 in European. Both misread a French adjective
as a present participle. Reject even a low-frequency competing
feminine or plural. Add adverbs supported by adjective agreement.

| Training language | Windows | Pairwise gains | European gains | Losses in each |
| --- | ---: | ---: | ---: | ---: |
| French | 6,102 | 106 | 102 | 0 |
| Spanish | 6,595 | 19 | 23 | 1 |

The source uses plain mas after an infinitive in the Spanish mismatch.
No changes on 3,362 English or 14 German examples or when the source
language was disabled. For a switch check, pool English frequency
keys and unchanged lowercase words from the other three development
languages. Keep words of at least five letters with a relevant ending
and test three preceding phrases per language. No additional edits
in 2,028 French and 4,731 Spanish probes per mode.

On three-word public development text, French/English restored
2,501/3,878, European 2,453, up eleven each. Spanish/English restored
2,155/2,909, European 2,125, up four each. Unwanted changes held at
9, 13, 48 and 54 respectively. All other native counts held.

### Round forty-one results

At 87b45dc all 54 strict reports matched round forty byte for byte
on core, MinGW and MSVC. Exit 1, 13/54 passed. Three-word public test
restorations reached 661/1,016 in French/English, 648/1,016 on French
in European and 581/822 on Spanish in European, each up one. No
changes in plain edits or other native counts.

### Round forty-two development

Some German compounds have two typed ss pairs but only one sharp S.
Compare against 87b45dc. On public training windows containing at
least two nonoverlapping ss pairs, German/English and European each
gained 32 of 97 German words without losses. No changes on 54 French,
one Spanish and 29 English windows. On three-word development text,
German/English restored 702/804 and European 701/804, up one each.
Eight and nine unwanted plain edits respectively, unchanged.

As a separate coverage check, take the 336 entries with a literal
pair and one sharp S from the existing independent spelling table.
Capitalize each folded word after Die. Both profiles gained 110
restorations without losses. No change on 208 plain comparisons
using four prefixes and ASCII dictionary keys without a listed
single sharp-S restoration. These generated examples test coverage
only and do not contribute to the independent scores.

### Round forty-two results

At `e430181`, core and both Windows builds matched the preceding
54 strict reports. Exit 1, 13 passed. The independent public replay
with three preceding words restored one more German word per applicable
profile. German/English reached 971/1,118 and European 967/1,118.
Unwanted plain edits stayed at seven and eleven respectively.
All other public counts were unchanged.

### Round forty-three development

Compared with e430181, test French auxiliary agreement and Spanish
verb and location cues. Filter the public training windows to lowercase
ne, nee, nes, nees, esta, aqui, ahi, alli and alla, plus a after any of
those four French forms. Keep up to three preceding words. In each
applicable mode, French gained twelve of 990 words and Spanish seven
of 943 with no losses. Two Spanish gains in European required allowing
a shared French and Spanish context after the relative and clitic.
No changes on the other language in each pairwise profile, two German
and one English example, or 108 synthetic controls per mode combining
the nine spellings with twelve English and German prefixes. No scores
changed on the separate three-word public development replay.

### Round forty-three results

At `13b9cd4` core and both Windows kits returned identical scores and
diagnostics to e430181. The strict gate exited 1, with 13/54 files
passing. Of 510 misses, 475 were positive, 27 ambiguous and eight
disabled-language cases. All literal and recovery rows passed.
Public test counts with three preceding words also stayed unchanged.

### Classifying short words from the preceding pair

Compared with 13b9cd4, try a separate decision tree for French `a`
and Spanish `mas`. Use the same four public training partitions
and lowercase targets with nonempty history. Treat a competing
language as a negative example. Use the preceding two words' case,
length, frequency bands (0.50 Zipf), leads over other languages,
inflection families and grammatical categories. No evaluation tags
or future words. Fit with scikit-learn 1.7.1, Gini criterion,
random state 42 and at least 16 samples per leaf. Only consider
changes when the native result is the original spelling.

At depth eight and 95% training agreement, French/English gained
259 development words but lost 23. It also changed 346 of 3,786
separate switch controls from the [grammar experiment](#grammatical-context-experiment).
Spanish/English gained 51, lost two and changed eight of nine switch
controls. At 99%, French/English gained just one and changed two
switches. Spanish/English gained 39, lost two and changed six switches.
Depths five and twelve also produced switch errors. Rejected before
test evaluation. No learned table or extra dependency ships.

### Round forty-four development

Instead of using the tree, verify the word family and require
[adjacent agreement](docs/MULTILINGUAL-SPEC.md) before the short
word. Compare with 13b9cd4 on the same training windows as round forty.

| Training language | Windows | Pairwise gains | European gains | Losses in each |
|---|---:|---:|---:|---:|
| French | 6,102 | 21 | 19 | 0 |
| Spanish | 6,595 | 41 | 40 | 2 |

Both Spanish differences against the plain spelling occurred after
a plural possessive and noun. Count both as losses. No changes on
3,362 English or 14 German examples or with the language disabled.
On the public three-word development replay French/English restored
2,503/3,878 and European 2,455, up two each. Spanish/English restored
2,158/2,909 and European 2,128, up three each. Plain edits unchanged.

To probe switching, pool English dictionary keys and plain lowercase
development words from the three other languages. Keep words of at
least four letters. For French take endings i, u, s, t or e after
`Il est`, `Elles sont`, `Elle a ete` and `Pour etre`, then type `a`.
For Spanish take endings a, e, o, s, d, l, m, n or r after `La`,
`Su`, `Sus` and `Mi`, then type `mas`. An early version changed
66/54,468 French/English, 60/54,468 European and 6/88,660 Spanish
controls in each applicable profile. With the new checks only
`Il est conduit a` changed in each French-enabled profile. This is
consistent with French but fails if the writer intended an abrupt
switch to English. All Spanish controls matched the parent.

### Round forty-four results

At `ee53481`, round4 French gained one exact positive (118/160,
precision 118/127). No other passage changed. All three builds
reported 13/54 files passing, exit 1. Of 509 misses, 474 were
positive, 27 ambiguous and eight disabled. All literal and recovery
rows passed. Rebuilding `5b782af` and replaying the same 8,184 cases
gave 301 gains and two losses relative to that baseline.

On the three-word public test, French/English restored 662/1,016
with three plain edits and European restored 649 with five. Each
gained one restoration. No other counts changed.

### Round forty-five development

Check long nouns with sharp S after established German context.
Using lowercase forms alone would change 2,793 of 5,355 title-case
dictionary probes after `Die`. Require both capitalized relatives to
be attested and unopposed in the pinned spelling list. Among alphabetic
entries with at least ten letters and no umlaut this reduces the count
to 1,261 changes, each matching the source. No changes without context
or after The, Une or Una. These are coverage probes from the dictionary,
excluded from accuracy estimates.

Compare with ee53481 on three-word training windows containing ss
in the input or its history, ignoring case. German/English gained
25 restorations and European 23 on 16,540 German windows. Each changed
one plain spelling, `Fussballmannschaft`. The source also contains
the same input with the target `Fußballmannschaft` in other contexts.
Count the plain edit as a loss. No changes on 11,414 French, 580
Spanish or 4,717 English examples. The full public development
counts stayed unchanged, including 702/804 and 701/804 German
restorations respectively, with eight and nine plain edits.

### Round forty-five results

At `464046b` all three builds matched the previous 54 reports,
including the 509 misses. The strict gate exited 1, 13/54 files.
The three-word public test gained one German restoration per enabled
profile. German/English reached 972/1,118 with seven plain edits,
European 968 with eleven. All other counts matched round forty-four.

### Round forty-six development

On the three-word training windows containing `ion` in the input or
its history (case insensitive), European mode gained 38 Spanish words
out of 23,011 compared with 464046b. Of those, 31 were `región`, six
were `versión` and one was the following word. No losses. No changes
on 15,726 French, 6,549 English or 5,024 German windows. The separate
public development replay gained four restorations in European mode
on Spanish text, reaching 2,132/2,909 with 54 plain edits. All other
counts matched the parent.

Try each of 282 Spanish dictionary keys ending in ion with an accented
form in -ión scoring at least 4.00 Zipf. The new rule changed four
after `En la`, namely decisión, reflexión, región and versión. No change
after de la, la, Elle en la, Dans la, Die, The, en La, EN LA, En una
or after doubling either space in `En la `. These synthetic probes do
not measure accuracy. All four changes can be unwanted if a user
switches to French or English after the same ambiguous prefix.

### Round forty-six results

At `41eb8b4` one European passage became exact, lifting phrases-european
from 5/6 to 6/6. No new losses. The strict check exited 1 with 14/54
files passing, three of four development and eleven of 50 independent.
Of 508 misses, 473 were positive, 27 ambiguous and eight disabled. All
literal and recovery cases passed. Public test counts stayed unchanged.

### Event notice results after round forty-six

The [four manifests](tests/quality/README.md#event-notices-after-round-forty-six)
were committed at `d480547` before evaluation. The first replay used the
unchanged `41eb8b4` core and Windows builds. Each preserved 20/20
literals, 10/10 ambiguous cases, 6/6 disabled cases and 6/6 recoveries
per profile. Only German passed all thresholds.

| Profile | Exact positives | Exact passages / changed passages |
| --- | ---: | ---: |
| French/English | 15/24 | 15/23 |
| Spanish/English | 19/24 | 19/19 |
| German/English | 24/24 | 24/24 |
| European | 17/24 | 17/22 |

The combined strict check exited 1. Of 58 files, 15 passed (3/4
development, 12/54 independent). The original 54 reports stayed
unchanged. Of 529 misses, 494 were positive, 27 ambiguous and eight
disabled. Against 5b782af on the same 8,448 passages there were
310 gains and two losses. Both Windows kits agreed with core.

### Round forty-seven development

Compare the 41eb8b4 engine with the new grammatical checks. Keep
public three-word training windows containing meme, cette, quand,
el, al or del as a whole word, ignoring case. In the French/English
comparison only the 1,014 windows with meme were needed. Both it
and European gained 17 French words with no losses. On 52,122 Spanish
windows each applicable mode gained 98 words and changed two plain
spellings of rio. Count both as losses. No other changes on the 3,557
French, 39 German and 134 English windows in Spanish/English or European.

The public development split gained one French restoration per applicable
mode, reaching 2,504 and 2,456 of 3,878. Spanish gained seven each,
reaching 2,165 and 2,139 of 2,909. One additional plain edit per
Spanish mode, album after del. Keep this loss in the comparison.

For switching, take Spanish keys having an accented alternative and
an English, German or plain French dictionary entry. Prefix with al,
del, Ask Al, Ask Del, El, Una or Los, or double the space after al or
del. Of 7,254 controls per Spanish mode five changed. These were
río and álbum after lowercase contractions and río after El. They
can be unwanted on a language switch. Names and file extensions have
separate unit checks.

### Round forty-seven results

At `c5a7a63` nine additional passages became exact without losses. Both
switch-es and articles-es passed all thresholds. Strict exit 1, 17/58
files passing, three of four development and 14 of 54 independent.
Of 520 misses, 485 were positive, 27 ambiguous and eight disabled.
All literal and recovery cases passed. Across 8,448 passages the
comparison with 5b782af gained 319 and lost two. Both Windows kits
matched the core reports.

On the separate public test with three preceding words each French
mode gained one restoration and each Spanish mode gained three. Plain
edits did not change. Pairwise French, Spanish and German restored
663/1,016, 586/822 and 972/1,118. European restored 650, 584 and 968.

### Round forty-eight development

Compare c5a7a63 with adjacent support verbs and duration phrases.
Keep public three-word training windows ending in the ASCII key
`a` or `mas`. In 7,724 French windows the first version displaced
an existing direct preposition in European mode. Independent cues
removed that loss. French/English gained 44 and European gained 42
restorations without losses. In 7,095 Spanish windows both applicable
modes gained 12 and lost one literal `mas` after `hace`. No changes
on the 3,572 English and 17 German windows across these three modes.
Public development gained three French restorations per applicable
profile, reaching 2,507 and 2,459 of 3,878 with unchanged plain edits.
Other public development counts stayed unchanged.

### Round forty-eight results

At `f4ba818` all 58 frozen reports matched c5a7a63. Strict exit 1,
17/58 files passed. The three-word public test gained two French
restorations per applicable mode, reaching 665 and 652 of 1,016.
Plain edits stayed at three and five. All other counts were unchanged.

### Round forty-nine development

Compare the f4ba818 engine with French feminine agreement and Spanish
article relatives. Keep public three-word training windows containing
meme, mas or lo as a whole word, ignoring case. On 1,016 French windows
each applicable profile gained 18 restorations without losses. On
7,312 Spanish windows both applicable profiles gained 12 and changed
one plain mas after lo que. Count it as a loss. No other changes.
Only eight English windows qualified and none in German.

On public development text the two French profiles gained three
restorations each (2,510 and 2,462 of 3,878) and Spanish gained one
each (2,166 and 2,140 of 2,909). No additional plain edits.

For synthetic controls use four French and five Spanish phrases
with 14 words and formatting variants across six contexts. Include
case changes, filenames, identifiers, punctuation, double spaces
and switches to English. Of 756 comparisons per mode, only adjacent
lowercase meme and mas changed. Four French, five Spanish and nine
European differences. A switch directly into a lowercase loanword
can still be unwanted.

### Round forty-nine results

At `94d0b70` all 58 frozen reports matched f4ba818. Strict exit 1,
17/58 files passed. Core and both Windows builds agreed. The separate
three-word public test gained one Spanish restoration each in
Spanish/English and European, reaching 587 and 585 of 822. No other
counts changed.

### Round fifty development

Word families alone were unreliable. For example, the plain French
present and the participle can both have substantial support. Compare
94d0b70 with a single adverb between auxiliary and participle and
with adjective agreement after Spanish copulas and modifiers. Keep
three-word training windows whose preceding word folds to one of the
tested modifiers or copulas, or ends in ment. In 4,332 French windows
French/English gained 16 and European gained 15. In 7,690 Spanish
windows Spanish/English gained four and European gained three.
No losses or other changes in those windows or on the 365 English
and 920 German controls.

Intersect each accent dictionary with English or German entries of
at least four letters. For French use keys ending in e after three
auxiliary and adverb pairs. For Spanish use keys ending in o, a, os
or as after five modifier or copula phrases. Initially French/English
changed five German words in each of the three contexts. Checking
the German table even in pairwise mode restored agreement with the
parent on all 1,959 French and 670 Spanish comparisons per applicable
mode. These are switch controls, not additional accuracy samples.

On the public development partitions each applicable profile gained
one French and one Spanish restoration. Pairwise reached 2,511/3,878
and 2,167/2,909. European reached 2,463 and 2,141. No extra plain edits.

### Round fifty results

The `971faca` policy matched all 58 frozen reports from 94d0b70.
Strict exit 1, 17/58 files passed. French/English and European each
gained one restoration in the public test, reaching 666 and 653
of 1,016. No other counts changed.

### Round fifty-one development

The [pinned word list](src/core/auto/data/NOTICE-german-spelling.md)
supports 7,393 German stems with complete adjective endings. In
established German context, check the rendered lowercase spelling
against these families. When two digraphs converted, allow one to
stay literal if the resulting spelling is unique, as in `bäuerlich`.
Keep known English and German inputs, plausible plain compounds,
capitalization, explicit umlauts and personal exceptions out of
this new rule. No estimated word frequencies were added.

Against 971faca the German training replay improved from 14,024
to 14,129 of 15,877 in German/English and 13,991 to 14,096 in
European. No previously correct word was lost. On each replay of
5,668 synthetic controls (family forms ending in ig or lich after
no word, Open, Les or El) the same 4,156 stayed literal. Existing
conversions include valid common German words. These controls
measure changes only.

The separate development split improved from 702 to 706 of 804
and 701 to 705 respectively. Plain edits stayed at eight and
nine of 8,142. Other development counts were unchanged.

### Round fifty-one results

At `06a1ec6` the German and European holdout positives rose to
150/160 and 88/108. German everyday writing reached 146/150.
Three more exact passages, no losses. The strict run still exited
1 with 17/58 files passing. Of 517 misses, 482 were positive, 27
ambiguous and eight disabled. Literal and recovery cases all passed.
On the public test, German/English and European improved by eight
each to 980 and 976 of 1,118 with unchanged plain edits (seven
and eleven of 10,358). All other public counts matched 971faca.

### Round fifty-two development

Compare against 06a1ec6 on public training windows whose final
input is meme, mas or esta ignoring case. Use three preceding
words. French/English and European each gained 27 restorations on
391 French windows. A first pass on 2,301 Spanish windows changed
two plain spellings in both applicable profiles. Limit the subject
inference to sentence start and require an explicit accent on the
noun if its input is shared with another language. The revised
Spanish/English policy gained 13 restorations and European gained
12 with neither loss. No other changes. No English or German
training rows matched this filter.

Separately, test 20 synthetic phrases with each of the three words,
seven formats and five intervening contexts. Only adjacent lowercase
words changed in 2,100 comparisons per mode. French/English changed
four, Spanish/English eight and European twelve. Case changes,
filenames, identifiers, options, extra separators and switches through
English were unchanged. A switch directly to a plain homograph
can still give an unwanted accent.

On the public development split French/English reached 2,513/3,878
and European 2,465/3,878, up two each. No other counts changed.

### Round fifty-two results

At `89900f1`, the 58 frozen reports matched 06a1ec6 byte for byte.
Strict exit 1, 17/58 files passed. Spanish/English and European each
gained one restoration on the public test to reach 588 and 586 of
822. No other counts changed.

### Round fifty-three development

The second-person present and the masculine plural participle can
share a French key sequence. When plural evidence competes, check
the regular present participle and feminine plural in the same family.
Retain the feminine singular lead, existing frequency and context
requirements, and exclude English and German collisions on this path.
For Spanish, allow four-letter past forms immediately after reflexive
se with evidence from the infinitive, participle and third person
plural preterite. An extra separator now ends the reflexive cue.

Compare native output with 89900f1 using three preceding words.
On 236,679 French training words French/English gained 12 and
European 18, with no losses. On 287,534 Spanish words both gained
26 and lost one. The corpus marks that past-tense token Typo=Yes
with CorrectForm matching the new output. It still counts as a loss.
All three modes matched their prior outputs on 189,810 German and
149,271 English training words. On development, French/English and
European gained one each to 2,514 and 2,466 of 3,878. Spanish/English
and European gained one each to 2,168 and 2,142 of 2,909.
No additional plain edits there. A switch to a plain homograph or
an unexpected adjective after the same cues can still be ambiguous.

### Round fifty-three results

At `2f79a53` the strict runner gained four exact positives and lost
none. Core, MinGW and MSVC all reported 17/58, exit 1. Of 513 remaining
misses, 478 were positives, 27 ambiguous and eight disabled language.
All literals and recoveries passed. The separate public test gained
one Spanish restoration each in Spanish/English and European, reaching
589 and 587 of 822, with no other count changes.

Both local Windows candidates passed 29/29 suites, 25 synthetic queue
repeats and 427 isolated checks each on stage and extraction, capture
stopped. All 204 screenshot pairs matched. The ZIPs remain local.

| Kit | x64 PE files | Bytes | SHA-256 |
|---|---:|---:|---|
| MinGW | 78 | 45,587,145 | `eafd14d9d8315773e6e5e340480982e3e1f93e542ae33f6dec6c5cba68001c64` |
| MSVC | 82 | 50,813,314 | `6e2ade0ee3a815592deba3e4639061c55c236afabfcfde023820aae2fc7dea59` |

### Round fifty-four development

Compare against 2f79a53. The [pinned noun families](src/core/auto/data/NOTICE-german-spelling.md)
add 83,781 bytes of source. Require an adjacent common lowercase
German word or article. Without this restriction the first version
changed a surname on the training split. With the restriction, across
189,810 German training words, German/English gained 21 exact words
and European 20. No losses. No changes among 233 French, 226 Spanish
and 13 English training words with a capital initial, at least nine
letters and a potential umlaut digraph. Public development counts
were unchanged.

Separately replay all 11,320 generated spellings after each of
`Die`, `Open`, `Les`, `El` and `Frau Anna`. Each mode changed 5,781
spellings after the German article, all to the listed form. No other
changes. This dictionary coverage check measures neither accuracy
on independent text nor how often the words occur.

### Round fifty-four results

At `1b9d0b6` the 58 frozen reports matched 2f79a53 exactly on all
three builds. Strict exit 1, 17/58. On the separate public test
German/English and European each gained one restoration, reaching
981 and 977 of 1,118 with all other counts unchanged.

The local Windows candidates each passed 29/29 suites, 25 synthetic
queue repeats and 427 isolated checks on stage and again on extraction.
Capture stayed stopped. All 204 screenshot pairs matched.

| Kit | x64 PE files | Bytes | SHA-256 |
|---|---:|---:|---|
| MinGW | 78 | 45,624,051 | `1837c6e143f0ddfdff72591bda398f43f604f71e0714cd4deb20231cba753880` |
| MSVC | 82 | 50,852,726 | `a154b25a483ea6c5e74d93602d5e69db4ac9f92228251009948740b16706a63e` |

### Round fifty-five development

Check forms of avoir and donner before lieu and a location or time.
For Spanish, use independently attested singular and plural forms to
identify a subject at sentence start. Allow one adjacent negation.
Keep the evidence for the copula separate from the comparative after
a masculine consonant stem. An implied verb followed by a demonstrative
can still share the same prefix.

Relative to 1b9d0b6, replay three preceding words on the public
training data. On 236,679 French words, French/English gained four
and European three, without losses. On 287,534 Spanish words, both
applicable modes gained 22 and lost five. All five losses have
Typo=Yes and CorrectForm matching the new output. Count all five as
losses against the original text. Neither pairwise mode changed
the other language. None of these modes changed any of the 189,810
German or 149,271 English words. Development counts stayed the same.

### Round fifty-five results

At `66be734`, 14 additional passages matched exactly and none
regressed relative to 1b9d0b6. All three builds agreed on the
8,448 passages. Strict exit 1, 17/58 files, including 14 of 54
independent files. The 499 misses include 464 positives, 27 ambiguous
and eight disabled-language cases. All literal and recovery rows passed.
Public test counts matched round fifty-four in every mode.

Both Windows kits passed 29/29 suites, 25 synthetic queue repeats,
and 427 checks each on stage and extraction with capture stopped.
All 204 screenshot pairs matched.

| Kit | x64 PE files | Bytes | SHA-256 |
|---|---:|---:|---|
| MinGW | 78 | 45,626,914 | `be7b7bc417d717a21579788c39798846ba8dd88d3c1f43cb9039aadffa70e46a` |
| MSVC | 82 | 50,854,523 | `e9f668883660cb1a66e756f815f907416119b352ec22be0c174cddc28b296c6f` |

### Preferences selectors

At `607317a` both Windows packages passed 29/29 suites, 25 synthetic queue
repeats and 436 checks on stage and extraction with capture stopped. All
204 screenshot pairs matched. The frozen reports matched 66be734 exactly.

| Kit | x64 PE files | Bytes | SHA-256 |
|---|---:|---:|---|
| MinGW | 78 | 45,636,413 | `865c0044b898f87365dfe616025858f4bcefb393a287d8cfe2261908c8e284b5` |
| MSVC | 82 | 50,857,959 | `ed117e75863da078d1c25e6d2c401586b52cf4a49a9fa5235e9ba6f367a2cf4e` |

### Round fifty-six development

For French third-person verbs ending in -vient, -tient and -it,
verify the infinitive and the corresponding plural before considering
a following preposition. For a Spanish conditional after a pronoun
or negated subject, check the infinitive and the plural conditional.
Keep the plain adjective in "una novela seria".

Against 66be734 with three preceding words, French/English gained
44 restorations and European gained 43 on the 236,679 training words,
without losses. Development gains were six and four respectively with
no additional plain edits. Spanish conditional tests improved, with
no change on Spanish training or development. Neither English nor
German training output changed in any of the three profiles.

### Round fifty-six results

At `3adfc46` the public test counts and all 58 frozen scores matched
66be734. One already incorrect output changed and stayed incorrect.
Strict exit 1, 17/58, 499 missed passages.

The Windows builds at `5609158` reproduced the round fifty-six
reports byte for byte. Both passed 29/29 suites, 25 synthetic queue
repeats and 436 isolated checks at staging and extraction with capture
stopped. All 204 screenshot pairs matched.

| Kit | x64 PE files | Bytes | SHA-256 |
|---|---:|---:|---|
| MinGW | 78 | 45,637,601 | `a00b7b04d1c6d726a661fff120996cca92f0461e009a8165907617f96a2b6f56` |
| MSVC | 82 | 50,860,140 | `781ae987c204839ea1c091a60296b7fd2af3d4c6f85fd9b8bccba7d858918de3` |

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

### Causal tag sequence development

Against 89900f1, compare the [causal tag sequence](tests/quality/README.md#causal-tag-sequence-experiment)
with the earlier grammar method. Each row covers 78,964 public
development words and 214,113 separate switch controls. Each cell
reports newly correct words, newly incorrect words and newly
incorrect switch controls, in that order. No changes between two
wrong spellings. Counts are relative to native output in each mode.

| Mode | Earlier grammar with dictionary check | Sequence alone | With dictionary check | Also check preceding language |
|---|---:|---:|---:|---:|
| French/English | 28 / 2 / 4 | 178 / 0 / 86 | 29 / 0 / 1 | 12 / 0 / 0 |
| Spanish/English | 21 / 1 / 0 | 41 / 0 / 18 | 26 / 0 / 0 | 17 / 0 / 0 |
| German/English | 0 / 0 / 0 | 0 / 0 / 1 | 0 / 0 / 0 | 0 / 0 / 0 |
| European | 50 / 2 / 4 | 231 / 0 / 142 | 57 / 0 / 1 | 30 / 0 / 0 |

The adjacent language check eliminated the remaining switch error
on this split. Freeze all three variants before test replay. These
are final-word measurements. No variant runs in the app or changes
the 58 strict evaluations.

### Causal tag sequence results

Locked at `f26f88c`, evaluated against 89900f1. Each mode used 44,944
public test words and 125,964 switch controls. As above, cells show
gains / losses / switch losses. Each variant also changed one wrong
spelling to another in French/English and European.

| Mode | Sequence alone | With dictionary check | Also check preceding language |
|---|---:|---:|---:|
| French/English | 46 / 0 / 75 | 8 / 0 / 0 | 2 / 0 / 0 |
| Spanish/English | 11 / 1 / 10 | 5 / 1 / 0 | 5 / 1 / 0 |
| German/English | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| European | 58 / 1 / 106 | 13 / 1 / 0 | 7 / 1 / 0 |

Keep the model offline. The unguarded sequence lost more European
switches than it gained ordinary words. Even both guards left a
Spanish regression. The smaller gains fail to justify distributing
additional tag tables and maintaining a second state across edits,
focus changes and undo. No corpus or trained parameters ship.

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
The trace showed an extra Tab press with the ignored flag. Although
the [client library](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/fcitx-gclient/fcitxgclient.c#L597-L633)
supports forwarding keys during reply processing, the
[pinned GTK 3 frontend](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L404-L407)
explicitly disables batching. A separate signal can arrive before
the callback verifies the owner of the request.
The [second dispatch path](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L1299-L1306)
still queued that event with GDK. The private comparison now checks
the original context before unpacking replies and dispatches explicitly
forwarded keys while that request is active. The focus run requires
six forwarded Tabs in addition to the existing 24 text checks.
This tests an ordering hypothesis. The installed client remains unchanged.

### Comparing GTK callback delivery

`bash tools/verify-gtk-order.sh build build/fcitx5-gtk-src` retains
the 207 checks with serialized requests and separate signals. It then
runs the same three queued scenarios in fresh private processes using
the same module with batching requested. These add 72 checks. The
editor must report nonempty preedit and commit callbacks while
finishing the active reply in this variant. The unbatched comparison
requires those callbacks outside reply processing and six explicit
forwarded Tab presses. In the batched comparison require six original
Tab presses returned unhandled, each after a nonempty commit from
that same reply. Mixed, duplicate or missing paths fail even when the
final text matches.
The additional markers contain only callback kind and phase.

This checks whether the frontend can defer those callbacks until
after checking request ownership. It does not establish that focus
cannot change during a reply. No installed client, service setting
or unmodified 5.1.8 control uses this switch.

On the [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52724181956/job/163177174303)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52724190015/job/163177199067)
at `0687680`, all 207 separate-signal checks and the 72 batched text
checks passed, but both jobs failed the new transport assertion. The
batched logs showed six normal-field Tab presses and zero forwarded
Tabs. The first assertion assumed the two D-Bus methods handled
unaccepted Tab presses the same way.

In Fcitx 5.1.25 the [ordinary method](https://github.com/fcitx/fcitx5/blob/5.1.25/src/frontend/dbusfrontend/dbusfrontend.cpp#L139-L146)
blocks input context events while processing the key. Pending commits
can trigger [explicit forwarding](https://github.com/fcitx/fcitx5/blob/5.1.25/src/lib/fcitx/instance.cpp#L1770-L1777).
The [batch method](https://github.com/fcitx/fcitx5/blob/5.1.25/src/frontend/dbusfrontend/dbusfrontend.cpp#L558-L577)
collects the events in the frontend and returns them with the handled
flag. A false flag requires GTK to deliver the original event after
processing the batch. Counting only forwarded events cannot verify
this path. Keep the two assertions separate.

Both [Ubuntu branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52724181956/job/163177174306)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52724190015/job/163177199256)
at 0687680 also passed the 207 and 72 private text checks before
failing the original transport assertion. Installed GTK lost six
characters from the address before the @ sign on the branch and
one on the PR. Unmodified 5.1.8 also lost text in both jobs.

At 3374837 the [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52725620689/job/163182055648)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52725629744/job/163182086508)
each passed 207/207 separate-signal and 72/72 batched checks. The
focus comparison recorded six explicit forwarded presses in the
first case and six returns after a commit in the second.

Both Ubuntu jobs at 3374837 and all four Linux jobs at 0e59d63
also verified these counts with sync unset. At 0e59d63 both Ubuntu
jobs passed the 424 checks, 30 Qt focus transitions and twelve pause
cycles each, then lost the entire local part of the address on the
installed client. The Arch branch produced `hômhôm ` on replacement.

### GTK focus during a Tab commit

The private comparison now also ends the queued word with Tab while the
editor moves focus on insertion. Keep the ordinary Tab and space tests
separate. For this combination, require a single three-character edit,
retired preedit and a transfer to the second field. The following
ForwardKey signal must not enter GDK's queue after the first field
lost focus. With batched delivery the original unhandled Tab must stay
cancelled after unpacking the commit. Require one cancellation on the
expected path after the nested focus change, then recheck focus before
any independent input. Run three cycles for each private path in
`tools/verify-gtk-order.sh`. The installed client remains unchanged.

At 8917f26 and 94d0b70 the two Ubuntu and two Arch jobs per revision
each recorded three cancellations after the focus change via signal
and three via reply. Across the two revisions all 48 were in order.
The ordinary Tab trials still produced six forwards and six returned
keys per job. At 94d0b70 both Arch jobs passed. In the installed Ubuntu
[branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/53027723668/job/164196268914)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/53027780208/job/164196451399)
jobs the queued clear instead yielded `@example.org` and `example.org`.
Unmodified private GTK 5.1.8 lost the local part in both jobs too.

### GTK focus returning to the same entry

A validator can give focus back to the original entry during insertion.
The widget identity and its current focus flag then look the same as
before the transfer. With the previous private patch, the detached
request's ForwardKey could enter the fallback queue. A local C++20
simulation using the actual cancellation and forward callbacks and
stubbed GTK delivery counted one stale Tab after return. It counted
zero when a cancelled request kept its slot until completion. This
also prevents a newer request from claiming the old signal.

The `return-tab` comparison in `tools/verify-gtk-order.sh` adds three
cycles per private path. Require one insertion, transfer to the second
entry, return to the first, then cancellation on the expected route.
Check that the refocused entry can still clear. Keep the one-way
transfer and ordinary Tab trials separate. No input is sent to the
second entry in this comparison.

The [Arch push](https://github.com/peteVo/schnellerTyp-e/actions/runs/53112052116/job/164467963925)
and [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/53112056975/job/164467979235)
at 9c80729 each passed three immediate returns on each path. The
installed push retained the selection marker in `replace 12345 hôm `.
The installed PR passed. Both private runs preserved ordinary Tab
and the one-way focus transfer.

### GTK focus before the Tab response

In the private module, cancellation during a commit and cancellation
before the commit are distinct. In the latter case GTK can locally
insert the visible preedit on focus loss. A separate commit signal
can then insert it again even if the request callback never unpacks
its reply. A local C++20 simulation using the actual cancellation and
commit callbacks recorded two insertions with the 9c80729 patch and
one after suppressing stale signals. The revised patch also rejects
nonempty preedit updates from that request. Empty updates still clear
the local preedit.

The private `early-return` trial changes focus immediately after GTK
filters Tab, before returning to the main loop. It requires a complete
preedit first, one local insertion, focus on the second entry, return
to the first and retirement of the Tab. With separate signals, the
stale commit and forwarded Tab must both be accounted for. A batched
reply must remain unopened. Only after verifying the original focus
does the trial clear the field and check the next word.

In the [Arch push](https://github.com/peteVo/schnellerTyp-e/actions/runs/53113115908/job/164471261335)
and [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/53113121942/job/164471279231)
at f89c001, the batch path passed 15/15 per job. Separate signals
arrived **after** retirement in both. The client inserted three
characters locally. Returning focus selected them. After the Tab
reply the commit signal replaced the selection (length 0 then 3)
and GTK forwarded Tab again. Checking the final string alone would
have missed the extra edit. Both tests failed at the ordering check.

The revised private module keeps the cancelled request active
through an [asynchronous D-Bus call](https://docs.gtk.org/gio/method.DBusProxy.call.html)
to `org.freedesktop.DBus.Peer.Ping` on the same proxy. This allows
already pending signals to finish before sending the next key.
Only a cancellation before unpacking a reply takes this extra
round trip. A missing proxy or failed ping fails the private process.
The callback simulation now includes completion before the signals.
It counted two insertions and one forwarded Tab before the change,
then one insertion and no forwarded Tab. This experiment depends
on the pinned client's result object and does not change installed GTK.

At fcc365b the [Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/53114316871/job/164475011355),
[Ubuntu PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/53114320783/job/164475024553),
[Arch push](https://github.com/peteVo/schnellerTyp-e/actions/runs/53114316871/job/164475011504)
and [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/53114320783/job/164475024299)
each passed 267 private serialized and 132 private batched checks.
All 24 early returns passed the order check across both routes.
Previously all four separate-signal trials failed on the first attempt
at both f89c001 and 89900f1. The installed frontend still lost part of
the address on Ubuntu and either duplicated text or left the old
selection in place on Arch. Both runs passed six of eight jobs.

### GTK focus inside insertion

At cbeac27 the addon committed text before clearing preedit. An application may
move focus from its changed signal while the commit is still on the
stack. GTK's [focus-out handler](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L890-L924)
can itself commit preedit. Test this separately from unhandled Tab.

```sh
python3 tools/verify-linux-desktop.py --build-dir build --clients gtk-wayland \
  --gtk-delivery-repeats 3 --gtk-delivery-backlog --gtk-commit-focus \
  --key-delay-ms 5 --trace-input
```

Run separately with `--gtk-sync`. Queue only `hoom `. The private GTK
editor moves focus inside its first nonempty insertion. Require one
four-character edit, confirmed transfer, exact text, empty destination
and empty preedit. Verify focus before independent typing. Return to
the source to verify its contents again. The private module comparisons
include the same scenario. No application setting changes.

At cbeac27 the [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52835162475/job/163554533948)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52835171154/job/163554565287)
each produced `hômhôm ` with both private dispatch paths. In all four
traces the first insertion had length four. A second edit increased
it to seven 117–135 µs later, before preedit cleared and before the
focus call returned. No selection shortcut or Tab was queued in the
burst. Serializing requests alone cannot prevent this duplicate.

Both [Ubuntu branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52835162475/job/163554533892)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52835171154/job/163554565447)
also reproduced the four-to-seven edit before clearing preedit
in all five configurations, including installed synchronous GTK.
The second edit followed the first by 78–152 µs.

GTK 3 [advertises ClientUnfocusCommit](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L1148-L1150).
The [daemon](https://github.com/fcitx/fcitx5/blob/5.1.25/src/lib/fcitx/instance.cpp#L1191-L1208)
leaves the focus-out commit to these clients. Clear their visible
preedit before inserting the final text. Leave normal composition
committable until that point. For server-owned preedit keep commit
before clear. Exercise direct and deferred delivery and a transition
to sensitive input during synchronous clearing. This change does
not order unrelated selection shortcuts already queued in GTK.

At `87b45dc`, the last revision with the old commit order, all
14 nested comparisons again showed four characters followed by seven.
In the other queued tests both installed Ubuntu clients produced
`hhôm ` and lost the last two characters before the @ in the address.

At `3de988b` both [Arch branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52837628429/job/163562865728)
and [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52837635594/job/163562891247)
passed 15/15 nested checks with separate signals and 15/15 with
batched replies. In each of the twelve cycles GTK cleared its preedit
before the single insertion of length four, then moved focus. Both
jobs at e430181 reproduced this sequence. All four jobs passed the
original 207 and 72 private checks and both Tab delivery assertions.

On the [Ubuntu branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52837628429/job/163562865535)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52837635594/job/163562891724)
at 3de988b all five nested comparisons passed. In a separate burst
both installed clients changed the local part of the address to
`mañana`. Preedit reached six characters 280 and 263 µs before
the edit deleting the selection. GTK then inserted six characters
before clearing preedit. A reset in [GTK 3](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L1187-L1201)
can commit visible preedit before the daemon receives the reset.
Unchanged 5.1.8 lost one and six characters respectively.

At e430181 both Ubuntu jobs failed queued address replacement. The
PR also duplicated the beginning of the Vietnamese word. At 13b9cd4
both [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52840202819)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52840209905)
passed six of eight jobs. Arch produced `hhôm ` or `hômhôm ` with
composition before selection. Ubuntu lost two or six characters
before @. The unchanged 5.1.8 control lost one or six.

Across all three revisions, each Ubuntu job passed 424 desktop
checks, 15 Qt focus transitions per engine and six pause replays
per engine. Each Linux job passed the 207 separate-signal and
72 batched private checks. The new trace assertion also checks
that the complete preedit clears before the first insertion and
does not restart. On archived logs it rejected all 28 failed
transfers at cbeac27 and 87b45dc and accepted 42/42 cycles on
each of the three fixed revisions. No wait was added to the burst.

At `2c94362` the strengthened checks passed all 42 hosted cycles.
The [Ubuntu branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/52947260432/job/163927810796)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52947266005/job/163927829232)
both passed 424 desktop checks, 30 ordered Qt transitions and twelve
pause replays each. Both still lost all six letters before @ with
installed asynchronous GTK. Unchanged 5.1.8 lost one or six letters.
All four Linux jobs passed the separate and batched private comparisons.

### Reentrant Fcitx session callbacks

The in-memory adapter test calls the engine again inside a preedit
clear or insertion. It covers a reset followed by new typing, deactivation
while inserting, reactivation during the final commit, and nested input
while the server still owns the original preedit. A deferred callback
may run after the key handler has returned. This test targets the
separate synchronous case.

Before calling the client, retire a departing session and record which
edit is in progress. After a callback, check the Fcitx context lifetime
and edit revision before inserting, clearing, reloading or updating
status. A reset on the same field can invalidate an edit even when
the field still has focus. Never read a retired session to decide
whether the status changed. This does not control GTK's queued keys.

A settings change retires the current session before sending any final
text. A synchronous reset from the field used to cancel both the text
and the creation of a new session. Keep the reload request separate
from the edit revision. A reset still invalidates the edit. Focus loss,
deactivation or a newer activation also supersede the restart.
The native test switches from VNI to Telex inside one field and checks
the first word afterwards, including after a sensitive transition.

At `0186de7` native CTest passed 21/21 on both Ubuntu jobs. Both Arch
package builds passed their native checks. Across `ee53481`, `464046b`
and `0186de7`, all 126 nested transfers passed the preedit order and
exact text assertions. Each Ubuntu job passed 424 desktop checks,
30 ordered Qt transitions and 12 pause replays. Each Linux job passed
207 separate-signal and 72 batched private checks, with six Tabs
delivered by each expected route.

| Revision | Push | PR | Installed queued GTK failure |
| --- | --- | --- | --- |
| ee53481 | [6/8](https://github.com/peteVo/schnellerTyp-e/actions/runs/52948985321) | [7/8](https://github.com/peteVo/schnellerTyp-e/actions/runs/52948992553) | Ubuntu lost three or six address letters. Arch push started composing before selection. |
| 464046b | [7/8](https://github.com/peteVo/schnellerTyp-e/actions/runs/52950372715) | [7/8](https://github.com/peteVo/schnellerTyp-e/actions/runs/52950382526) | Ubuntu retained only `m` before @ or changed the local part to `mañana`. |
| 0186de7 | [6/8](https://github.com/peteVo/schnellerTyp-e/actions/runs/52951314428) | [6/8](https://github.com/peteVo/schnellerTyp-e/actions/runs/52951323783) | Both Ubuntu jobs lost everything through @. Arch retained the selection marker or returned `hôhôm `. |

For the same three revisions compare default-route rapid replacement
after queued Ctrl+A. Use the [previous timing method](#gtk-queued-replacement-timing)
excluding the two forced routes. Require the selection notification,
first preedit and four-character insertion in order between the final
text acknowledgement and the matching snapshot. All 144 were exact.

| Platform | Delivery | Ordered / attempted | Median ms | 95th percentile ms |
| --- | --- | ---: | ---: | ---: |
| Ubuntu | Separate signals | 36/36 | 8.857 | 11.409 |
| Ubuntu | Batched reply | 36/36 | 8.826 | 11.358 |
| Arch | Separate signals | 36/36 | 8.748 | 11.212 |
| Arch | Batched reply | 36/36 | 8.903 | 11.801 |

The two variants have similar timings in this small sample. Both
serialize requests. This comparison does not isolate batching alone
as a fix or measure ordinary desktop typing latency.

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

### GTK source clear before Tab

The [607317a Arch push](https://github.com/peteVo/schnellerTyp-e/actions/runs/53298308522/job/165058136654)
stopped before Tab on the eighth serialized transition. The second
entry still appeared populated. Its last logged key release was at
285088907 µs. The observer matched the word at 285294333 µs. The
compositor acknowledged selection at 285299756 and deletion at
285304945 µs. Neither shortcut appeared in the GTK event handler log.
There was no evidence of a slow snapshot. This trace cannot tell us
whether the commands would eventually have reached GTK.

Publish a settled clear from either visible entry on the next idle
callback. Require full selection, deletion and snapshot publication
in order for the second entry. The existing focus and empty-state
checks still run at the original times. On failure alone, mark the
deadline and keep the editor alive for another 250 ms to record late
delivery. Do not retry or continue typing. The test still fails.

### Repeated GTK dummy fields

Run on the private Sway compositor with the same staged build as the
desktop matrix. Do not direct the test at a running editor.

```sh
python3 tools/verify-linux-desktop.py --build-dir build --clients gtk-wayland --password-repeats 15 --key-delay-ms 5 --trace-input
python3 tools/verify-linux-desktop.py --build-dir build --clients gtk-wayland --password-repeats 15 --key-delay-ms 5 --trace-input --engine keyboard
```

Use the same transition as Qt. Verify the source word, clear the
source, require the correct focused empty field on both sides of
Tab, then verify the exact synthetic literal and the still empty
source. Require redacted press and release records while typing
the dummy string. Key values, hardware codes and modifier masks
must all be zero. GTK can replay events, so the trace checks minimum
counts while the editor checks exact text. In the private module
comparison also require the actual preedit and commit delivery route.
Navigation here follows a clear. The separate queued Tab assertions
still require a pending word and its corresponding delivery route.

At `27642cc` the [branch](https://github.com/peteVo/schnellerTyp-e/actions/runs/53208500522)
and [PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/53208507995)
each passed seven of eight jobs. Replaying all four Linux artifacts
confirmed 180 GTK transitions with redacted input records. Each Ubuntu
job passed 15 with the installed client and addon, 15 with plain Fcitx
and 15 per private route. Each Arch job passed 15 per private route.
The private totals per job were 312 serialized and 177 batched checks.
Both Ubuntu jobs also passed 424 desktop checks, 30 ordered Qt
transitions and 14 clears after each of pause and resume.

The separate installed GTK burst still failed. The branch job
retained only `@example.org` in place of the first address. The
PR job retained `manaexample.org` and also began composing before
selection in the rapid replay. The unchanged upstream comparison
reproduced the ordering failure on both. At fe50a24 and 1b9d0b6
each Ubuntu artifact also confirmed 424 desktop checks and all
28 Qt clears, but installed GTK failed. Arch at 1b9d0b6 also
duplicated part of the word on push.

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
It deliberately aborts the private client on queue overflow. Production
review still needs a backpressure policy, focus transitions under backlog,
other GTK applications, explicit forwarded keys and nested main loops.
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
