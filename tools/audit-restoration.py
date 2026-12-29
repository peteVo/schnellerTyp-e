#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Aggregate offline replay only. No learned data is saved."""
import argparse
from array import array
from collections import Counter, defaultdict
from hashlib import sha256
import math
from pathlib import Path
import random
import re
import runpy
import subprocess
import tempfile
from zlib import crc32

HERE = Path(__file__).resolve().parent
UD = runpy.run_path(str(HERE / "compare-word-context.py"))
VERIFY = runpy.run_path(str(HERE / "verify-automatic-quality.py"))
ROOT = HERE.parent
MODES = {"auto-fr-en": ("fr",), "auto-es-en": ("es",), "auto-european": ("fr", "es")}
SIZE = 65536


def dictionaries():
    """Mirror the first two nonliteral options returned by accent::lookup."""
    data = (ROOT / "src/core/accent/FrequencyData.inc").read_text(encoding="utf-8")
    result = {}
    for lang, name in (("fr", "French"), ("es", "Spanish")):
        for extra in ("", "Context"):
            table = data.split(f"k{name}{extra}Words" + "{{")[1].split("}};")[0]
            rows = defaultdict(dict)
            for key, form, score in re.findall(r'\{"([a-z]+)"sv, "([^"]*)"sv, (\d+)\}', table):
                rows[key][form] = int(score)
            if sum(map(len, rows.values())) != table.count("sv, ") / 2:
                raise ValueError("Unexpected dictionary format")
            result[lang, extra] = {k: (v.get("", 0), [(s, n) for s, n in v.items() if s][:2])
                                   for k, v in rows.items()}
    return result


def features(history, word, form, rank, gap):
    # Share the edit pattern across stems, e.g. final e -> é.
    shape = ",".join(f"{i}{c}" for i, c in enumerate(reversed(form)) if not c.isascii())
    prev, older = history[-1].lower(), history[-2].lower() if len(history) > 1 else "^"
    parts = [f"rank={rank}", f"gap={max(-4, min(4, gap // 50))}", "edit=" + shape,
             "form=" + form, "suffix=" + form[-3:], "prev=" + prev,
             "pair=" + prev + "/" + form, "prevEdit=" + prev + "/" + shape,
             "suffixEdit=" + prev[-2:] + "/" + shape, "older=" + older + "/" + shape,
             "context=" + older + "/" + prev + "/" + shape, "word=" + word]
    return tuple(crc32(part.encode()) % SIZE for part in parts)


def options(table, history, raw):
    if not history or not raw.islower() or len(raw) < 2:
        return []
    plain, forms = table.get(raw, (0, ()))
    return [(form, features(history, raw, form, rank, score - plain))
            for rank, (form, score) in enumerate(forms)]


def train(tables, directory):
    # Pairwise logistic comparisons versus leaving the input unchanged.
    weights = {l: array("f", [0]) * SIZE for l in ("fr", "es")}
    rows = []
    for source in UD["LANGUAGES"]:
        samples = UD["verified_samples"](directory, source, "train")
        for prefix, raw, target in UD["windows"](samples, 2):
            for lang, w in weights.items():
                for form, ids in options(tables[lang, ""], prefix.split(), raw):
                    rows.append((w, ids, int(source == lang and target == form)))
    rng = random.Random(11)
    for step in (0.15, 0.1, 0.05):
        rng.shuffle(rows)
        for w, ids, label in rows:
            score = sum(w[i] for i in ids)
            delta = step * (label - 1 / (1 + math.exp(-score)))
            for i in ids:
                w[i] += delta
    print("train comparisons", len(rows), "weight digest",
          sha256(b"".join(w.tobytes() for w in weights.values())).hexdigest())
    return weights


def propose(tables, weights, enabled, history, raw):
    scores = defaultdict(float)
    for lang in enabled:
        for form, ids in options(tables[lang, ""], history, raw):
            scores[form] = max(scores[form], sum(weights[lang][i] for i in ids))
    choices = sorted(scores, key=scores.get, reverse=True)
    if choices and scores[choices[0]] - (scores[choices[1]] if len(choices) > 1 else 0) >= math.log(99):
        return choices[0]
    return raw


def reason(tables, mode, raw, target, actual, conflict):
    if conflict:
        return "conflict"
    if raw == target:
        return "extra-edit"
    if mode == "auto-european" and UD["fold"](target.lower(), "de") == raw.lower() and any(
            c in target.lower() for c in "äöüß"):
        return "German"
    for extra in ("", "Context"):
        if extra and (mode != "auto-european" or len(raw) < 6 or not raw.islower()):
            continue
        for lang in MODES[mode]:
            _, forms = tables[lang, extra].get(raw.lower(), (0, ()))
            if target.lower() in [s for s, _ in forms]:
                if extra:
                    return "context-only"
                if actual != raw:
                    return "wrong-choice"
                return "abstain-top" if forms[0][0] == target.lower() else "abstain-second"
    return "absent"


def word_audit(runner, directory, split, tables, weights):
    data = {l: list(UD["windows"](UD["verified_samples"](directory, l, split), 3))
            for l in UD["LANGUAGES"]}
    for mode, enabled in MODES.items():
        cases = [(p, r, t if source in enabled or mode == "auto-european" else r)
                 for source, rows in data.items() for p, r, t in rows]
        targets = defaultdict(set)
        for p, r, t in cases:
            targets[p, r].add(t)
        switches = [(p, r, r) for _, p, r, _ in UD["switch_controls"](data)
                    if propose(tables, weights, enabled, p.split(), r) != r]
        native = UD["native"](runner, mode, cases + switches)
        fails, delta = Counter(), Counter()
        for p, r, t in cases:
            old = native[p, r, t]
            if old != t:
                fails[reason(tables, mode, r, t, old, len(targets[p, r]) > 1)] += 1
            if old == r:
                new = propose(tables, weights, enabled, p.split(), r)
                if new != old:
                    delta["gain" if new == t else "loss" if old == t else "wrong"] += 1
        print(split, mode, len(cases), dict(fails), dict(delta),
              "switch losses", sum(native[row] == row[1] for row in switches), flush=True)


def passages(runner, mode, path):
    """Recover actual text from the strict runner, checking totals before use."""
    result = subprocess.run([runner, mode, path], capture_output=True, encoding="utf-8", timeout=60)
    lines = path.read_text(encoding="utf-8").splitlines()
    rows = {i: line.split("\t") for i, line in enumerate(lines, 1) if line and not line.startswith("#")}
    actual = {}
    for failure in result.stderr.splitlines():
        number = int(failure.removeprefix(str(path) + ":").partition(" ")[0])
        category, raw, target = rows[number]
        start, end = f"{path}:{number} [{category}] {raw} -> ", f" (expected {target} )"
        if number in actual or not failure.startswith(start) or not failure.endswith(end):
            raise ValueError(f"Malformed replay in {path}")
        actual[number] = failure[len(start):-len(end)]
    totals = re.findall(rf"^{mode} (\w+) (\d+)/(\d+) ", result.stdout, re.M)
    if result.returncode not in (0, 1) or len(totals) != 5 or any(
            int(n) != sum(row[0] == label for row in rows.values())
            or int(n) - int(ok) != sum(rows[i][0] == label for i in actual)
            for label, ok, n in totals):
        raise ValueError(f"Incomplete replay in {path}")
    for i, (category, raw, target) in rows.items():
        yield category, raw, target, actual.get(i, target)


def tokens(text):
    return list(re.finditer(r"[^\W\d_]+", text))


def boundary(raw, token, recovery):
    # Include all punctuation up to the next Space, plus Escape if final.
    end = (raw + " ").index(" ", token.end())
    return (raw + " ")[:end + 1], token.start(), recovery and end == len(raw)


def audit_passages(mode, groups, tables, weights, requests):
    labels = defaultdict(set)
    for _, rows in groups:
        for category, raw, target, _ in rows:
            for r, t in zip(tokens(raw), tokens(target), strict=True):
                labels[boundary(raw, r, category == "recovery")].add(t[0])
    changes = Counter()
    for name, rows in groups:
        missed, causes, delta = Counter(), Counter(), Counter()
        for category, raw, target, actual in rows:
            missed[category] += actual != target
            pieces = []
            position = 0
            history = []
            for r, t, a in zip(tokens(raw), tokens(target), tokens(actual), strict=True):
                key = boundary(raw, r, category == "recovery")
                if t[0] != a[0]:
                    cause = reason(tables, mode, r[0], t[0], a[0], len(labels[key]) > 1)
                    causes[cause] += 1
                    if name.startswith("daily") and cause.startswith("abstain"):
                        if sum(w[0] == r[0] for w in tokens(key[0])) != 1:
                            raise ValueError("Ambiguous replay location")
                        requests.append((mode, r[0], t[0], key[0][:-1]))
                # Only standalone lowercase ASCII words bounded by spaces.
                # History uses typed words, never expected or revised output.
                start = r.start() == 0 or raw[r.start() - 1] == " "
                end = r.end() == len(raw) or raw[r.end()] == " "
                if not start or not end or not r[0].isascii():
                    history.clear()
                word = a[0]
                if history and not key[2] and a[0] == r[0]:
                    word = propose(tables, weights, MODES[mode], history, r[0])
                if start and end and r[0].isascii():
                    history.append(r[0])
                pieces.extend((actual[position:a.start()], word))
                position = a.end()
            new = "".join(pieces) + actual[position:]
            if new != actual:
                outcome = "gain" if new == target else "loss" if actual == target else "wrong"
                delta[category, outcome] += 1
        changes.update(delta)
        if name.startswith("daily") or delta:
            print(name, "misses", dict(missed), "word errors", dict(causes), "delta", dict(delta))
    print(mode, "passage changes", dict(changes))


def probe_stages(archive, requests):
    """Inspect one decision per unique missed token in a throwaway Linux build."""
    source = (ROOT / "src/core/auto/AutoRuleEngine.cpp").read_text(encoding="utf-8")
    marker = "    const Evidence* strongestRaw"
    if source.count(marker) != 1:
        raise ValueError("Review the probe against the current chooser")
    # Observe after generation but before competition. Do not change the
    # candidate, engine state, checked-in source or executable under test.
    source = source.replace(marker, """
    if (final && word == auditWord) {
        auditDecision = fr.conversion.text == auditTarget || es.conversion.text == auditTarget
            ? "offered" : "filtered";
    }
""" + marker)
    with tempfile.TemporaryDirectory() as tmp:
        cpp = Path(tmp) / "probe.cpp"
        exe = Path(tmp) / "probe"
        cpp.write_text("""#include <string>
static std::u32string auditWord, auditTarget;
static const char *auditDecision;
""" + source + r"""
#define main unused_quality_main
#include "tests/automatic_quality_tests.cpp"
#undef main
int main() {
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    std::string mode, raw, target, prefix;
    while (std::getline(std::cin, mode, '\t') && std::getline(std::cin, raw, '\t') &&
           std::getline(std::cin, target, '\t') && std::getline(std::cin, prefix)) {
        st::CompositionSession session(registry.create(mode));
        auditWord = st::unicode::fromUtf8(raw);
        auditTarget = st::unicode::fromUtf8(target);
        auditDecision = "unobserved";
        type(session, prefix, false);
        std::cout << auditDecision << '\n';
    }
}
""", encoding="utf-8")
        subprocess.run(["c++", "-std=c++20", "-Isrc", "-I.", cpp, archive, "-o", exe], cwd=ROOT, check=True)
        inputs = "".join("\t".join(row) + "\n" for row in requests)
        reply = subprocess.run([exe], input=inputs, capture_output=True, encoding="utf-8", check=True)
        print("daily generation", Counter((row[0], decision)
                                         for row, decision in zip(requests, reply.stdout.splitlines(), strict=True)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner", type=Path)
    parser.add_argument("directory", type=Path)
    parser.add_argument("split", choices=["dev", "test"])
    parser.add_argument("--stages", type=Path, metavar="CORE_ARCHIVE",
                        help="also probe daily candidate generation with a matching Linux static library")
    args = parser.parse_args()
    runner = args.runner.resolve(strict=True)
    tables = dictionaries()
    weights = train(tables, args.directory)
    word_audit(runner, args.directory, args.split, tables, weights)
    if args.split == "test":
        requests = []
        files = VERIFY["verified_cases"](ROOT / "tests/quality")
        for mode in MODES:
            groups = [(path.name, list(passages(runner, mode, path)))
                      for profile, path, _ in files if profile == mode]
            audit_passages(mode, groups, tables, weights, requests)
        if args.stages:
            probe_stages(args.stages.resolve(strict=True), requests)


if __name__ == "__main__":
    main()
