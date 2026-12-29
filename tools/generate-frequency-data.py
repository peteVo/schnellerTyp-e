#!/usr/bin/env python3
"""Generate the checked-in offline frequency tables from wordfreq 3.1.1.

Install build tooling only: python -m pip install --target build/wordfreq-tools wordfreq==3.1.1
Run with Python's module path set to build/wordfreq-tools, or let this script
use that target directory automatically. Pass --check to compare the generated
tables byte-for-byte with the committed files without writing anything.
Use --german-context to build or check the additional German table
separately. It also needs the pinned source for generate-german-spelling.py.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import runpy
import sys
import unicodedata
from collections.abc import Callable, Iterable
from importlib.metadata import version
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "build" / "wordfreq-tools"
VERSION = "3.1.1"
TABLES = (("English", "en", 30_000), ("German", "de", 40_000), ("Vietnamese", "vi", 15_000))
OUTPUT = ROOT / "src" / "core" / "auto" / "FrequencyData.inc"
ACCENT_OUTPUT = ROOT / "src" / "core" / "accent" / "FrequencyData.inc"
GERMAN_CONTEXT_OUTPUT = ROOT / "src" / "core" / "auto" / "data" / "GermanContext.inc"
ACCENT_TABLES = (
    ("French", "fr", 30_000, "6f16cd80b9b66c5698ed002becea83ae30d0584c3205f1cf01714ad562c00c8b"),
    ("Spanish", "es", 30_000, "14f326b4f68d517f9b8b99c1e26ef56a508d2dc8d0ee7a9e6e8732ddab1aa65e"),
)
ACCENT_INVENTORIES = {"fr": "éèêëàâäîïôöùûüÿçœæ", "es": "áéíóúüñ"}
LIGATURES = {"œ": "oe", "æ": "ae"}
ACCENT_FOLDS = {
    lang: str.maketrans({
        letter: LIGATURES.get(letter, unicodedata.normalize("NFD", letter)[0])
        for letter in inventory
    })
    for lang, inventory in ACCENT_INVENTORIES.items()
}
MAX_FOLDED_LENGTH = 32
MAX_ACCENT_CANDIDATES = 3
ACCENT_SUPPLEMENT_CAP = 12_000
ACCENT_SUPPLEMENT_MIN_SCORE = 275
LONG_ACCENT_MIN_SCORE = 250
LONG_ACCENT_MIN_LENGTH = 7
CONTEXT_CAP = 6_000
GERMAN_CONTEXT_CAP = 6_000
GERMAN_NOUN_CAP = 3_000
CONTEXT_FOLDS = {**ACCENT_FOLDS, "de": str.maketrans({"ß": "ss", "ä": "ae", "ö": "oe", "ü": "ue"})}
CONTEXT_SOURCES = {
    "en": "dffae8066b78dce0a6667cf5f58e567054f902674667090a7ac8a8a44628b05c",
    "de": "8ef04d3f4a28fb48d800d25fa80a96d90a5f80c8496c9a453f99f887c6ad3c12",
    "vi": "bde76e2846f38fc8f4ad5112493d524c0c7f5e5545072b4de773d0a83159f15f",
}


def eligible(word: str, lang: str) -> bool:
    word = word.lower()
    if not word.isalpha():
        return False
    if lang == "en":
        return all("a" <= c <= "z" for c in word)
    if lang == "de":
        return all("a" <= c <= "z" or c in "äöüß" for c in word)
    if lang == "vi":
        return all(unicodedata.name(c, "").startswith("LATIN ") for c in word)
    return True


def source_digest(wordfreq, lang: str) -> str:
    data_path = Path(wordfreq.available_languages()[lang])
    return hashlib.sha256(data_path.read_bytes()).hexdigest()


def words_for(wordfreq, lang: str, limit: int) -> list[tuple[str, int]]:
    # Large word lists have far more candidates than the requested filtered caps;
    # Vietnamese has a small list and returns its complete available token set.
    candidates = wordfreq.top_n_list(lang, 250_000)
    frequencies: dict[str, int] = {}
    for candidate in candidates:
        word = candidate.lower()
        if not eligible(word, lang):
            continue
        frequency = math.floor(wordfreq.zipf_frequency(candidate, lang) * 100 + 0.5)
        frequencies[word] = max(frequencies.get(word, 0), frequency)
    ranked = list(frequencies.items())[:limit]
    return sorted(ranked, key=lambda item: item[0].encode("utf-8"))


def accent_entries(lang: str, candidates: Iterable[str], frequency: Callable[[str], int],
                   limit: int, supplement_limit: int = 0) -> list[tuple[str, str, int]]:
    """Group attested spellings by their ASCII lookup key."""
    groups: dict[str, list[tuple[str, int]]] = {}
    selected: set[str] = set()
    for candidate in candidates:
        if len(selected) >= limit + supplement_limit:
            break
        word = unicodedata.normalize("NFC", candidate.lower())
        folded = word.translate(ACCENT_FOLDS[lang])
        if (len(folded) > MAX_FOLDED_LENGTH or not folded.isascii()
                or not folded.isalpha() or word in selected):
            continue
        supplemental = len(selected) >= limit
        if supplemental and word == folded:
            continue
        score = frequency(word)
        if supplemental:
            floor = (LONG_ACCENT_MIN_SCORE if len(folded) >= LONG_ACCENT_MIN_LENGTH
                     else ACCENT_SUPPLEMENT_MIN_SCORE)
            if score < floor:
                continue
        selected.add(word)
        groups.setdefault(folded, []).append((word, score))

    entries = []
    for folded, spellings in sorted(groups.items()):
        # An attested plain form can fall below the table's selection cap.
        # Include its score even then so it can compete with accent candidates.
        raw_frequency = next((score for word, score in spellings if word == folded), None)
        if raw_frequency is None:
            raw_frequency = frequency(folded)
        if raw_frequency > 0:
            entries.append((folded, "", raw_frequency))

        accents = sorted(((word, score) for word, score in spellings if word != folded),
                         key=lambda item: (-item[1], item[0]))
        entries.extend((folded, word, score) for word, score in accents[:MAX_ACCENT_CANDIDATES])
    return entries


def german_noun_family(word: str, nouns: set[str]) -> bool:
    """Require an independently listed noun with a related inflection."""
    return word in nouns and any(
        word + suffix in nouns or (word.endswith(suffix) and word[:-len(suffix)] in nouns)
        for suffix in ("e", "n", "en", "er", "ern", "s", "es"))


def context_entries(lang: str, existing: set[str], lists: dict[str, Iterable[str]],
                    frequency: Callable[[str], int], spellings: Iterable[str] = ()) -> list[tuple[str, str, int]]:
    """Keep only accented keys with a single spelling across the complete source lists."""
    forms: dict[str, str] = {}
    for candidate in lists[lang]:
        word = unicodedata.normalize("NFC", candidate.lower())
        key = word.translate(CONTEXT_FOLDS[lang])
        if (6 <= len(key) <= MAX_FOLDED_LENGTH and key.isascii() and key.isalpha()
                and key not in existing):
            # A second spelling vetoes the key regardless of score or input order.
            if forms.setdefault(key, word) != word:
                forms[key] = ""
    forms = {key: word for key, word in forms.items() if word and word != key}
    nouns: set[str] = set()
    if lang == "de":
        # Require the rendered umlaut spelling in both independent lists.
        # An alternative in either list vetoes the entire digraph key.
        attested = set()
        for spelling in spellings:
            original = unicodedata.normalize("NFC", spelling.strip())
            word = original.lower()
            if original.istitle() and original.isalpha():
                nouns.add(word)
            key = word.translate(CONTEXT_FOLDS["de"])
            if forms.get(key) == word:
                attested.add(word)
            else:
                forms.pop(key, None)
        forms = {key: word for key, word in forms.items()
                 if len(key) >= LONG_ACCENT_MIN_LENGTH and word in attested and word not in existing
                 and "ss" not in key and "ß" not in word}
    for other, candidates in lists.items():
        if other == lang:
            continue
        fold = CONTEXT_FOLDS.get(other)
        for candidate in candidates:
            word = unicodedata.normalize("NFC", candidate.lower())
            forms.pop(word.translate(fold) if fold else word, None)
    cap = GERMAN_CONTEXT_CAP if lang == "de" else CONTEXT_CAP
    ranked = []
    rare_nouns = []
    for key, word in forms.items():
        if lang == "de":
            minimum = LONG_ACCENT_MIN_SCORE
        # A rare past tense in -ó may lack its plain present-tense
        # counterpart in the source list. Keep the higher floor for
        # final stressed vowels even when no alternative was listed.
        elif lang == "es" and len(key) >= 9 and word[-1] not in "áéíóú":
            minimum = 175
        else:
            minimum = 200 if len(key) >= LONG_ACCENT_MIN_LENGTH else 225
        score = frequency(word)
        if score >= minimum:
            ranked.append((key, word, score))
        elif (lang == "de" and len(key) >= 10 and score >= 200
              and german_noun_family(word, nouns)):
            rare_nouns.append((key, word, score))
    ranked.sort(key=lambda item: (-item[2], item[0]))
    rare_nouns.sort(key=lambda item: (-item[2], item[0]))
    return sorted(ranked[:cap] + rare_nouns[:GERMAN_NOUN_CAP])


def primary_accents(wordfreq, lang, cap):
    def frequency(word: str) -> int:
        return math.floor(wordfreq.zipf_frequency(word, lang) * 100 + 0.5)

    return accent_entries(lang, wordfreq.top_n_list(lang, 250_000), frequency,
                          cap, ACCENT_SUPPLEMENT_CAP)


def german_plain_keys(entries: Iterable[tuple[str, str, int]], frequency: Callable[[str], int]) -> list[str]:
    """Keep the raw German spelling only if it leads every accent alternative by one Zipf unit."""
    competitors: dict[str, int] = {}
    for key, spelling, _ in entries:
        if spelling and len(key) >= 4:
            competitors[key] = max(competitors.get(key, 0), frequency(spelling))
    return sorted(key for key, score in competitors.items() if frequency(key) >= max(250, score + 100))


def german_context_table(wordfreq) -> str:
    source = runpy.run_path(str(ROOT / "tools/generate-german-spelling.py"))
    data = source["DEFAULT_SOURCE"].read_bytes()
    if hashlib.sha256(data).hexdigest() != source["SOURCE_SHA256"]:
        raise SystemExit("Unexpected German spelling source SHA-256")
    hashes = {**CONTEXT_SOURCES, **{lang: digest for _, lang, _, digest in ACCENT_TABLES}}
    for lang, expected in hashes.items():
        if source_digest(wordfreq, lang) != expected:
            raise SystemExit(f"Unexpected {lang} source SHA-256, expected {expected}")
    limit = next(cap for _, lang, cap in TABLES if lang == "de")
    existing = {word for word, _ in words_for(wordfreq, "de", limit)}
    lists = {code: wordfreq.iter_wordlist(code) for code in hashes}
    entries = context_entries("de", existing, lists,
                              lambda word: math.floor(wordfreq.zipf_frequency(word, "de") * 100 + 0.5),
                              data.decode("utf-8").splitlines())
    nouns = [row for row in entries if row[2] < LONG_ACCENT_MIN_SCORE]
    entries = [row for row in entries if row[2] >= LONG_ACCENT_MIN_SCORE]
    if not entries or not nouns:
        raise SystemExit("No German context entries")
    lines = [
        "// Generated by tools/generate-frequency-data.py --german-context.",
        "// Robyn Speer, wordfreq 3.1.1, CC BY-SA 4.0. Filtered with enz/german-wordlist (CC0).",
        "// See NOTICE-wordfreq.md and NOTICE-german-spelling.md for source hashes and licenses.",
        f"constexpr std::array<LexiconEntry, {len(entries)}> kGermanContextWords{{{{",
    ]
    for _, word, score in sorted(entries, key=lambda row: row[1].encode("utf-8")):
        lines.append(f'    {{"{word}", {score}}},')
    plain = german_plain_keys(
        (row for _, lang, cap, _ in ACCENT_TABLES for row in primary_accents(wordfreq, lang, cap)),
        lambda word: math.floor(wordfreq.zipf_frequency(word, "de") * 100 + 0.5))
    lines.extend(["}};", "", "// Capitalized words protected from French and Spanish accent changes.",
                  f"constexpr std::array<std::string_view, {len(plain)}> kGermanPlainKeys{{{{"])
    lines.extend(f'    "{key}",' for key in plain)
    lines.extend(["}};", "", "// Whole nouns only. Do not use as stems or compound components.",
                  f"constexpr std::array<LexiconEntry, {len(nouns)}> kGermanContextNouns{{{{"])
    for _, word, score in sorted(nouns, key=lambda row: row[1].encode("utf-8")):
        lines.append(f'    {{"{word}", {score}}},')
    print(f"German: {len(entries)} context-only rows, {len(plain)} protected plain spellings, "
          f"{len(nouns)} inflected nouns")
    return "\n".join(lines + ["}};", ""])


def legacy_tables(wordfreq) -> str:
    lines = [
        "// Generated by tools/generate-frequency-data.py; do not edit by hand.",
        "// Source: rspeer/wordfreq 3.1.1, https://github.com/rspeer/wordfreq.",
        "// Data copyright attribution: Robyn Speer. Data licensed CC BY-SA 4.0.",
        "// These are modified, filtered frequency subsets; see data/NOTICE-wordfreq.md",
        "// and data/LICENSE-CC-BY-SA-4.0.txt for attribution and license terms.",
        "// Frequency is round(Zipf frequency * 100). UTF-8 byte order within each table.",
        "",
    ]

    for name, lang, cap in TABLES:
        entries = words_for(wordfreq, lang, cap)
        digest = source_digest(wordfreq, lang)
        lines.append(f"// {name}: {len(entries)} entries; {lang} source SHA-256 {digest}.")
        lines.append(f"constexpr std::array<LexiconEntry, {len(entries)}> k{name}Words{{{{")
        lines.extend(f"    {{{json.dumps(word, ensure_ascii=False)}, {frequency}}}," for word, frequency in entries)
        lines.extend(("}};", ""))
        print(f"{name}: {len(entries)} words (cap {cap}), source SHA-256 {digest}")

    return "\n".join(lines)


def accent_tables(wordfreq) -> str:
    for lang, expected in CONTEXT_SOURCES.items():
        if source_digest(wordfreq, lang) != expected:
            raise SystemExit(f"Unexpected {lang} source SHA-256, expected {expected}")
    extra = []
    lines = [
        "// Generated by tools/generate-frequency-data.py; do not edit by hand.",
        "// Source: rspeer/wordfreq 3.1.1, https://github.com/rspeer/wordfreq.",
        "// Data copyright attribution: Robyn Speer. Data licensed CC BY-SA 4.0.",
        "// See ../auto/data/NOTICE-wordfreq.md and ../auto/data/LICENSE-CC-BY-SA-4.0.txt.",
        "// Rows group by ASCII fold. An empty spelling denotes the exact plain form.",
        "// Frequency is round(Zipf frequency * 100).",
        "",
    ]
    for name, lang, cap, expected_digest in ACCENT_TABLES:
        digest = source_digest(wordfreq, lang)
        if digest != expected_digest:
            raise SystemExit(f"Unexpected {lang} source SHA-256 {digest}; expected {expected_digest}")

        def frequency(word: str, language: str = lang) -> int:
            return math.floor(wordfreq.zipf_frequency(word, language) * 100 + 0.5)

        entries = primary_accents(wordfreq, lang, cap)
        lists = {code: wordfreq.iter_wordlist(code) for code in (*ACCENT_FOLDS, *CONTEXT_SOURCES)}
        context = context_entries(lang, {key for key, _, _ in entries}, lists, frequency)
        extra.append(f"constexpr std::array<AccentEntry, {len(context)}> k{name}ContextWords{{{{")
        extra.extend(f'    {{"{key}"sv, "{word}"sv, {score}}},' for key, word, score in context)
        extra.extend(("}};", ""))
        print(f"{name}: {len(context)} context-only rows")
        lines.append(f"// {name}: {len(entries)} entries; {lang} source SHA-256 {digest}.")
        lines.append(f"constexpr std::array<AccentEntry, {len(entries)}> k{name}Words{{{{")
        lines.extend(f"    {{{json.dumps(key)}sv, {json.dumps(word, ensure_ascii=False)}sv, {score}}},"
                     for key, word, score in entries)
        lines.extend(("}};", ""))
        print(f"{name}: {len(entries)} rows (cap {cap} source spellings plus "
              f"{ACCENT_SUPPLEMENT_CAP} accented spellings), source SHA-256 {digest}")
    return "\n".join(lines + extra)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Compare generated bytes without writing")
    parser.add_argument("--german-context", action="store_true",
                        help="Generate only the German supplement using the pinned CC0 spelling source")
    args = parser.parse_args()
    if TOOLS.is_dir():
        sys.path.insert(0, str(TOOLS))
    try:
        import wordfreq
    except ImportError as exc:
        raise SystemExit(
            "Install build tooling with: python -m pip install --target "
            "build/wordfreq-tools wordfreq==3.1.1"
        ) from exc

    installed_version = version("wordfreq")
    if installed_version != VERSION:
        raise SystemExit(f"Expected wordfreq=={VERSION}, found wordfreq=={installed_version}")

    mismatch = False
    tables = ([(GERMAN_CONTEXT_OUTPUT, german_context_table(wordfreq))] if args.german_context
              else [(OUTPUT, legacy_tables(wordfreq)), (ACCENT_OUTPUT, accent_tables(wordfreq))])
    for output, rendered in tables:
        data = rendered.encode("utf-8")
        if args.check:
            if not output.is_file() or output.read_bytes() != data:
                print(f"Generated bytes differ from {output.relative_to(ROOT)}", file=sys.stderr)
                mismatch = True
            else:
                print(f"Verified {output.relative_to(ROOT)}")
        elif not output.is_file() or output.read_bytes() != data:
            output.parent.mkdir(parents=True, exist_ok=True)
            output.write_bytes(data)
            print(f"Wrote {output.relative_to(ROOT)}")
    if mismatch:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
