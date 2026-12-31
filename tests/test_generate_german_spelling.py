# SPDX-License-Identifier: MIT
"""Case and collision checks for the sharp-S lookup."""

import runpy
import unittest
from pathlib import Path


GENERATOR = Path(__file__).resolve().parents[1] / "tools" / "generate-german-spelling.py"
noun_indices = runpy.run_path(str(GENERATOR))["noun_indices"]


class GermanNounTests(unittest.TestCase):
    def test_require_two_capitalized_forms_without_plain_competitors(self):
        words = ["beispielstraße", "beispielstraßen"]
        forms = {"Beispielstraße", "Beispielstraßen"}
        self.assertEqual(noun_indices(words, forms), [0, 1])
        self.assertEqual(noun_indices(words, forms | {"Beispielstrasse"}), [])
        self.assertEqual(noun_indices(words, {"Beispielstraße", "beispielstraßen"}), [])
        self.assertEqual(noun_indices(words, {"Beispielstraße"}), [])

    def test_indices_refer_to_original_table_and_exclude_umlauts_and_short_forms(self):
        words = ["fuß", "fußes", "landstraße", "landstraßen", "mühlenstraße", "mühlenstraßen"]
        self.assertEqual(noun_indices(words, {word.title() for word in words}), [2, 3])


if __name__ == "__main__":
    unittest.main()
