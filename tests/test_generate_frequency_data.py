# SPDX-License-Identifier: MIT
"""Small fixtures for accent table generation using synthetic scores."""

import runpy
import unittest
from pathlib import Path


GENERATOR = Path(__file__).resolve().parents[1] / "tools" / "generate-frequency-data.py"
accent_entries = runpy.run_path(str(GENERATOR))["accent_entries"]


class AccentEntryTests(unittest.TestCase):
    def test_normalization_and_eligibility_follow_each_inventory(self):
        candidates = ["A\u0301", "AŒ", "Æquo", "PINGU\u0308INO",
                      "El Niño", "étudiant's", "café42", "a" * 33]

        def score(_word):
            return 400

        self.assertEqual(accent_entries("fr", candidates, score, 30), [
            ("aequo", "", 400),
            ("aequo", "æquo", 400),
            ("aoe", "", 400),
            ("aoe", "aœ", 400),
            ("pinguino", "", 400),
            ("pinguino", "pingüino", 400),
        ])
        self.assertEqual(accent_entries("es", candidates, score, 30), [
            ("a", "", 400),
            ("a", "á", 400),
            ("pinguino", "", 400),
            ("pinguino", "pingüino", 400),
        ])

    def test_collisions_keep_raw_then_three_best_accents(self):
        candidates = ["ce\u0301", "cé", "cê", "cë", "cè", "zzz"]
        scores = {"ce": 350, "cé": 400, "cê": 420, "cë": 380, "cè": 400, "zzz": 250}

        def score(word):
            return scores.get(word, 0)

        expected = [
            ("ce", "", 350),
            ("ce", "cê", 420),
            ("ce", "cè", 400),
            ("ce", "cé", 400),
        ]
        self.assertEqual(accent_entries("fr", candidates, score, 4), expected)
        self.assertEqual(accent_entries("fr", reversed(candidates[:-1]), score, 4), expected)
        self.assertEqual(accent_entries("fr", candidates, score, 5),
                         expected + [("zzz", "", 250)])


if __name__ == "__main__":
    unittest.main()
