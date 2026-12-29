#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""One offline pre-ranking intervention. No production sources are edited."""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path
import runpy
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
AUDIT = runpy.run_path(str(ROOT / "tools/audit-restoration.py"))
UD = AUDIT["UD"]
PAIR = {"fr": "auto-fr-en", "es": "auto-es-en"}
EURO = "auto-european"


def partition(word):
    return "train" if sha256(word.lower().encode()).digest()[0] < 128 else "dev"


def pool(directory, split, tables):
    # Only read typed inputs from the existing project fixtures.
    reserved = {line.split("\t")[1].casefold()
                for path in (ROOT / "tests/quality").glob("*.tsv")
                for line in path.read_text(encoding="utf-8").splitlines()
                if line and not line.startswith("#") and "\t" in line}
    plain, positives = defaultdict(set), set()
    for source in UD["LANGUAGES"]:
        samples = UD["verified_samples"](directory, source, split)
        for prefix, raw, target in UD["windows"](samples, 2):
            if not prefix or len(raw) < 2 or not raw.islower() or partition(raw) != split:
                continue
            text = prefix + " " + raw
            if text.casefold() in reserved or raw in prefix.lower().split():
                continue
            if raw == target:
                plain[raw].add(text)
            elif source in PAIR and target in dict(tables[source, ""].get(raw, (0, ()))[1]):
                positives.add((source, raw, text, target))
    return sorted(row for row in positives if plain[row[1]]), plain, reserved


def build(work, archive, change=""):
    """Use the real session, observing generation before any ranking veto."""
    source = (ROOT / "src/core/auto/AutoRuleEngine.cpp").read_text(encoding="utf-8")
    stage = "    const Evidence* strongestRaw"
    marker = "            if (accents.confident() || accents.contextOnly"
    if source.count(stage) != 1 or source.count(marker) != 1:
        raise ValueError("Review instrumentation against this version of the chooser")
    source = source.replace(stage, """
    if (final && word == observedWord) {
        filtered = observedFrench ? fr.conversion.text.empty() : es.conversion.text.empty();
    }
""" + stage)
    if change:
        source = source.replace(marker, "            if (" + change + " || accents.confident() || accents.contextOnly")
    executable = work / ("candidate" if change else "reference")
    cpp = executable.with_suffix(".cpp")
    cpp.write_text("""#include <string>
static std::u32string observedWord;
static bool observedFrench, filtered;
""" + source + r"""
#define main unused_quality_main
#include "tests/automatic_quality_tests.cpp"
#undef main
int main() {
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    std::string mode, lang, escape, raw, text;
    while (std::getline(std::cin, mode, '\t') && std::getline(std::cin, lang, '\t') &&
           std::getline(std::cin, escape, '\t') && std::getline(std::cin, raw, '\t') &&
           std::getline(std::cin, text)) {
        st::CompositionSession session(registry.create(mode));
        observedWord = st::unicode::fromUtf8(raw);
        observedFrench = lang == "fr";
        filtered = false;
        auto result = type(session, text, escape == "1");
        if (result.empty() || result.back() != U' ') return 2;
        result.pop_back();
        std::cout << filtered << '\t' << st::unicode::toUtf8(result) << '\n';
    }
}
""", encoding="utf-8")
    subprocess.run(["c++", "-std=c++20", "-Isrc", "-I.", cpp, archive, "-o", executable],
                   cwd=ROOT, check=True)
    return executable


def replay(executable, rows):
    data = "".join("\t".join(row) + "\n" for row in rows)
    reply = subprocess.run([executable], input=data, capture_output=True, encoding="utf-8",
                           timeout=120, check=True)
    outputs = [line.split("\t") for line in reply.stdout.splitlines()]
    if len(outputs) != len(rows) or any(len(row) != 2 for row in outputs):
        raise ValueError("Incomplete contrast replay")
    return outputs


def cases(reference, inputs):
    positives, plain, reserved = inputs
    probes = [(mode, lang, "0", raw, text) for lang, raw, text, _ in positives
              for mode in (PAIR[lang], EURO)]
    selected = set()
    for row, (filtered, result) in zip(probes, replay(reference, probes), strict=True):
        if filtered == "1" and result.split()[-1] == row[3]:
            selected.add((row[0], row[4]))
    labels = defaultdict(set)
    for lang, raw, text, target in positives:
        for mode in (PAIR[lang], EURO):
            labels[mode, text].add(target)
        labels[PAIR["es" if lang == "fr" else "fr"], text].add(raw)
    rows = {}

    def add(lang, raw, mode, text, category, expected):
        escape = "1" if category == "escape" else "0"
        identity = mode, text.casefold(), escape
        if text.casefold() in reserved:
            raise ValueError("Overlap with an existing input")
        if identity in rows:
            old = rows[identity]
            if old[-1] != expected or category == "conflict":
                rows[identity] = (*old[:5], "conflict", raw)
            return
        rows[identity] = (mode, lang, escape, raw, text, category, expected)

    for lang, raw, text, target in positives:
        other = "es" if lang == "fr" else "fr"
        for mode in (PAIR[lang], EURO):
            if (mode, text) not in selected:
                continue
            conflict = len(labels[mode, text]) > 1 or text in plain[raw]
            add(lang, raw, mode, text, "conflict" if conflict else "positive", raw if conflict else target)
            add(lang, raw, mode, text, "escape", raw)
            add(lang, raw, mode, text + ".txt", "technical", raw + ".txt")
            add(lang, raw, mode, "please type " + raw, "switch", raw)
            for literal in sorted(plain[raw]):
                add(lang, raw, mode, literal, "conflict" if labels[mode, literal] - {raw} else "plain", raw)
            add(lang, raw, PAIR[other], text, "disabled", raw)
    return sorted(rows.values())


def digest(rows):
    return sha256("".join("\t".join(row) + "\n" for row in rows).encode()).hexdigest()


FROZEN = {
    "train": "03a8745d3f3c1d4d0bd98273a6b99b3ce285cd87b3342b81e51549a9227762aa",
    "dev": "53537b6dabcfb05020c9247d60d7f962debaf635fa57989f5bc1811ecd383020",
}

# One intervention only. Preserve the original conversion score and all
# downstream vetoes. Never mark a form grammatical to obtain a bonus.
GATE = """(profile_.policy == AutoPolicy::European && context_ == entry.language
                && !prefix && word == spelling && word.size() >= 2 && !en.literal
                && !accents.runnerUp && accents.accentScore > accents.rawScore
                && !accent::lookup(dialect == accent::Language::French
                    ? accent::Language::Spanish : accent::Language::French, word).rawScore)"""


def validate(groups):
    seen, words = set(), set()
    for split, rows in groups.items():
        keys = {(mode, escape, text.casefold()) for mode, _, escape, _, text, _, _ in rows}
        targets = {row[3] for row in rows}
        if len(keys) != len(rows) or seen & keys or words & targets:
            raise ValueError("Duplicate case or leaked target spelling")
        if not rows or any(partition(raw) != split for raw in targets) or digest(rows) != FROZEN[split]:
            raise ValueError("Changed contrast partition")
        seen.update(keys)
        words.update(targets)


def compare(rows, before, after):
    totals = defaultdict(Counter)
    for row, (_, old), (_, new) in zip(rows, before, after, strict=True):
        mode, _, _, _, _, category, expected = row
        stats = totals[category]
        stats["cases"] += 1
        old_prefix, _, old_word = old.rpartition(" ")
        new_prefix, _, new_word = new.rpartition(" ")
        stats["baseline_misses"] += old_word != expected
        if old_prefix != new_prefix:
            stats["changed_history"] += 1
        if old_word != new_word:
            outcome = "gain" if new_word == expected else "loss" if old_word == expected else "wrong"
            stats[outcome] += 1
            stats[mode + "/" + outcome] += 1
    return totals


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="matching Linux libschnellertype_core.a")
    parser.add_argument("directory", type=Path, help="pinned UD partitions")
    args = parser.parse_args()
    archive = args.archive.resolve(strict=True)
    tables = AUDIT["dictionaries"]()
    with tempfile.TemporaryDirectory() as tmp:
        reference = build(Path(tmp), archive)
        groups = {split: cases(reference, pool(args.directory, split, tables)) for split in FROZEN}
        validate(groups)
        print("eligibility SHA-256", sha256(GATE.encode()).hexdigest(), flush=True)
        candidate = build(Path(tmp), archive, GATE)
        for split, rows in groups.items():
            probes = [row[:5] for row in rows]
            totals = compare(rows, replay(reference, probes), replay(candidate, probes))
            print(split, len(rows), len({r[3] for r in rows}), digest(rows))
            for name in sorted(totals):
                print(name, dict(totals[name]), flush=True)


if __name__ == "__main__":
    main()
