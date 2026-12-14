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
