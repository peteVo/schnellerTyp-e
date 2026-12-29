#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Evaluation only. Read local pinned corpora, print aggregates and opaque IDs."""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path
import re
import runpy

ROOT = Path(__file__).resolve().parents[1]
UD = runpy.run_path(str(ROOT / "tools/compare-word-context.py"))
PIN = {
    "fr": "ba05186d6b61fdf13ac08293ced11dcfdd7721cc570150eecc6b681179f14e23",
    "es": "542ab95a9240fb66ade9d3d234fc34dfd0d5b041bdd304f005ce3573d93418c7",
}
FROZEN = "139794fd47b41ba39fa182232639a097e65855b228868407d83a5bb3ad3d30a4"


def candidates(directory, language):
    data = (directory / f"{language}_pud-ud-test.conllu").read_bytes()
    if sha256(data).hexdigest() != PIN[language]:
        raise ValueError("Unexpected PUD revision")
    ids, rows = [], []
    for block in data.decode().strip().split("\n\n"):
        sid, = re.findall(r"^# sent_id = (\S+)$", block, re.M)
        sentence, = re.findall(r"^# text = (.+)$", block, re.M)
        ids.append(sid)
        words = sentence.split()
        for i in range(2, len(words)):
            span = words[i-2:i+1]
            if not all(w.isalpha() and (w.islower() or w.istitle()) for w in span):
                continue
            raw = UD["fold"](" ".join(span), language)
            if raw.isascii() and span[-1].islower() and len(span[-1]) >= 2:
                rows.append((language, sid, i, raw, span[-1]))
    if len(set(ids)) != 1000 or len(ids) != 1000:
        raise ValueError("Invalid PUD sentence inventory")
    return ids, rows


def overlap(directory, wanted):
    hits, vocabulary = set(), set()

    def scan(text, lang):
        words = re.findall("[a-z]+", UD["fold"](text.lower(), lang))
        vocabulary.update(words)
        for a, b, c in zip(words, words[1:], words[2:]):
            key = f"{a} {b} {c}"
            if key in wanted:
                hits.add(key)

    for split in ("train", "dev", "test"):
        history = {}
        for lang in UD["LANGUAGES"]:
            data = UD["verified_data"](directory, lang, split)
            for line in data.decode().splitlines():
                if line.startswith("# text = "):
                    scan(line[9:], lang)
            if split != "train":
                history[lang] = list(UD["windows"](UD["pairs"](data, lang), 3))
        if history:
            for _, prefix, raw, _ in UD["switch_controls"](history):
                key = (prefix + " " + raw).lower().split(" ", 1)[1]
                if key in wanted:
                    hits.add(key)
    for path in sorted((ROOT / "tests").rglob("*")):
        if path.suffix in {".tsv", ".cpp", ".py", ".hpp"}:
            scan(path.read_text(encoding="utf-8"), "fr")
    hits.update(key for key in wanted if key.startswith("please type "))
    return hits, vocabulary


def select(rows, excluded):
    # Drop every repeated input, including repeats with conflicting labels.
    counts = Counter(row[3].lower() for row in rows)
    groups = defaultdict(lambda: ([], []))
    for row in rows:
        lang, _, _, raw, target = row
        if raw.lower() in excluded or counts[raw.lower()] != 1:
            continue
        last = raw.split()[-1]
        groups[lang, last][int(last != target)].append(row)
    # Hash order avoids systematic preference for the first translation.
    used, selected = set(), []
    for key in sorted(groups, key=lambda x: sha256("/".join(x).encode()).digest()):
        plain, accented = groups[key]
        for p in plain:
            if p[1] in used:
                continue
            a = next((r for r in accented if r[1] not in used and r[1] != p[1]), None)
            if a:
                selected.extend((p, a))
                used.update((p[1], a[1]))
                break
    return sorted(selected)


def freeze(directory):
    fr_ids, fr = candidates(directory, "fr")
    es_ids, es = candidates(directory, "es")
    if fr_ids != es_ids:
        raise ValueError("PUD alignment changed")
    rows = fr + es
    counts = Counter(row[3].lower() for row in rows)
    hits, vocabulary = overlap(directory, set(counts))
    chosen = select(rows, hits)
    for lang, source in (("fr", fr), ("es", es)):
        keys = [row[3].lower() for row in source]
        subset = [row for row in chosen if row[0] == lang]
        words = {row[3].split()[-1] for row in subset}
        print(lang, "windows", len(keys), "prior", sum(k in hits for k in keys),
              "repeat after prior", sum(k not in hits and counts[k] > 1 for k in keys),
              "pairs", len(words), "seen words", len(words & vocabulary))
        print("IDs (zero-based whitespace offsets)", " ".join(f"{r[1]}/{r[2]}" for r in subset))
    digest = sha256("".join(repr(r) + "\n" for r in chosen).encode()).hexdigest()
    print("manifest", digest)
    if digest != FROZEN:
        raise ValueError("Unexpected matched sample")
    return chosen


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--runner", type=Path)
    args = parser.parse_args()
    chosen = freeze(args.directory)
    if args.runner:
        for lang in PIN:
            samples = [(*text.rsplit(" ", 1), target) for l, _, _, text, target in chosen if lang == l]
            for mode in (f"auto-{lang}-en", "auto-european"):
                actual = UD["native"](args.runner.resolve(strict=True), mode, samples)
                scores = Counter()
                for row in samples:
                    scores["plain" if row[1] == row[2] else "accent"] += actual[row] == row[2]
                print(lang, mode, "exact", dict(scores), "per", len(samples)//2)


if __name__ == "__main__":
    main()
