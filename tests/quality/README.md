# Automatic typing corpora

These UTF-8 TSV files contain original synthetic typing exercises. Each row
gives the category, typed text and expected result. The runner sends real
core key events through the native composition session and commits using Space.
For recovery cases it presses Escape before Space.

Positive rows require an exact conversion in context. Literal, ambiguous,
disabled and recovery rows require the original text. Stable pairwise modes
must reach 95% positive exact match, 99% literal preservation and complete
preservation in the other three categories.

Development rows are for iterating on language policy. The M07/M08
`held-out-{fr,es}.tsv` and the M10 `final-{de,fr,es}.tsv` were authored
independently of the selector. Their inputs and expectations stayed fixed
during regression fixes. The development log records first evaluations and
reruns. The European corpus is a combined-profile regression set. The
all-five corpus reports the explicit experimental profile's scores.

## Retro Workstation expansion

`retro-*.tsv` records synthetic exercises authored independently of engine
output. Positive pairs include original prose, a second short quoted context
for some target words, and limited uppercase cases. Counts are scenarios,
with some shared vocabulary. The common literal set exercises ordinary English,
technical tokens, URLs and paths, and preaccented or decomposed Unicode.
Ambiguity, disabled profiles and current-word Escape are separate categories.
The European set draws from the same new mixed-language prose, so its counts
are reported separately and do not increase the pairwise sample size.

These are the freeze hashes taken before the first expanded-corpus run on UTF-8
files with LF newlines.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `retro-de.tsv` | 151 | 162 | 50 | 32 | 32 | `54b3129efb46e98ff6ecc80ca85725c820ed59be0b4d07515268d46dda293104` |
| `retro-fr.tsv` | 152 | 162 | 50 | 32 | 32 | `213276f5e6e40ed26b28af67c2722df04e1b93943568505faa2ffb35f1d8fe95` |
| `retro-es.tsv` | 157 | 162 | 50 | 32 | 32 | `a6acd2342481b16f0bbfa372e2d1b88080bb92c891eb9c875ca11639dcded1cc` |
| `retro-european.tsv` | 105 | 162 | 54 | 20 | 8 | `4dfa207007841beef7582e5aa146d28dc412e90c1a1c37aae9a21f8aa58d28b3` |

## Independent 0.7.0 evaluation

`holdout-070-*.tsv` adds newly authored synthetic prose and technical
literals. The input of a positive case omits selected diacritics or uses
German digraphs. Other accents in the same sentence can remain as typed.
The pairwise sets include English lead-ins, proper names and punctuation.
The European set places two non-English passages in the same field with
English in between. It reuses pairwise passages and is scored separately.
The literal scenario set is shared, with 12 decomposed variants of NFC
samples. Disabled-language cases use text from the other new pairwise sets
or raw Vietnamese Telex sequences. Recovery tests use individual words
drawn from the new passages. No complete input duplicates the historical
TSV inputs. Counts are scenario counts.

The UTF-8 files use LF newlines for the following pre-evaluation SHA-256
values. Their expected outputs were frozen before running the engine.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `holdout-070-de.tsv` | 160 | 176 | 55 | 32 | 32 | `182e2784adbacbcacb2f085fa23bd5dc57ace4c7bf8b71e5d10a00b8340504d1` |
| `holdout-070-fr.tsv` | 160 | 176 | 55 | 32 | 32 | `8e02e113ec2107ea010f817c735831d9a6e7ad4b2b7ba3df6ecb66337c290a77` |
| `holdout-070-es.tsv` | 158 | 176 | 55 | 32 | 32 | `ac32a1dc5e8873666a9ed97d46a1974efd1a74dee6cbd4d96f1723a49e0a93df` |
| `holdout-070-european.tsv` | 108 | 176 | 91 | 32 | 33 | `06990f97a06ef9245860b15910885576359674871918425700179b6d7f665ffa` |

## December 19 independent evaluation

The new `round4-*.tsv` sets were written before the next policy changes,
without querying the engine. They exercise short everyday sentences,
English lead-ins, names, uppercase, elision, ambiguity and technical text.
Positive cases omit all target accents, including multiple words in some
sentences. German uses digraphs. One wrong word fails the entire case.
No complete input matches a previous corpus or repeats within its file.
Counts are scenarios. The same words can appear in different passages.

The 170 shared literals include ten NFD variants. Pairwise disabled rows
come from the other languages. European cases combine two passages from
different languages, reuse ambiguity and recovery exercises and include
Telex as a disabled language. Report each profile separately. Do not pool
the results, tune against misses or replace earlier evaluation sets.

Pre-evaluation SHA-256 values use UTF-8 with LF newlines.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `round4-de.tsv` | 160 | 170 | 50 | 32 | 32 | `c5559c42f50c83abeb0e8f9019eae033c9571c5f82d6da03122526617f87e631` |
| `round4-es.tsv` | 160 | 170 | 50 | 32 | 32 | `1e0788de80a25be683e4c3bfe932e857af65936ff43916e69e8df353a4699eda` |
| `round4-european.tsv` | 150 | 170 | 75 | 32 | 36 | `e38d53d2062073eb64e5aa93451773f0aa84e47b31e2738a2cf2cd5020e8b734` |
| `round4-fr.tsv` | 160 | 170 | 50 | 32 | 32 | `152bc9c5755bdbe8b9f262d4fc667c1d5da32cf01b9842ae79f91f31bd98238e` |

## Related word forms and language changes

The four `transfer-*.tsv` files are a supplementary blind check for
further rounds. They focus on short natural phrases including noun and
verb competition, German digraphs, technical literals and abrupt changes
of language. All 272 scenarios were authored without consulting engine
outputs for these inputs. No full input repeats an earlier TSV or another
row in its own file. The European profile reuses pairwise material, as do
the shared literals and disabled-language examples. Count each file
separately. These smaller sets supplement both full independent evaluations.
All thresholds still apply, including on the smaller categories.

Run `python tools/verify-automatic-quality.py PATH_TO_RUNNER` with the
built `schnellertype_automatic_quality_tests` executable. It checks the
LF-normalized SHA-256 values and counts for all six groups before
starting, reports all profiles and fails if any threshold is missed.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `transfer-de.tsv` | 28 | 12 | 12 | 8 | 8 | `a5d90860b6fffc4a582ba966e6c925f9374e993ee8919e4e5861d069d8180cee` |
| `transfer-es.tsv` | 28 | 12 | 12 | 8 | 8 | `6465c5ce2524440c180db270563275411c2c15bd9575b8ecdebf2ca3f013244c` |
| `transfer-european.tsv` | 28 | 12 | 12 | 8 | 8 | `c0d8f8530cd102395ae3015eb94053dba6d0da4d4b3f007234ee681f0c39c166` |
| `transfer-fr.tsv` | 28 | 12 | 12 | 8 | 8 | `1d2eb33b4ef5ec305d19cba3eb56eb28314fe4239a788baeffd3d1665146334c` |

## Offline word context experiment

The experiment uses the [Universal Dependencies](https://universaldependencies.org/)
r2.15 partitions below. Follow the links for the individual contributors,
licences and original files. No sentences, trained weights or word lists
are distributed here. Place private copies under an ignored build directory.
For each prefix use the suffixes `train.conllu`, `dev.conllu` and
`test.conllu`. For example, copy `fr_gsd-ud-train.conllu` to
`build/ud/fr-train.conllu`. Preserve the source bytes.

| Pinned source | Source prefix | Local prefix |
| --- | --- | --- |
| [French GSD](https://github.com/UniversalDependencies/UD_French-GSD/tree/39e617bd61923fc66839946766f896928433228e) | `fr_gsd-ud-` | `fr-` |
| [Spanish GSD](https://github.com/UniversalDependencies/UD_Spanish-GSD/tree/de16cd88598b302a9a5dab502e10d667458072f7) | `es_gsd-ud-` | `es-` |
| [German GSD](https://github.com/UniversalDependencies/UD_German-GSD/tree/d47d56779e81203ec7a9e3460c7f5afa9f711269) | `de_gsd-ud-` | `de-` |
| [English EWT](https://github.com/UniversalDependencies/UD_English-EWT/tree/4dc8e10cf32352e11ab2c46e024b19853b91546e) | `en_ewt-ud-` | `en-` |

Run `python tools/compare-word-context.py PATH_TO_RUNNER build/ud dev`,
then use `test` only after freezing the policy. The runner is the same
native quality executable used above. The comparison verifies the
[hashes](../../tools/word-context.sha256) for each file before reading
examples. It trains from the training partition only. Published texts
may overlap the sources of the existing frequency tables.

Use `--after-apostrophe` separately to test the word after one contraction
or elision. The ordinary comparison drops the preceding token when it
contains an apostrophe. This diagnostic instead accepts two alphabetic
parts joined by one straight or curly apostrophe, immediately followed
by an alphabetic word in the same sentence. It folds accents and keeps
case and the original apostrophe. It reports native results for
French/English and European only, counting just the following word.
The same word occurrences can be in the ordinary comparison. Do not
add the counts together or treat them as new independent passages.

Each sample is a whitespace-delimited alphabetic word, in lower, title
or upper case, with at most one preceding word. Skip mixed case and reset
context at excluded tokens. German uses digraphs. Other languages use
accent folding. Both words are typed from scratch. Score the final word.
Count each occurrence, including repetitions. For a disabled language
the target is always the typed form. The source language is used to
construct targets only. It is never a feature of the prediction.

The native executable compares complete inputs in a temporary directory.
The script verifies the two category totals and the diagnostic for each
miss before extracting the last word. These diagnostic inputs omit three
required categories and therefore must exit 1. This measurement is
separate from the strict passage tests and cannot satisfy them.

Read the first two counts as conversion opportunities and literal words.
Each subsequent pair counts exact conversions and **unwanted changes**
in this order.

1. The native engine.
2. The most frequent spelling after the preceding token if it accounts
   for at least 95% of observations and appears at least twice.
3. The same rule with a single-word fallback requiring five occurrences
   and the same share. Both models defer to the engine without support.
4. Only restore lower-case raw words of four or more letters left untouched
   by the engine. Require agreement with the third model, one spelling
   across all four training sources, at least five observations and absence
   from the existing 30,000-word English table.

The models use the enabled languages only. The fourth model also checks
the remaining languages for contrary spellings. All three are experiments
with no effect on user input, settings, runtime files or deployment.

### Grammatical context and language switches

Run `python tools/compare-word-context.py PATH_TO_RUNNER build/ud dev --grammar`
with the same pinned partitions. Use `test` only after freezing the policy.
This separate experiment only proposes changes to lowercase words the
native engine left untouched. All tables are built in memory.

* Infer the language from the current spelling and up to three prior
  words. Discount history by 0.65 per step and require a lead of two
  natural log units over every competing language. Abstain on English
  or a disabled language.
* Estimate each prior word's grammatical category from its most frequent
  training tag, including verb form. Require at least two observations.
  Never read evaluation tags. Look up the current spelling after the
  preceding two categories, then just one if the pair lacks five examples.
  Require at least five examples and 98% agreement on one restoration.
* The guarded variant also abstains when any competing language has a
  plain spelling in training or its main frequency table.

For each mode and source the counts show newly exact words, newly
incorrect words and changes between two incorrect spellings. The last
three columns repeat these counts with the guard. Each comparison starts
from the same native replay. It does not feed predictions into later
words. The switch rows attach every unaccented literal in each source
to a three-word prefix from each other source, cycling through prefixes
in file order using the original word index. These are synthetic stress
tests. Keep them separate from the original rows and passage gates.

### Causal tag sequence experiment

Use the same pinned partitions and command as the grammatical comparison,
replacing `--grammar` with `--sequence`. The two options are mutually
exclusive. Keep the runner and split fixed when comparing the outputs.

The sequence variant keeps several possible tags for earlier words.
Count adjacent tag pairs and each tag's surface spellings on training
tokens only. Reset transitions at sentence boundaries and nonalphabetic
or noninteger rows. Use the same verb-form distinctions as in the
earlier experiment. Smooth outgoing transitions with one observation
split according to the overall tag distribution. For each of up to
three preceding raw words, combine those transitions with the likelihood
of that spelling given each tag and normalize. An unknown word clears
the distribution. With no remaining history the model abstains.

For the current word sum the resulting weights by spelling. The
best spelling needs 98% of the weight and at least five observations
with one tag. As before, only propose changes to lowercase words
left literal by the engine. Report the unguarded comparison, the
same competing-language dictionary check, and a third comparison
in the `adjacent_` columns. This last variant additionally requires
the immediately preceding word on its own to favor the proposed
language by at least one natural log unit over all competitors.
The source language and expected answer are used only for scoring.
No training data, inferred tables or user input are saved.

## Disabled-language context

These 80 original synthetic cases supplement the four existing groups.
French and Spanish each have twelve new complete passages in the other
language alongside positive, English, technical, ambiguity and Escape
controls. No complete input repeats a previous scenario. Some vocabulary
overlaps. Freeze before testing the disabled-language veto. These are small
stress sets. Report them separately and retain every previous gate.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `switch-fr.tsv` | 12 | 6 | 6 | 12 | 4 | `a3882fcbf1274308712e5c775fda22f2218e04b1f17de1cafd93e4a3ef92e63d` |
| `switch-es.tsv` | 12 | 6 | 6 | 12 | 4 | `e9f346c62cd2eee4bcc1de656f2300f344dd401ef814c1b0e3b77388cdf57a02` |

## German noun spelling and European language switches

These two supplementary sets have 80 new synthetic inputs, including
a higher share of ambiguity checks. Freeze before testing additional
German spelling evidence and European selection. They do not replace
any pairwise or combined evaluation. No complete input repeats a previous
scenario. Report separately because there is shared vocabulary.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `switch-de.tsv` | 12 | 6 | 12 | 6 | 4 | `54b9364b69c2cbb262f37a350929c9f32cd22a2bf1b44b3c7fe13a2bbe517261` |
| `switch-european.tsv` | 12 | 6 | 12 | 6 | 4 | `efa71885a7931f9776e5e899118e6e84414bf676bfdd45a9e674606eb3ea2abe` |

## Vocabulary coverage

Four supplementary, synthetic sets exercise ordinary and specialized
vocabulary in short sentences, ambiguous words, paths, email, disabled
languages and Escape. Some positive inputs retain existing accents on
surrounding words. Complete inputs do not repeat earlier files. Vocabulary
can overlap. The sets were authored before querying the engine for these
inputs. Score every passage exactly and report separately from the other
five groups.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `vocabulary-fr.tsv` | 20 | 8 | 8 | 6 | 6 | `6b788985d8ff0ac840649e67611bc981e70e78bb1d0bead6b32875fffa1c295e` |
| `vocabulary-es.tsv` | 20 | 8 | 8 | 6 | 6 | `7e383006c85865980f50216f5740c090dbebb587d1182e1b3b63c66460f5a818` |
| `vocabulary-de.tsv` | 20 | 8 | 8 | 6 | 6 | `ea8a3567d7f5d144532051044263c0cb2d94a1d26e40714615bd2b15164c409d` |
| `vocabulary-european.tsv` | 20 | 8 | 8 | 6 | 6 | `9a48c6052976f92a567eea7a97d2be0f9623de23b3bb0299eb1e3515e6041247` |

## Cross-language boundaries

These 140 synthetic passages put additional weight on preserving text in
disabled languages. The European set combines languages and includes
literal Telex input. Whole inputs are distinct after case folding and NFC
normalization. Individual words may overlap. The sets were frozen before
implementing further disabled-language checks. Keep the existing thresholds
and report these small stress tests separately.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `borders-de.tsv` | 12 | 4 | 4 | 12 | 4 | `42ffc2e5949f6b7267400b451b390786b21a9b4d8b05a57839037df33ec614d2` |
| `borders-es.tsv` | 12 | 4 | 4 | 12 | 4 | `00181299e4affb9e7e923809f4676a239514ce9f76dcd10ce34a82f4b112088d` |
| `borders-european.tsv` | 12 | 4 | 4 | 8 | 4 | `5da8aba6a1d9e1090aa73bb53da25a268724c3b1dc5f1df618822b4c5e8dd09a` |
| `borders-fr.tsv` | 12 | 4 | 4 | 12 | 4 | `5fe52e2dbde2b7114ef738be59910966b9057b3d5df27426cf356ef42e6694e5` |

## Verb forms

These four synthetic evaluations cover participles, present and past
forms, competing adjectives, language switches, technical text and Escape.
They were written before implementing the new verb policy. Individual
words and constructions can overlap other groups. Report passages as
exact matches only, including ambiguous readings where both spellings
are possible at the point of commitment.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `verbs-de.tsv` | 10 | 3 | 5 | 3 | 3 | `d0433772dc3db6d2b7616b175e3b2c4d598700702c807743569693802082a5b1` |
| `verbs-es.tsv` | 10 | 3 | 5 | 3 | 3 | `cc84bca89bd5d09348a28e011b901d40fe58d84d585b73fb643140234315dcec` |
| `verbs-european.tsv` | 10 | 3 | 5 | 3 | 3 | `181e285ab200e6fc2628874d75d2b5d14da34d60f0d9fefec437f3466e2a8faa` |
| `verbs-fr.tsv` | 10 | 3 | 5 | 3 | 3 | `af2ab4fae310141581bb3b8fc8a83e697f653528dd9265b5b4ecdf02884ec8fe` |

## Shared words in phrases

These original passages test short words shared by several languages,
especially in disabled-language phrases. They include actual changes of
language, ordinary literal text and current-word Escape. The four files
were frozen before extending the negative evidence used by the engine.
Score them separately. Passing a small group cannot compensate for a
failure on another set.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `phrases-de.tsv` | 6 | 2 | 2 | 4 | 2 | `41d188499acd47d2d33892e115306c12c1bdf87f05f3f575664d878a24d6a25f` |
| `phrases-es.tsv` | 8 | 3 | 3 | 12 | 3 | `d89f391f84f1765c1b1450898f764477df209d17de340487d3243a3f392cf350` |
| `phrases-european.tsv` | 6 | 2 | 2 | 4 | 2 | `85c73e265780e928351b8895ec4850a2478f72342412d92c4a9fc8be614dc13e` |
| `phrases-fr.tsv` | 8 | 3 | 3 | 12 | 3 | `91b9163eef59b1ea0a90794ce34c054a18344cd8b3e25bc2a158dac8a1bb4769` |

## Articles and nouns

The following original passages cover nouns after contracted articles,
language switches and competing plain forms. They were frozen before
implementing the noun experiment. Score each separately with the same
thresholds as the other groups.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `articles-de.tsv` | 4 | 2 | 2 | 2 | 2 | `81dd5ee31ddc51d7bcc4bbac3e43c08ee87fc2feee5f86bf521ef6a998a49a13` |
| `articles-es.tsv` | 10 | 3 | 4 | 4 | 2 | `7d77e53b0d930fc8eb1ea3503a796fb66ccf4484917d9f6da964541f054f4758` |
| `articles-european.tsv` | 6 | 2 | 2 | 2 | 2 | `5b6a736f7cd5c308d5a66a95f8bc89f5e93af4edbd839947eac1f19417f484f1` |
| `articles-fr.tsv` | 10 | 3 | 4 | 4 | 2 | `065d02c2105113356875dc3aa3fb4a49533a2d1834961226222b17beedd2fc3f` |

## German umlauts

The German/English and European profiles have additional
original checks for digraphs, inflections, compounds, international
names, optional Swiss ss spellings and switches. These passages were
frozen before generating any supplemental German entries.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `umlauts-de.tsv` | 12 | 4 | 4 | 4 | 3 | `e58729a0e06820f50bf5700315b227af1e74c952559fb5299a33f9cc50a60c85` |
| `umlauts-european.tsv` | 12 | 4 | 4 | 4 | 3 | `a29d8714eb9ba987ffcd03c1c7a7736ad689432ae496ce0b9c87dbc298638b53` |

## Travel and everyday conversation

These original passages were written after round twenty and frozen
before the first replay. The four profiles have distinct inputs, including
mixed-language directions, everyday sentences, technical literals, plain
spellings, disabled languages and Escape. None of the 104 input strings
occurs in an earlier TSV in this directory. Vocabulary can overlap.
Keep the four reports separate from the earlier evaluations.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `travel-de.tsv` | 12 | 4 | 4 | 4 | 2 | `4a91d58a3aca6635fd02d62c24860e53ed9afd3c0c9abd6d8ab30023f671d087` |
| `travel-es.tsv` | 12 | 4 | 4 | 4 | 2 | `30d4d60f63b5b3f345715c78711ae34f482f6aa9155420d76ea05e81a6aca75e` |
| `travel-european.tsv` | 12 | 4 | 4 | 4 | 2 | `3d7d20f9c6c1830631dd7fec155553243780c0ca6577067e134bd03d9be4b1e1` |
| `travel-fr.tsv` | 12 | 4 | 4 | 4 | 2 | `147f1b4d280ad85fc3738019ec6b7488d435d35407958f210ce8d47a325eeb45` |

## Short words in everyday sentences

These 104 original scenarios were written after round twenty-five.
They include French and Spanish function words with competing meanings,
German digraphs, mixed sentences, technical text, disabled languages
and recovery. No complete input string repeats within the group or
in any earlier TSV here. Vocabulary and constructions can overlap.
The hashes were frozen before the first replay. Keep the four reports
separate and do not use them to select rules.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `short-de.tsv` | 10 | 4 | 6 | 4 | 2 | `24ef588ef7c15d687da25f0c64e3680086ac4b3c20d3a4e50554c7c67d45cfd6` |
| `short-es.tsv` | 10 | 4 | 6 | 4 | 2 | `927b38609b67bf982777e8786116f7bcc776e6eab4a67fa5a27e46c11d0639bd` |
| `short-european.tsv` | 10 | 4 | 6 | 4 | 2 | `7bd84fc38cd079efa62a98df847cce4a52f5d85f6112b0badfed121d43044a56` |
| `short-fr.tsv` | 10 | 4 | 6 | 4 | 2 | `41f6de62dfe01f6bc021824d57825afb409d2ae5e775f0c90ff6cf33e8aac622` |

## Everyday writing after round thirty-two

The four `daily-*.tsv` files contain 1,665 original scenarios frozen after
the first 32 rounds and before their first replay. No full input duplicates
any earlier TSV or another row in its own file. Short sentences cover
home, work, transport, food, public services and the arts. Inputs omit
all target accents and use German digraphs. A single wrong word fails
the whole case. Some words and constructions also occur in older sets.

* Each pairwise file has 150 positive cases. European combines two of
  these passages per case, sometimes with a short English transition.
* The 150 shared literals include English prose, technical tokens and
  ten pairs of composed and decomposed spellings. Ambiguity exercises
  cover valid plain words, competing meanings and names.
* Pairwise disabled cases reuse other languages' inputs. European uses
  synthetic Vietnamese Telex. Recovery checks Escape on the last word.
  Some ambiguity and recovery inputs are shared across profiles.

Report each file separately, including every failure. Keep these four
out of tuning. The 50 earlier reports and thresholds are unchanged.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `daily-de.tsv` | 150 | 150 | 50 | 30 | 30 | `a4998c25d93b11b0f396cfad3aa32a3570f4ac25e14cb3d41713208ca4c7ecec` |
| `daily-es.tsv` | 150 | 150 | 50 | 30 | 30 | `84d4b13b9bb14a88b2a277f21e209fb59d884b7de1e745292eb749dc1ce31205` |
| `daily-european.tsv` | 150 | 150 | 75 | 30 | 30 | `b56d3fa39a7a524e0f9db3cf27ed5a3abd7920a1ed0c1960aca7a31e772bcc49` |
| `daily-fr.tsv` | 150 | 150 | 50 | 30 | 30 | `f4780523ef752c4e8288a060a2c658c77b5fa7d7d8099831044a1fbc522dca1c` |

## Event notices after round forty-six

Freeze these 264 synthetic scenarios before their first replay. They
describe a community event, including ticket sales, rehearsal, a
collection, supplies and accounts. The 24 European positives use
separate mixed-language passages. Every word must be correct.

All four profiles share 20 literal controls including English notices,
technical tokens and a composed and decomposed badge label. The disabled
cases reuse another profile's inputs or Vietnamese Telex. Each recovery
case ends with Escape on the final word. No full input repeats any earlier
TSV or another row within the same file. Similar vocabulary occurs across
sets. Keep these reports separate from the preceding 54 and out of
training and policy selection. The same five strict thresholds apply.

| File | Positive | Literal | Ambiguous | Disabled | Recovery | SHA-256 (UTF-8 LF) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `notices-fr.tsv` | 24 | 20 | 10 | 6 | 6 | `5c9a578af147c3debe6fd88817c1c387a123cded634826348c531e89164bff41` |
| `notices-es.tsv` | 24 | 20 | 10 | 6 | 6 | `8e540448cdcc79dd20216d08de4518894728c097b22d1ef0b1b28dda845dea38` |
| `notices-de.tsv` | 24 | 20 | 10 | 6 | 6 | `b7b71a99f9d2913766f5fa3aee9643090cee7bf05227b47b06f3157ae2c199a4` |
| `notices-european.tsv` | 24 | 20 | 10 | 6 | 6 | `adc87aaf52067cf41c22d33b1cd4b33e118a48761d41b607971ab9fe33daae44` |
