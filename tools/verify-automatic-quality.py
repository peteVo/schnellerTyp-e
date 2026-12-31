#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Verify frozen evaluation inputs before running every strict quality gate."""

import argparse
from collections import Counter
import hashlib
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
PROFILES = ("auto-fr-en", "auto-es-en", "auto-de-en", "auto-european")
GROUPS = ("retro", "holdout-070", "round4", "transfer", "switch", "vocabulary", "borders", "verbs",
          "phrases", "articles", "umlauts", "travel", "short", "daily", "notices")
CATEGORIES = ("positive", "literal", "ambiguous", "disabled", "recovery")


def verified_cases(root):
    index = (root / "README.md").read_text(encoding="utf-8").splitlines()
    cases = []
    for group in GROUPS:
        profiles = ("auto-de-en", "auto-european") if group == "umlauts" else PROFILES
        for mode in profiles:
            path = root / f"{group}-{mode.split('-')[1]}.tsv"
            data = path.read_bytes().replace(b"\r\n", b"\n")
            counts = Counter(line.partition("\t")[0] for line in data.decode("utf-8").splitlines()
                             if line and not line.startswith("#"))
            totals = [str(counts[name]) for name in CATEGORIES]
            digest = hashlib.sha256(data).hexdigest()
            prefix = f"| `{path.name}` | "
            rows = [line for line in index if line.startswith(prefix)]
            if set(counts) != set(CATEGORIES) or rows != [
                prefix + " | ".join(totals) + f" | `{digest}` |"
            ]:
                raise ValueError(f"{path.name}: check the frozen counts, digest and unique manifest row")
            cases.append((mode, path, totals))
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner", type=Path, help="built schnellertype_automatic_quality_tests")
    args = parser.parse_args()
    runner = args.runner.resolve(strict=True)
    corpus = Path("tests/quality")
    cases = verified_cases(ROOT / corpus)
    failures = []
    for mode, path, totals in cases:
        print(f"--- {path.name}", flush=True)
        result = subprocess.run([runner, mode, corpus / path.name], cwd=ROOT, stdout=subprocess.PIPE,
                                encoding="utf-8", timeout=60, check=False)
        print(result.stdout, end="", flush=True)
        lines = result.stdout.splitlines()
        if result.returncode not in (0, 1) or len(lines) != 6:
            raise ValueError(f"{path.name}: incomplete evaluation, status {result.returncode}")
        met = True
        for category, total, line in zip(CATEGORIES, totals, lines):
            if not line.startswith(f"{mode} {category} ") or f"/{total} " not in line:
                raise ValueError(f"{path.name}: unexpected result for {category}")
            met = met and line.endswith(" passed")
        if met != (result.returncode == 0):
            raise ValueError(f"{path.name}: inconsistent exit status")
        if result.returncode:
            failures.append(path.name)
    print(f"{len(cases) - len(failures)}/{len(cases)} strict evaluations passed")
    if failures:
        print("Below target:", ", ".join(failures))
    return int(bool(failures))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.TimeoutExpired) as error:
        print(error, file=sys.stderr)
        sys.exit(2)
