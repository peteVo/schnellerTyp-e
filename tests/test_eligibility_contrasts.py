# SPDX-License-Identifier: MIT
"""Contrast construction and accounting, without downloading language data."""
from pathlib import Path
import runpy
import unittest
from unittest.mock import patch


audit = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/contrast-eligibility.py"))


class ContrastTest(unittest.TestCase):
    def test_filter_and_conflicting_prefix(self):
        positives = [("fr", "cote", "une cote", "côte")]
        plain = {"cote": {"une cote", "sa cote"}}
        cases = audit["cases"]
        with patch.dict(cases.__globals__, {"replay": lambda *_: [("1", "une cote"), ("0", "une cote")]}):
            rows = cases(None, (positives, plain, set()))
            self.assertEqual({r[5] for r in rows},
                             {"conflict", "technical", "plain", "disabled", "escape", "switch"})
            self.assertTrue(all(r[6] == "cote" for r in rows if r[5] != "technical"))
            self.assertFalse(any(r[0] == audit["EURO"] for r in rows))
            with self.assertRaisesRegex(ValueError, "Overlap"):
                cases(None, (positives, plain, {"sa cote"}))

    def test_duplicates_and_target_leakage(self):
        row = ("auto-fr-en", "fr", "0", "cote", "une cote", "plain", "cote")
        split = audit["partition"]("cote")
        validate = audit["validate"]
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            validate({split: [row, row]})
        altered = (*row[:4], "sa cote", *row[5:])
        other = "dev" if split == "train" else "train"
        with patch.dict(audit["FROZEN"], {split: audit["digest"]([row])}):
            with self.assertRaisesRegex(ValueError, "leaked"):
                validate({split: [row], other: [altered]})
            with self.assertRaisesRegex(ValueError, "Changed"):
                validate({split: [altered]})

    def test_report_both_control_loss_and_prefix_change(self):
        row = ("auto-fr-en", "fr", "0", "cote", "sa cote", "plain", "cote")
        stats = audit["compare"]([row], [("0", "sa cote")], [("0", "ça côte")])["plain"]
        self.assertEqual(stats["loss"], 1)
        self.assertEqual(stats["changed_history"], 1)
        self.assertEqual(stats["baseline_misses"], 0)


if __name__ == "__main__":
    unittest.main()
