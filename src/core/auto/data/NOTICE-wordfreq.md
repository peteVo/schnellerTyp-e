wordfreq  
Copyright 2022 Robyn Speer

# Attribution notes

Robyn Speer must be credited as Robyn Speer, which is her maiden name, used on academic work.
Crediting her as Elia Robyn Lake (her married name) will make the credit less effective, as it will
not line up with other work.

Crediting Robyn Speer by a different name than one of the above is a serious violation of the license,
in which case you do not have permission to use, copy, or redistribute wordfreq.

If you use wordfreq in academic work, you must cite it. See "Citing wordfreq" in README.md.

# Included licenses

`wordfreq` is freely redistributable under the Apache license (see
`LICENSE.txt`), and it includes data files that may be
redistributed under a Creative Commons Attribution-ShareAlike 4.0
license (<https://creativecommons.org/licenses/by-sa/4.0/>).

`wordfreq` contains data extracted from Google Books Ngrams
(<http://books.google.com/ngrams>) and Google Books Syntactic Ngrams
(<http://commondatastorage.googleapis.com/books/syntactic-ngrams/index.html>).
The terms of use of this data are:

    Ngram Viewer graphs and data may be freely used for any purpose, although
    acknowledgement of Google Books Ngram Viewer as the source, and inclusion
    of a link to http://books.google.com/ngrams, would be appreciated.

`wordfreq` also contains data derived from the following Creative Commons-licensed
sources:

- The Leeds Internet Corpus, from the University of Leeds Centre for Translation
  Studies (<http://corpus.leeds.ac.uk/list.html>)

- Wikipedia, the free encyclopedia (<http://www.wikipedia.org>)

- ParaCrawl, a multilingual Web crawl (<https://paracrawl.eu>)

It contains data from OPUS OpenSubtitles 2018
(<http://opus.nlpl.eu/OpenSubtitles.php>), whose data originates from the
OpenSubtitles project (<http://www.opensubtitles.org/>) and may be used with
attribution to OpenSubtitles.

It contains data from various SUBTLEX word lists: SUBTLEX-US, SUBTLEX-UK,
SUBTLEX-CH, SUBTLEX-DE, and SUBTLEX-NL, created by Marc Brysbaert et al.
(see citations below) and available at
<http://crr.ugent.be/programs-data/subtitle-frequencies>.

I (Robyn Speer) have obtained permission by e-mail from Marc Brysbaert to
distribute these wordlists in wordfreq, to be used for any purpose, not just
for academic use, under these conditions:

- Wordfreq and code derived from it must credit the SUBTLEX authors.
- It must remain clear that SUBTLEX is freely available data.

These terms are similar to the Creative Commons Attribution-ShareAlike license.

Some additional data was collected by a custom application that watched the
streaming Twitter API, in accordance with Twitter's Developer Agreement &
Policy. This software gives statistics about words that were commonly used on
Twitter; it does not display or republish any Twitter content, and does not
contain any content from after Twitter's sale.

# schnellerTyp-e French and Spanish frequency subsets

`src/core/accent/FrequencyData.inc` adapts the large French and Spanish
wordfreq 3.1.1 lists. The generator retains up to 30,000 ordinary source
spellings per language and up to 12,000 additional accented spellings with a
Zipf score of at least 2.75, or 2.50 for folded keys of seven or more letters.
It lowercases and normalizes them to NFC, filters
them to the supported letters and groups them by ASCII spelling. French `œ`
and `æ` fold to `oe` and `ae`. Each group retains the attested plain spelling
if present in the full frequency list and up to three accented spellings.
Separate context tables retain up to 6,000 more accented forms per language.
After folding, six-letter words require at least 2.25 Zipf. Longer
words require at least 2.00 Zipf, except that Spanish words of nine
or more letters without a final acute accent qualify at 1.75. The generator
excludes all existing keys, alternate local spellings and collisions with
the other full lists. It checks French and Spanish folds, German digraphs
and exact English and Vietnamese spellings. The source hashes for those
three lists are recorded in `src/core/auto/FrequencyData.inc`.
The frequency column contains the wordfreq Zipf score multiplied by 100 and
rounded to the nearest integer. The modified subsets are distributed under
the [CC BY-SA 4.0 license](LICENSE-CC-BY-SA-4.0.txt).

| Language | Source file | SHA-256 |
| --- | --- | --- |
| French | `large_fr.msgpack.gz` | `6f16cd80b9b66c5698ed002becea83ae30d0584c3205f1cf01714ad562c00c8b` |
| Spanish | `large_es.msgpack.gz` | `14f326b4f68d517f9b8b99c1e26ef56a508d2dc8d0ee7a9e6e8732ddab1aa65e` |

Install `wordfreq==3.1.1` into `build/wordfreq-tools` using the same Python
interpreter used to run `python tools/generate-frequency-data.py`. Use
`python tools/generate-frequency-data.py --check` to verify both generated
files byte-for-byte and `python tests/test_generate_frequency_data.py` to run
the synthetic grouping fixtures. The runtime uses the generated files offline.

## German context table

`GermanContext.inc` is a separate adaptation of Robyn Speer's
[wordfreq 3.1.1](https://github.com/rspeer/wordfreq), distributed under
[CC BY-SA 4.0](LICENSE-CC-BY-SA-4.0.txt). It contains infrequent German
umlaut spellings with Zipf scores multiplied by 100 and rounded. The
German source is `large_de.msgpack.gz`, SHA-256
`8ef04d3f4a28fb48d800d25fa80a96d90a5f80c8496c9a453f99f887c6ad3c12`.
The original English, German and Vietnamese data and hashes remain in
`FrequencyData.inc`. French and Spanish source hashes appear above.

The generator retains at most 6,000 forms scoring at least 2.50 Zipf
and having a digraph spelling of 7–32 letters. It excludes primary
German entries, ss and sharp S, competing German forms and collisions
with the four other full lists. The matching spelling must occur in the
[pinned CC0 word list](NOTICE-german-spelling.md), with no competing
spelling there either. Supply that file under
`build/german-spelling-source/words` and use the same wordfreq environment.
Run `python tools/generate-frequency-data.py --german-context --check`
to compare this table byte for byte. Omit `--check` to regenerate it.

A separate whole-noun table has 2,840 entries (cap 3,000) scoring
2.00–2.49 Zipf. The same spelling and collision checks apply, with a
minimum of ten letters in the digraph key. The CC0 list must include
the capitalized spelling and another capitalized form differing by a
common noun ending. The data shares the same wordfreq attribution and
CC BY-SA 4.0 license.

The same file includes 1,333 plain spelling keys derived from the
German, French and Spanish wordfreq lists above. For each primary
French or Spanish accent key of at least four letters, compare the
German frequency of the unaccented form with every corresponding
accented form. Keep keys scoring at least 2.50 Zipf in German and
leading each alternative by at least 1.00. This second table uses
wordfreq alone and has the same CC BY-SA 4.0 license.

