# SPDX-License-Identifier: MIT
"""Case and collision checks for German spelling tables."""

import runpy
import unittest
from pathlib import Path


GENERATOR = Path(__file__).resolve().parents[1] / "tools" / "generate-german-spelling.py"
generator = runpy.run_path(str(GENERATOR))
noun_indices = generator["noun_indices"]
noun_stems = generator["noun_stems"]
adjective_stems = generator["adjective_stems"]


class GermanAdjectiveTests(unittest.TestCase):
    @staticmethod
    def family(stem):
        return {stem + end for end in ("", "e", "em", "en", "er", "es")}

    def test_require_every_form(self):
        forms = self.family("fünfstellig")
        self.assertEqual(adjective_stems(forms), ["fünfstellig"])
        for form in forms:
            self.assertEqual(adjective_stems(forms - {form}), [])

    def test_competing_digraph_in_any_case_or_inflection(self):
        forms = self.family("grünbläulich")
        self.assertEqual(adjective_stems(forms), ["grünbläulich"])
        for rival in ("gruenblaeulich", "Gruenblaeuliche", "grünblaeulichem", "GRUENBLÄULICHES"):
            self.assertEqual(adjective_stems(forms | {rival}), [])
        self.assertEqual(adjective_stems(forms | self.family("gruenbläulich")), [])

    def test_only_lowercase_umlauts_without_sharp_s(self):
        for stem in ("farbig", "grün", "Süßlich", "süßlich", "süsslich", "röt-lich", "rötłich"):
            self.assertEqual(adjective_stems(self.family(stem)), [])


class GermanNounTests(unittest.TestCase):
    def test_require_complete_noun_family(self):
        bases = {"Anlegemanöver", "Anlegemanövers", "Anlegemanövern"}
        other = {"Waldstück", "Waldstücks", "Waldstücke", "Waldstücken"}
        self.assertEqual(noun_stems(bases | other), (["Anlegemanöver"], ["Waldstück"]))
        for forms in (bases, other):
            for form in forms:
                self.assertEqual(noun_stems(forms - {form}), ([], []))
                self.assertEqual(noun_stems(forms - {form} | {form.lower()}), ([], []))

    def test_noun_ambiguity_in_any_case_or_number(self):
        forms = {"Müllbehälter", "Müllbehälters", "Müllbehältern"}
        self.assertEqual(noun_stems(forms), (["Müllbehälter"], []))
        for conflict in ("Muellbehälter", "müllbehaelters", "MUELLBEHAELTERN"):
            self.assertEqual(noun_stems(forms | {conflict}), ([], []))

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
