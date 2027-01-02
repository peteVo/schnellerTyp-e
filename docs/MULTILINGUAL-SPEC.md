# Multilingual typing specification

## Scope and stable modes
Individual French and Spanish modes ship first as explicitly selected language engines. They support natural single-language high-confidence accent restoration and deterministic explicit accent entry (no language detection). Automatic here means later mixed-language word-level conversion, not translation, prediction, AI autocomplete or grammar rewriting. All runtime processing is offline.

| ID | Languages | Policy |
| --- | --- | --- |
| fr | French | standalone; conservative French-only restoration and explicit accent entry |
| es | Spanish | standalone; conservative Spanish-only restoration and explicit accent entry |
| vi, de | manual Vietnamese/German | preserve current rules |
| auto | VI, EN, DE | existing Vietnamese-first policy; preserve established German context |
| auto-vi-en | VI, EN | existing Vietnamese-first; no German |
| auto-de-en | DE, EN | conservative German conversion, no Vietnamese |
| auto-fr-en | FR, EN | conservative French accents |
| auto-es-en | ES, EN | conservative Spanish accents |
| auto-european | DE, FR, ES, EN | conservative cross-language arbitration, follow-up |
| auto-multilingual | VI, DE, FR, ES, EN | experimental opt-in; VI-first with established context guard |

Existing auto default and saved IDs, manual and custom rules stay intact. Experimental mode never replaces existing modes.

## Phase 1 interaction
Use ordinary keyboard keys with the current layout. Backtick is the default
compose prefix and tilde is an alternate. After the prefix, type the accent
mnemonic and letter. French uses `g` for grave, leaving the doubled prefix
available for a literal prefix. Spanish uses `~` with the default prefix and
`n` with the alternate prefix to compose ñ. Ligatures and inverted punctuation
have explicit sequences. Invalid and unfinished sequences stay visible.
Escape recovers the original keys during composition. Each language has a
switch for lexical restoration, while explicit compose remains available.
See the [complete key maps](TYPING.md).

| Mode | Raw | Expected |
| --- | --- | --- |
| fr | Bonjour, comment ca va? | Bonjour, comment ça va? |
| fr | Je suis etudiant | Je suis étudiant |
| fr | tres interessant | très intéressant |
| fr | ou | ou (ambiguous in isolation; explicit compose for où) |
| es | Buenos dias | Buenos días |
| es | manana tambien | mañana también |
| es | espanol | español |
| es | si | si (ambiguous in isolation; explicit compose for sí) |
| auto-de-en | Ich moechte coffee | Ich möchte coffee |
| auto-de-en | The gross total caused a fuss. | The gross total caused a fuss. |
| auto-fr-en | Bonjour, comment ca va? | Bonjour, comment ça va? |
| auto-es-en | manana coffee | mañana coffee |
| auto-vi-en | teen queen heens Strasse | tên quên hến Strasse |
| auto | teen queen heens Strasse | tên quên hến Straße |

Examples are acceptance targets, not claims about current builds. Test committed output and live preedit where applicable. French/Spanish dictionary candidates preserve case; explicit diacritics are never stripped. French elision and ligature policy explicit; no automatic curly apostrophe, Spanish inverted punctuation, whitespace or punctuation rewriting. German behavior remains unchanged in old modes. In combined modes, resolve ambiguity conservatively, not by serially applying each transform. English literal words/names should generally win in European modes when evidence weak; Vietnamese priority only when VI enabled.

## Candidate design and data
Generate attested candidates with accent-folded lookup, including exact raw form. Normalize lookup keys separately from output (German ß/ss, French ligatures, Unicode canonical equivalence). Keep finite candidate lists and cap word length; deterministic tie-breaks favor raw. Phase 1 uses only selected-language candidates. Phase 2 uses lexical evidence plus bounded context and transformation penalty, calibrate on independent development/held-out fixtures, and measure abstention separately. Keep existing Vietnamese Telex/VNI and German exceptions. Context ephemeral, reset on focus/ordinary chords; no committed-word rewriting. No network model or user-word logging. Prioritize personal literals and explicit escape/undo; protect technical tokens and sensitive fields. Ctrl+Alt+V only works in profiles enabling VI; Ctrl+Alt+Z and native literal learning work for Automatic profiles. Preserve AltGr and system shortcut behavior.

Use existing pinned wordfreq generator pattern; verify redistribution license/attribution, SHA-256 source digests, deterministic UTF-8 output and per-language limits. Prefer independent generated tables so FR/ES don't churn legacy data. License notices stay alongside data. Use authored/synthetic and appropriately licensed test corpora only. Test all-caps/title/mixed case, punctuation, precomposed/decomposed Unicode, empty/long words, backspace, Escape, undo/force, rapid typing and field boundaries. Report precision/recall/abstention by profile, not a single misleading accuracy number. Safety assertions: no crossing committed text/focus, no unsafe edits, no password transforms in supported native sensitive fields, no unsolicited network. Exact gates in PLANS.md.

## Stable Automatic selection in the 0.7.0 candidate

European Automatic and the three corresponding pairwise profiles retain a
language category and a short-lived grammatical cue. They never revisit
a committed word. In
European mode, a strong French/Spanish tie can preserve an established
language or let both compete on the next word. A common word such as
`plan` can carry established context across a close tie with English
without independently choosing French or Spanish. An existing accented
spelling can supply evidence without changing the displayed text. A reset
discards both categories.

Very short words have a separate cue that expires at a second space,
quotation mark or other boundary. In established French, a lowercase
finite form of être can support `à` over the verb `a`. A French word
ending in `é` after an auxiliary can carry that cue, as in `est arrivé à`.
This needs at least four letters to exclude `été`, which can also mean
summer. In Spanish, a determiner, degree word, negation, form of ser
or preposition such as `sin` can support comparative `más` over the
conjunction `mas`. The shared forms `es`, `son` and `era` require
prior Spanish context and lowercase input. Shared articles alone
are insufficient. Both inferences require lowercase input, a leading
accented dictionary spelling and the usual competition against other
languages. A longer token replaces the provisional preview. Personal
literals, technical tokens and Escape still take priority.

French/English, Spanish/English and German/English can also abstain when
the previous unchanged word strongly favors a disabled language and
the current word also occurs in that language. French/English can preserve
the Spanish phrase `una reflexion` while still composing `une réflexion`.
The disabled language never supplies output. The cue normally expires
at the next word. An attested German adjective form can extend it to
one following capitalized word in the German dictionary. This keeps
`Eine geniale Idee` literal in French/English. A short common French
and Spanish word can carry an unambiguous disabled-language cue one
word further. For instance, Spanish/English keeps `dans la region`
literal. An exact plain dictionary entry can support abstention at
a lower frequency than a spelling needing accents. A short common
German word such as `fast` can also carry a German cue if it competes
with the enabled languages. A stronger competing spelling can still win. Consecutive
shared words cannot extend this general protection again.

One narrower check handles competing accent placements across a
preposition and article. A distinctive word of at least five letters
in the disabled language can precede `de`, `en` or `a` and then `la`
or `un`. Require one space between each pair. For the lowercase word after
that article, the extra check requires a confident, differently
accented spelling in the other language with a score of at least
4.50 Zipf within 0.55 of the enabled score or higher. This can keep
`ciudad de la region` literal in French/English, even if a switch to
French was intended. A sentence boundary or focus reset clears the cue.
No previous text is stored in it.

In the French and Spanish pairwise modes, a less frequent word can
also identify the other language if it has no competing entry in
English, German or the enabled language. Require four or more letters,
no internal capitals and a score of at least 3.75 Zipf. Protect only
a following lowercase word with an unchanged spelling scoring at least
5.00 Zipf and within 0.55 of the proposed conversion or stronger.
This hint cannot propagate through a connector. An abrupt switch can
still need an explicit accent when the next word has both readings.

When German is disabled, compare the unchanged token with both the
literal German dictionary entry and the key formed by folding `ae`,
`oe` and `ue` to umlauts. A strong match can prevent an unwanted
accent on a following German word. It cannot emit German text.

When German is enabled, a common lowercase German word or an article
can support a following capitalized noun after exactly one space.
For rare umlauts the spelling list must attest the base and the
complete set of endings in its group. Reject competing English,
plain German and German compound spellings. A capitalized name
alone does not supply this evidence.

French distinguishes attested present and participle forms after a limited
set of subjects and auxiliaries. A plain verb and its participle can also
be distinguished when the corresponding regular infinitive is attested.
For a four-letter verb after avoir, also require a matching feminine
and plural participle before using this evidence. An English article
alone cannot supply an auxiliary cue.
After a form of être, the additional regular participle check requires
a matching infinitive, feminine and plural. Any accent on the stem must
match across all three forms. An established French phrase followed by
a lowercase auxiliary also allows the future `sera`. In that context,
a plain form up to 0.55 Zipf more frequent can lose if both
agreement forms lead their alternatives by at least 0.20 each.
If the plural competes with the second person present, also allow
a regular stem with independent `-ant` and `-ées` forms and no
English or German collision. Keep the feminine singular lead.
After Spanish `se`, an attested third-person
past in `-ó` can win over a first-person present in `-o` or a competing
noun when supported by the matching `-ar` infinitive and `-aron` plural.
A frequent infinitive and `-ado` participle can also support a less
common past tense if it already outranks the plain spelling and other
accented forms. Both checks are limited to lowercase words in context.
For four letters require adjacent `se`, all three supporting forms
and no competing accent, English or German spelling.

For a following short word, use only adjacent cues separated by one
space. In established French, a finite form of être and a matching
participle ending in `-ée`, `-és` or `-ées` can introduce `à`. Require
the corresponding infinitive and a lead over the English spelling.
In Spanish a determiner and a regular noun can introduce `más` as in
`los libros más nuevos`. The singular and plural must both occur with
matching spelling and stress. Check the article's number and reject
competing English, French and German entries. These rules keep no text
from earlier words. Escape, literal settings and technical tokens still
take precedence.

For French participles such as `construit`, `vendu` or `ouverte`,
verify the infinitive, masculine, feminine and plural forms in the
dictionary. Check number after the finite auxiliary. An adjacent
`il`, `elle`, `ils` or `elles` also supplies a gender check for
these forms. Keep only the category through the auxiliary. After
infinitive `être` or auxiliary + `été`, require the participle to be
absent from the competing dictionaries before extending this cue.

For Spanish, `la` or a possessive can also introduce a noun before
`más`. Require both numbers, including pairs such as `ciudad` and
`ciudades`. Reject a conflicting number or a masculine ending in
`-o` after `la`. With a singular ending in `-a`, an attested
infinitive and plural verb can make the noun reading uncertain.
The possessive alone cannot distinguish every use of `mas`.

In French, a singular present form ending in `-e` can introduce `à`
after `il`, `elle` or `qui`. Require independent evidence for the
infinitive, plural present and participle, and a lead over English.
Allow one intervening `ne` or `se`, including elision, and one
following `pas`. A noun alone cannot license this reading.
In Spanish, `un` needs a following masculine form in `-o` with an
attested plural. A number from two through ten needs a plural with a
matching singular. This includes `meses` and the spelling change in
`veces`. A copula can introduce `más` directly or through `la`.
Also consider `por más` and, in Spanish context, `ser más`.

In established context a matching infinitive and participle or
gerund can also support `à` or `más`. Check the same stem in the
dictionary, retaining its accents. A French form ending in `-ant`
with an attested feminine or plural can be an adjective or noun.
Do not use it for this inference. For adverbs ending in `-ment` or
`-mente` verify the adjective in both numbers. A competing language
entry or an immediately preceding article can veto this extra cue.
Only the following short word can change through these checks.

After a finite form of être in a French phrase, distinguish the
participle of naître from negation. For instance, `il est né` and
`ils sont nés` require different endings. All four participle forms
can support a following `à` when the number agrees with the auxiliary.
Leave `ne` before the verb unchanged.

After `il`, `elle` or relative `qui`, the pronouns `le`, `la` and `se`
can carry present-tense evidence to the next word. After an established
French word the auxiliary `a` can tie the English article. A verified
participle can use the grammatical cue through that tie. Forms of
avoir such as `avaient` and `aurait` also provide evidence. Some elisions
carry the same cues through an internal straight or curly apostrophe.
For example, `j’ai` can support a past participle, `qu'elle` a present
tense and `s'est` a participle with agreement. The prefix and following
form must be compatible. The engine preserves the apostrophe itself.
An independently attested
regular plural can instead support a noun after a French determiner
or the contractions `du`, `au`, `del` and `al`. In European mode
the French reading of `du` can compete with the German pronoun.
Established German context prevents the extra French cue. A capitalized
`Al` or `Del` following English gets no extra Spanish cue.

In European mode, `des` can introduce French plurals or a German
genitive. When the dictionaries tie, consider the French reading for
one adjacent lowercase plural ending in `-tions`, `-sions`, `-ments`,
`-ances` or `-ences`. Require matching accents in singular and plural.
A plain German or Spanish spelling, or evidence of a regular English
past tense, prevents the extra inference. A capitalized `Des` is
eligible only at sentence start. English names remain ambiguous.

In Spanish, sentence-initial `ella`, `usted` or explicit `él` can
support `está`. A relative such as `que` or `donde` needs an intervening
`se`. Keep a bare `esta` available as a demonstrative. A present form
of estar can introduce the location adverbs `aquí`, `ahí`, `allí`
or `allá`. These cues require one space between adjacent words.

Spanish uses determiner, vowel and stress evidence. It checks for competing
ordinary verbs before using early stress as extra evidence. After a
Spanish determiner, a leading singular and a confident plural with
identical stem and stress can together support the noun even when
English has a competing spelling. This includes consonant plurals
in `-es` such as `álbumes`. The same evidence can follow lowercase
`del` or `al` in Spanish context. For a masculine noun in `-ío`
competing with a verb in `-ió`, require an independent accented
plural and a strong lead for the noun after the singular article or
contraction. Names, technical tokens and individual literals retain
their existing protections. A competing
French participle can lose to a noun after an article if the regular
plural independently supports the noun. Selected Spanish possessives
and demonstratives can provide similar evidence. A contextual Spanish
ñ can also use this check. Each plural must clear the ordinary confidence
test and match the proposed singular exactly before its suffix. These cues
cannot distinguish every switch of language, proper name or regional
spelling. For example, French and Spanish can both start with the same
ASCII words `La reunion`. The user must supply the accent when the intent
cannot be established at the word boundary.

French `meme` can stand for a loanword or several accented spellings.
Allow the adverbial phrases `quand même` and `tout de même`. With a matching dictionary
plural, accept feminine agreement after `cette` or after a French
preposition followed by `la`, as in `dans la même salle`. Require
adjacency, French context and a lowercase target. Keep an article
alone and the isolated word ambiguous. For `de la même`, require
French context before `de` because both preceding words are shared.

For a Spanish singular noun in `-ión`, check its plural in `-iones`
before using it as evidence for `más` after `la` or a singular
possessive. A competing language entry blocks this cue unless the
noun already has its written accent. Only infer the subject of
`está` when the determiner begins the sentence. Keep the postposed
demonstrative possible inside longer phrases.

For other singular subjects after sentence-initial `la`, `el` or a
singular possessive, require the noun and its plural to be attested
and rule out competing English, French and German spellings. After
`el`, a consonant plus `-es` supports `está` alone. A recognized
subject can carry this cue through one adjacent lowercase `no`.
A demonstrative with an implied verb can still have the same prefix.

In Spanish, an article or neuter `lo` followed by `que` supports
comparative `más`, even when French and Spanish share both preceding
words in European mode. Keep the relative available for the existing
`que se está` rule and permit a demonstrative after `que` alone.

A French auxiliary can precede one lowercase adverb and a regular
participle, as in `est bien situé`. Require independent infinitive,
feminine and plural evidence. Skip this inference for an English or
German dictionary word. A second separator ends the cue.

Spanish adjective evidence after a modifier or copula requires the
same stressed stem in all four forms ending in `o`, `a`, `os` and
`as`. Each needs a 0.20 Zipf lead over other spellings and a score of
at least 3.00, with a family mean of at least 3.50. This allows a less
frequent plural without inferring an adjective from an isolated verb.

For French prepositions, track a support verb for one space independently
of the direct verb cue. Both `donner à` and `donner lieu à` are possible.
Allow `faire` with `face`, `appel` or `suite` and forms of `avoir` or
`donner` with `lieu`. Require prior French context for `a` or `aura`
before `lieu`. The noun alone cannot supply the cue. Keep the
English phrase `font face` literal without prior French evidence. Spanish
`hace` and `durante` can introduce a comparison of duration with `más`.
The ordinary spelling margin and adjacency rules still apply.

When both `en` and the following `la` remain shared between French and
Spanish, European mode can resolve the next lowercase noun in Spanish.
Require an unambiguous, common singular in `-ión` and an independently
attested plain plural in `-iones`. For example, `en la región` has the
plural `regiones`. Keep the competing French frequency but give only the
Spanish noun the context bonus. The hint ends at an extra separator,
reset or literal word. Established French context takes precedence.
An isolated `en la` can still be French, so Escape remains available.

In European mode a shared article can precede a common literal noun
in one language and a possible
accent in the other. When the evidence is nearly tied, keep the literal.
This can miss an intended accent at the start of a sentence.

For less frequent French and Spanish words the pairwise and European
automatic profiles can consult a separate vocabulary after a matching
language cue. Only lowercase ASCII words of six or more letters qualify.
Each key has just one spelling across the checked source lists. Below
2.25 Zipf, the vocabulary requires at least seven letters. Below
2.00 Zipf, only Spanish words of nine or more letters scoring at
least 1.75 qualify, excluding final accented vowels to avoid confusion
with less frequent present-tense verbs.
Only a specific language cue or a French elision can then remove the
default score for an unknown word. A shared French/Spanish article
alone in European mode is insufficient. Existing spelling choices take
precedence, and the same margin against competing spellings applies.
Unknown names and specialized terms may be missing from the source lists.

An initial capital can indicate a name in a different language.
After a German cue, retain the plain spelling in preference to a French
or Spanish accent when German usage strongly favors it. See the
[frequency criteria](../src/core/auto/data/NOTICE-wordfreq.md#german-context-table).
In German/English or European, a strong French or Spanish cue can
likewise preserve an initial capital followed by a German digraph.
For example, distinguish `Le livre de Raeder` from `Die Räder`.
This is a one-word precaution. An abrupt language switch or an
ambiguous name may still need explicit accents or Escape.

In German/English and European modes, German context can support an
umlaut in a compound with a linking `s` or a word with an adjective or
genitive ending. This requires at least seven input letters, lowercase
or initial capital, and no plain entry in the English or German frequency
tables. The engine checks both parts of a compound separately and reduces
its score again when it also removes an ending to look up the stem.

If these checks find no spelling, an umlaut compound of at least nine
rendered letters can reach the minimum conversion score in German
context. Both components must have at least four letters and separate
entries scoring at least 3.20 Zipf. The same split test on the raw
word vetoes the fallback if any split succeeds. Words containing
`ss` are excluded from this extra check to avoid partial changes.

After established German, a frequent lowercase word of two or three
letters can tie another language. For example, `des` occurs in both
French and German. For one following word only, the German reading
can support a long umlaut spelling. A competing plain entry prevents
the additional context bonus. The cue does not support a change from
ss to sharp S alone and cannot extend itself across another tie.

The same profiles can corroborate an infrequent umlaut in established
German context. The spelling must occur both in wordfreq and in a
separate German spelling list. A competing digraph spelling, an
alternate French or Spanish fold or an English or Vietnamese entry
excludes that key. The supplement has no sharp-S entries. It can only
support a spelling already produced with the current German options.
It cannot establish context by itself. The ordinary winning margin,
literal overrides and protection of technical tokens still apply.

Established German context also allows a lowercase ASCII word to
reach the conversion threshold through a complete [adjective
family](../src/core/auto/data/NOTICE-german-spelling.md). Require
at least seven typed letters and no English or German plain entry
or matching plain compound. Check the stem or one listed ending.
When the configured engine converted two umlauts, one can revert
to a literal pair if the resulting spelling is uniquely supported.
An isolated shared connector cannot enable this rule.

Below 2.50 Zipf a separate whole-noun lookup requires initial
capitalization, at least ten typed letters and German context beyond
a shared connector. Exclude possible plain compound splits. The
independent spelling list must contain a second capitalized form
related by a common noun ending. This is evidence of a possible
inflection. These rarer forms never serve as stems or compound parts.

In German/English and European modes two lowercase `ss` pairs in one
word can require different spellings. If converting both is unsupported,
try undoing each conversion separately. Require exactly one listed
whole spelling and apply the usual capitalization, noun and frequency
checks. For example, `Bundesstraße` keeps its first pair and
`Reißverschluss` keeps its last. This inference only uses conversions
that the configured German engine actually made.

In established German context a long, capitalized noun can reach the
ordinary conversion threshold when its only change is ss to sharp S.
Require a [second capitalized form](../src/core/auto/data/NOTICE-german-spelling.md),
no competing ss spelling for either form in that list and no English
entry for the typed word. This can change intended Swiss spellings.
Use a personal literal or disable sharp S to preserve them.

An unattested sharp S does not
invalidate a separately supported umlaut in the same word. The alternate
spelling also keeps ss when the source attests a competing capitalized
noun and both its -e and -en forms. German rendering respects the
configured digraph exceptions. The engine
retains an attested `ss` spelling when the source list supports its
sharp-S alternative only with different capitalization. Both legacy
Vietnamese-first profiles retain their previous policy. Use Escape before
the word boundary for a literal spelling. Standalone French and Spanish
also offer explicit compose.
