# SPDX-License-Identifier: MIT
import runpy
import unittest
from pathlib import Path

audit = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/audit-suffix-transfer.py"))["audit"]


class SuffixTransferTest(unittest.TestCase):
    def test_unanimity_and_spelling_exclusion(self):
        def row(stem, category="positive", prefix="de", mode="auto-fr-en"):
            raw = stem + "ete"
            target = stem + "été" if category == "positive" else raw
            return mode, "fr", "0", raw, prefix + " " + raw, category, target

        key = "auto-fr-en", "positive"
        rows = [row("a"), row("b"), row("c")]
        self.assertEqual(audit(rows * 2)[key]["correct"], 0)
        self.assertEqual(audit(rows + [row("d", prefix="la"), row("d", mode="auto-european")])[key]["correct"], 0)
        self.assertEqual(audit(rows + [row("d")])[key]["correct"], 4)
        mixed = audit(rows + [row("d", "plain")])
        self.assertEqual(mixed[key]["correct"], 0)
        self.assertEqual(mixed["auto-fr-en", "plain"]["wrong"], 1)
        self.assertEqual(audit(rows + [row("d", "disabled")])[key]["correct"], 0)
