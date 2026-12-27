# Parallel written spelling pilot

Evaluation only. Use the pinned test files locally alongside the [twelve
existing UD files](../tests/quality/README.md#offline-word-context-experiment).
Do not commit source sentences, translated excerpts, derived labels or models.

| Treebank and revision | File | SHA-256 |
| --- | --- | --- |
| [UD French PUD](https://github.com/UniversalDependencies/UD_French-PUD/tree/27e3452da0c5720c7dd9218637e99116f8cce741) | fr_pud-ud-test.conllu | ba05186d6b61fdf13ac08293ced11dcfdd7721cc570150eecc6b681179f14e23 |
| [UD Spanish PUD](https://github.com/UniversalDependencies/UD_Spanish-PUD/tree/60d321d863e5863d3b3ef31766cdcdd0fb4ebddc) | es_pud-ud-test.conllu | 542ab95a9240fb66ade9d3d234fc34dfd0d5b041bdd304f005ce3573d93418c7 |

Both repositories declare [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/)
and ship identical LICENSE.txt bytes. See their READMEs for the contributor
lists, source copyright caveats and terms. Credit the UD PUD teams,
DFKI and translators, Google and UD conversion contributors. This pilot
uses only sentence IDs and written surface text. Both versions share one
1,000-sentence news/Wikipedia source inventory. Report separately and
never treat two translations as independent evidence.

Run from the repository root with Python 3.12 and a matching core build.

```sh
python tools/verify-pud.py build/ud
python tools/verify-pud.py build/ud --runner build/schnellertype_automatic_quality_tests
```

The first command prints source sent_id and zero-based whitespace target
offsets and validates the frozen digest. The second repeats that validation
before native replay. The unit of comparison is a lowercase target of at
least two letters after two consecutive alphabetic lowercase/title words.
Fold accents and ligatures to ASCII and score only the last word. A plain
and accented occurrence of the same folded target must occur in different
sentences. Take one pair per spelling and language, in deterministic hash
order, never reusing a source ID across either language.

Exclude case-insensitive three-word matches anywhere in the twelve pinned
UD partitions or project test fixtures, including generated three-word
suffixes of switch controls. Drop all repeated pilot windows. The filter
does not remove shared vocabulary, shorter phrases, paraphrases or unknown
upstream overlap in wordfreq. This is a small matched sample conditioned
on ambiguity. Published spelling is the label. It provides no evidence
about a user's intent, language switches, Escape or physical delivery.
No policy selection, tuning or release gate changes use these results.

| Source | Eligible windows | Prior overlaps | Further repeated windows | Pairs | Known target keys |
| --- | ---: | ---: | ---: | ---: | ---: |
| French | 10,087 | 2,136 | 144 | 34 | 34 |
| Spanish | 12,138 | 2,717 | 168 | 29 | 29 |

Frozen before scoring at baseline c3cbfe6. Manifest SHA-256
`139794fd47b41ba39fa182232639a097e65855b228868407d83a5bb3ad3d30a4`.

## Unchanged native results after freeze ee04b97

| Source | Profile | Accent exact | Plain preserved |
| --- | --- | ---: | ---: |
| French | auto-fr-en | 12/34 | 33/34 |
| French | auto-european | 12/34 | 33/34 |
| Spanish | auto-es-en | 2/29 | 26/29 |
| Spanish | auto-european | 2/29 | 26/29 |

Equal totals do not establish identical decisions. The previous rejected
candidates were not rerun. No new scorer was trained or selected.
