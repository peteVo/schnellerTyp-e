#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Measure productive ending transfer. Read only pinned train data, never fit a runtime policy."""
import argparse
from collections import Counter, defaultdict
from pathlib import Path
import runpy
import tempfile

contrast = runpy.run_path(str(Path(__file__).with_name("contrast-eligibility.py")))


def audit(rows):
    # Leave the entire spelling out across both profiles and all labels.
    # Three different stems must unanimously agree on a changed ending.
    groups = defaultdict(lambda: defaultdict(set))
    for mode, _, _, raw, text, category, expected in rows:
        if category not in {"positive", "plain", "conflict"} or len(raw) <= 3:
            continue
        key = mode, text.split()[-2].lower(), raw[-3:]
        ending = expected[-3:] if raw[:-3] == expected[:-3] else None
        groups[key][raw].add(ending)

    counts = defaultdict(Counter)
    for mode, _, _, raw, text, category, expected in rows:
        if category not in {"positive", "plain", "conflict", "disabled", "switch"}:
            continue
        stats = counts[mode, category]
        stats["rows"] += 1
        if len(raw) <= 3:
            continue
        stats["long"] += 1
        key = mode, text.split()[-2].lower(), raw[-3:]
        support = [labels for stem, labels in groups.get(key, {}).items() if stem != raw]
        if len(support) < 3:
            continue
        stats["supported"] += 1
        endings = set().union(*support)
        if len(endings) != 1:
            continue
        suffix = next(iter(endings))
        if suffix and suffix != raw[-3:]:
            stats["correct" if raw[:-3] + suffix == expected else "wrong"] += 1
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    tables = contrast["AUDIT"]["dictionaries"]()
    with tempfile.TemporaryDirectory() as tmp:
        reference = contrast["build"](Path(tmp), args.archive.resolve(strict=True))
        rows = contrast["cases"](reference, contrast["pool"](args.directory, "train", tables))
    if contrast["digest"](rows) != contrast["FROZEN"]["train"]:
        raise ValueError("Changed development controls")
    for key, counts in sorted(audit(rows).items()):
        print(*key, dict(counts))


if __name__ == "__main__":
    main()
