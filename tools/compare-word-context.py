#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline UD experiment. Print aggregate counts only. No runtime model is written."""

import argparse
from collections import Counter, defaultdict, deque
from hashlib import sha256
import math
from pathlib import Path
import re
import subprocess
import tempfile
import unicodedata


LANGUAGES = ("fr", "es", "de", "en")
GERMAN = str.maketrans({"ß": "ss", "ä": "ae", "ö": "oe", "ü": "ue"})
LIGATURES = str.maketrans({"œ": "oe", "æ": "ae"})


def fold(word, language):
    word = word.translate(GERMAN) if language == "de" else word.translate(LIGATURES)
    decomposed = unicodedata.normalize("NFD", word)
    return "".join(c for c in decomposed if unicodedata.category(c) != "Mn")


def pairs(data, language):
    """Use consecutive surface words. Reset at punctuation, gaps and sentence boundaries."""
    for line in data.decode("utf-8").splitlines():
        if not line.startswith("# text = "):
            continue
        previous = ""
        for word in line[9:].split():
            raw = fold(word.lower(), language)
            if not (raw.isascii() and raw.isalpha() and word.isalpha()):
                previous = ""
                continue
            if word.isupper():
                raw = raw.upper()
            elif word.istitle():
                raw = raw.capitalize()
            elif not word.islower():
                previous = ""
                continue
            yield previous, raw, word
            previous = raw


def windows(samples, size):
    """Keep up to size preceding raw words. Never cross a gap or sentence boundary."""
    history = deque(maxlen=size)
    for previous, raw, target in samples:
        if not previous:
            history.clear()
        yield " ".join(history), raw, target
        history.append(raw)


def after_apostrophe(data, language):
    """Keep only words immediately following a contraction or elision."""
    for line in data.decode("utf-8").splitlines():
        if not line.startswith("# text = "):
            continue
        words = line[9:].split()
        for prefix, word in zip(words, words[1:]):
            if not re.fullmatch(r"[^\W\d_]+['’][^\W\d_]+", prefix) or not word.isalpha():
                continue
            previous, raw = fold(prefix, language), fold(word, language)
            if raw.isascii() and previous.replace("’", "'").isascii():
                yield previous, raw, word


def verified_data(directory, lang, split):
    name = f"{lang}-{split}.conllu"
    data = (directory / name).read_bytes()
    checksums = Path(__file__).with_name("word-context.sha256").read_text(encoding="ascii")
    if f"{sha256(data).hexdigest()} {name}" not in checksums.splitlines():
        raise ValueError(f"{name} does not match the pinned UD release")
    return data


def verified_samples(directory, lang, split):
    samples = list(pairs(verified_data(directory, lang, split), lang))
    if not samples:
        raise ValueError(f"No surface words found in {lang}-{split}.conllu")
    return samples


def supported(counts, minimum):
    best, count = counts.most_common(1)[0]
    return best if count >= minimum and count * 100 >= 95 * sum(counts.values()) else None


def train(samples):
    words = defaultdict(Counter)
    contexts = defaultdict(Counter)
    for previous, raw, actual in samples:
        words[raw][actual] += 1
        if previous:
            contexts[previous, raw][actual] += 1
    return ({k: v for k, counts in words.items() if (v := supported(counts, 5))},
            {k: v for k, counts in contexts.items() if (v := supported(counts, 2))})


def native(runner, mode, samples):
    """Replay unique pairs through CompositionSession, recover the final word from strict diagnostics."""
    distinct = list(dict.fromkeys(samples))
    output = [target for _, _, target in distinct]
    with tempfile.TemporaryDirectory() as scratch:
        path = Path(scratch) / "pairs.tsv"
        with path.open("w", encoding="utf-8", newline="\n") as stream:
            for prev, raw, target in distinct:
                label = "positive" if raw != target else "literal"
                prefix = prev + " " if prev else ""
                stream.write(f"{label}\t{prefix}{raw}\t{prefix}{target}\n")
        # A two-category diagnostic always fails the other three required
        # categories. Its status cannot stand in for the release evaluation.
        result = subprocess.run([runner, mode, path.name], cwd=scratch, capture_output=True,
                                encoding="utf-8", timeout=180, check=False)
    totals = re.findall(r"^[-a-z]+ (?:literal|positive) (\d+)/(\d+) ", result.stdout, re.M)
    failures = result.stderr.splitlines()
    if (result.returncode != 1 or len(totals) != 2 or sum(int(n) for _, n in totals) != len(output)
            or sum(int(n) - int(ok) for ok, n in totals) != len(failures)):
        raise ValueError(f"Incomplete native replay for {mode}")
    seen = set()
    for line in failures:
        match = re.fullmatch(r"pairs.tsv:(\d+) \[(?:literal|positive)\] .+ -> (.+) \(expected .+ \)", line)
        if not match:
            raise ValueError("Unexpected native diagnostic")
        index = int(match[1]) - 1
        if index in seen or not 0 <= index < len(output):
            raise ValueError("Invalid native row")
        seen.add(index)
        output[index] = match[2].split()[-1]
    return dict(zip(distinct, output))


def unopposed(training):
    # Veto an alternative if any language uses this bare spelling or
    # another restoration, even if its frequency is low.
    forms = defaultdict(Counter)
    legacy = Path(__file__).resolve().parents[1] / "src/core/auto/FrequencyData.inc"
    english_table = legacy.read_text(encoding="utf-8").split("kEnglishWords{{")[1].split("}};")[0]
    english = set(re.findall(r'\{"([a-z]+)", \d+\}', english_table))
    if len(english) != 30000:
        raise ValueError("Incomplete English frequency veto")
    for data in training.values():
        for _, raw, word in data:
            forms[raw.lower()][word.lower()] += 1
    return {raw: next(iter(counts)) for raw, counts in forms.items()
            if len(counts) == 1 and raw not in counts and raw not in english and sum(counts.values()) >= 5}


def evaluate(mode, language, samples, model, observed, safe):
    words, contexts = model
    totals = [0, 0]
    scores = [[0, 0] for _ in range(4)]
    for prev, raw, target in samples:
        baseline = observed[prev, raw, target]
        pair = contexts.get((prev.rpartition(" ")[2], raw))
        backoff = pair or words.get(raw, baseline)
        guarded = baseline
        if (baseline == raw and raw.islower() and len(raw) >= 4
                and backoff == safe.get(raw)):
            guarded = backoff
        predictions = (baseline, pair or baseline, backoff, guarded)
        index = int(raw == target)
        totals[index] += 1
        for counts, prediction in zip(scores, predictions):
            counts[index] += prediction == target
    print(mode, language, *totals, *(f"{hit} {totals[1] - kept}" for hit, kept in scores))


def grammatical_tag(fields):
    tag = fields[3]
    if tag in ("AUX", "VERB"):
        tag += next((s.partition("=")[2] for s in fields[5].split("|") if s.startswith("VerbForm=")), "")
    return tag


def word_tags(data, language):
    """Estimate a tag from the raw spelling alone, using only training tokens."""
    counts = defaultdict(Counter)
    for line in data.decode("utf-8").splitlines():
        fields = line.split("\t")
        if len(fields) != 10 or not fields[0].isdigit() or not fields[1].isalpha():
            continue
        tag = grammatical_tag(fields)
        counts[fold(fields[1].lower(), language)][tag] += 1
    return {key: c.most_common(1)[0][0] for key, c in counts.items() if sum(c.values()) >= 2}


def histories(words, tags):
    if words and words[-1] in tags:
        if len(words) >= 2 and words[-2] in tags:
            yield tags[words[-2]], tags[words[-1]]
        yield (tags[words[-1]],)


class LanguageEvidence:
    def __init__(self, data, language):
        self.frequency = Counter()
        self.plain = set()
        for _, raw, target in pairs(data, language):
            self.frequency[raw.lower()] += 1
            if raw == target:
                self.plain.add(raw.lower())
        self.total = sum(self.frequency.values())

    def score(self, words):
        # Half a count per spelling with a common vocabulary size of
        # 100,000. Discount each preceding word by another factor of 0.65.
        return sum(0.65 ** i * math.log((self.frequency[w] + 0.5) / (self.total + 50000))
                   for i, w in enumerate(reversed(words)))


class Grammar(LanguageEvidence):
    def __init__(self, data, language):
        super().__init__(data, language)
        self.tags = word_tags(data, language)
        self.contexts = defaultdict(Counter)
        for prefix, raw, target in windows(pairs(data, language), 3):
            if raw.islower():
                for history in histories(prefix.lower().split(), self.tags):
                    self.contexts[history, raw][target] += 1

    def restore(self, words, raw):
        for history in histories(words, self.tags):
            counts = self.contexts.get((history, raw))
            if counts and sum(counts.values()) >= 5:
                # Do not back off past a supported but ambiguous context.
                best, count = counts.most_common(1)[0]
                if best != raw and count * 100 >= 98 * sum(counts.values()):
                    return best
                break
        return None


class SequenceGrammar(LanguageEvidence):
    """Forward filtering over possible tags. No future text or evaluation tags."""

    def __init__(self, data, language):
        super().__init__(data, language)
        self.forms = defaultdict(Counter)
        self.tags = Counter()
        self.transitions = defaultdict(Counter)
        previous = None
        for line in data.decode("utf-8").splitlines():
            fields = line.split("\t")
            if len(fields) != 10 or not fields[0].isdigit() or not fields[1].isalpha():
                previous = None
                continue
            tag = grammatical_tag(fields)
            form = fields[1].lower()
            self.forms[fold(form, language)][tag, form] += 1
            self.tags[tag] += 1
            if previous:
                self.transitions[previous][tag] += 1
            previous = tag
        self.outgoing = {tag: sum(counts.values()) for tag, counts in self.transitions.items()}
        self.tokens = sum(self.tags.values())

    def weights(self, previous, forms):
        # Divide by the marginal tag frequency to turn the joint
        # spelling/tag counts into emissions. Smooth each transition
        # with one observation distributed over the training prior.
        for (tag, form), count in forms.items():
            if not previous:
                yield tag, form, count
                continue
            prior = self.tags[tag] / self.tokens
            probability = sum(mass * (self.transitions[src][tag] + prior)
                              / (self.outgoing.get(src, 0) + 1) for src, mass in previous.items())
            yield tag, form, probability * count / self.tags[tag]

    def restore(self, words, raw):
        forms = self.forms.get(raw)
        if not forms or not any(form != raw and n >= 5 for (_, form), n in forms.items()):
            return None
        state = {}
        for word in words:
            distribution = Counter()
            for tag, _, weight in self.weights(state, self.forms.get(word, {})):
                distribution[tag] += weight
            total = sum(distribution.values())
            state = {tag: value / total for tag, value in distribution.items()}
        if not state:
            return None
        scores = Counter()
        for _, form, weight in self.weights(state, forms):
            scores[form] += weight
        best, weight = scores.most_common(1)[0]
        if (best != raw and weight >= 0.98 * sum(scores.values())
                and any(form == best and count >= 5 for (_, form), count in forms.items())):
            return best
        return None


def grammar_prediction(models, prefix, raw):
    """Propose a spelling without access to the source language or expected answer."""
    if not prefix or not raw.islower():
        return None
    words = prefix.lower().split()
    scores = {lang: model.score(words + [raw]) for lang, model in models.items()}
    first, second = sorted(scores, key=scores.get, reverse=True)[:2]
    if first == "en" or scores[first] - scores[second] < 2:
        return None
    corrected = models[first].restore(words, raw)
    if not corrected:
        return None
    guarded = all(raw not in model.plain for lang, model in models.items() if lang != first)
    return first, corrected, guarded


def switch_controls(validation):
    """Attach each plain word to a prefix from every other language."""
    for source, samples in validation.items():
        prefixes = [p for p, _, _ in samples if len(p.split()) == 3]
        if not prefixes:
            raise ValueError(f"No three-word prefixes for {source}")
        for lang, rows in validation.items():
            if source != lang:
                for i, (_, raw, target) in enumerate(rows):
                    if raw == target:
                        yield lang, prefixes[i % len(prefixes)], raw, target


def adjacent_language(models, prefix, language):
    """Require independent support from the last word before an ambiguous change."""
    previous = prefix.lower().split()[-1:]
    scores = {lang: model.score(previous) for lang, model in models.items()}
    return scores[language] >= 1 + max(score for lang, score in scores.items() if lang != language)


def compare_grammar(runner, directory, split, model_type=Grammar):
    models = {}
    root = Path(__file__).resolve().parents[1] / "src/core"
    for lang, name in zip(LANGUAGES, ("French", "Spanish", "German", "English")):
        model = model_type(verified_data(directory, lang, "train"), lang)
        path = root / ("accent" if lang in ("fr", "es") else "auto") / "FrequencyData.inc"
        table = path.read_text(encoding="utf-8").split(f"k{name}Words" + "{{")[1].split("}};")[0]
        plain = re.findall(r'\{"([a-z]+)"(?:sv, ""sv)?, \d+\}', table)
        if not plain:
            raise ValueError(f"No plain entries for {name}")
        model.plain.update(plain)
        models[lang] = model
    validation = {l: list(windows(verified_samples(directory, l, split), 3)) for l in LANGUAGES}
    original = ((l, *row) for l, rows in validation.items() for row in rows)
    variants = ("", "guarded_")
    if model_type is SequenceGrammar:
        variants += ("adjacent_",)
    print("sample mode source rows", *(v + name for v in variants for name in ("gained", "lost", "still_wrong")))
    for label, inputs in (("original", original), ("switch", switch_controls(validation))):
        totals = Counter()
        proposals = []
        for source, prefix, raw, target in inputs:
            totals[source] += 1
            prediction = grammar_prediction(models, prefix, raw)
            if prediction:
                proposals.append((source, prefix, raw, target, *prediction))
        for language in ("fr", "es", "de", "european"):
            mode = "auto-european" if language == "european" else f"auto-{language}-en"
            enabled = LANGUAGES if language == "european" else (language, "en")
            # Include the ordinary rows in both runs for the checked native
            # replay. Switch controls alone have no positive category.
            cases = [(p, r, t if l in enabled else r) for l, rows in validation.items() for p, r, t in rows]
            cases.extend((p, r, t if l in enabled else r) for l, p, r, t, lang, _, _ in proposals
                         if lang in enabled)
            observed = native(runner, mode, cases)
            changes = defaultdict(Counter)
            for source, prefix, raw, target, lang, proposal, guarded in proposals:
                expected = target if source in enabled else raw
                if lang not in enabled or observed[prefix, raw, expected] != raw:
                    continue
                if proposal == expected:
                    outcome = "gain"
                else:
                    outcome = "loss" if raw == expected else "still_wrong"
                changes[source]["", outcome] += 1
                if guarded:
                    changes[source]["guarded_", outcome] += 1
                    if model_type is SequenceGrammar and adjacent_language(models, prefix, lang):
                        changes[source]["adjacent_", outcome] += 1
            for source in LANGUAGES:
                print(label, mode, source, totals[source],
                      *(changes[source][g, result] for g in variants
                        for result in ("gain", "loss", "still_wrong")))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner", type=Path)
    parser.add_argument("directory", type=Path)
    parser.add_argument("split", choices=("dev", "test"))
    context = parser.add_mutually_exclusive_group()
    context.add_argument("--grammar", action="store_true",
                         help="measure native changes with training-only grammatical cues and switch controls")
    context.add_argument("--sequence", action="store_true",
                         help="compare causal tag filtering with the same language and switch controls")
    context.add_argument("--history", type=int, choices=(1, 2, 3), default=1,
                         help="raw words before each native prediction (default 1). The pair model still sees one.")
    context.add_argument("--after-apostrophe", action="store_true",
                         help="separate native diagnostic for words after one token with an internal apostrophe")
    args = parser.parse_args()
    runner = args.runner.resolve(strict=True)
    if args.grammar or args.sequence:
        compare_grammar(runner, args.directory, args.split, SequenceGrammar if args.sequence else Grammar)
        return
    if args.after_apostrophe:
        print("profile language positives literals native_hit changed")
        for source in LANGUAGES:
            data = verified_data(args.directory, source, args.split)
            rows = list(after_apostrophe(data, source))
            for mode in ("auto-fr-en", "auto-european"):
                samples = rows if source in ("fr", "en") or mode == "auto-european" else [
                    (p, r, r) for p, r, _ in rows]
                observed = native(runner, mode, samples) if samples else {}
                positives = sum(r != t for _, r, t in samples)
                hits = sum(r != t and observed[p, r, t] == t for p, r, t in samples)
                changed = sum(r == t and observed[p, r, t] != t for p, r, t in samples)
                print(mode, source, positives, len(samples) - positives, hits, changed)
        return
    training = {l: verified_samples(args.directory, l, "train") for l in LANGUAGES}
    validation = {l: list(windows(verified_samples(args.directory, l, args.split), args.history))
                  for l in LANGUAGES}
    safe = unopposed(training)
    print("profile language positives literals native_hit changed pair_hit changed backoff_hit changed guarded_hit changed")
    for lang in (*LANGUAGES[:-1], "european"):
        mode = "auto-european" if lang == "european" else f"auto-{lang}-en"
        enabled = LANGUAGES if lang == "european" else (lang, "en")
        model = train(row for l in enabled for row in training[l])
        # A disabled language must keep its input literal. The same key
        # sequence can thus have a different target across profiles.
        cases = {l: rows if l in enabled else [(p, r, r) for p, r, _ in rows]
                 for l, rows in validation.items()}
        observed = native(runner, mode, (row for rows in cases.values() for row in rows))
        for source, rows in cases.items():
            evaluate(mode, source, rows, model, observed, safe)


if __name__ == "__main__":
    main()
