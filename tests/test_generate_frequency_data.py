# SPDX-License-Identifier: MIT
"""Small fixtures for accent table generation using synthetic scores."""

import runpy
import unittest
from pathlib import Path


GENERATOR = Path(__file__).resolve().parents[1] / "tools" / "generate-frequency-data.py"
generator = runpy.run_path(str(GENERATOR))
accent_entries = generator["accent_entries"]
context_entries = generator["context_entries"]


class AccentEntryTests(unittest.TestCase):
    def test_rare_german_nouns_need_case_number_length_and_no_competitors(self):
        scores = {"wörterbuch": 200, "wörterbücher": 220, "kräutergarten": 199,
                  "brückenkopf": 240, "schönheiten": 240, "türmen": 249,
                  "hühnerstall": 245, "kühlgeräte": 230, "müllabfuhr": 249}
        spellings = ["Wörterbuch", "Wörterbuchs", "Wörterbücher", "Wörterbüchern",
                     "Kräutergarten", "Kräutergartens", "Brückenkopf", "schönheiten",
                     "schönheit", "Türmen", "Türme", "Hühnerstall", "Hühnerstalls",
                     "Kühlgeräte", "Kühlgeräten", "Kuehlgeraete", "Müllabfuhr", "Müllabfuhren"]
        for source in (spellings, reversed(spellings)):
            lists = {"de": scores, "en": ["huehnerstall"]}
            self.assertEqual(context_entries("de", {"müllabfuhr"}, lists, scores.get, source),
                             [("woerterbuch", "wörterbuch", 200), ("woerterbuecher", "wörterbücher", 220)])

    def test_german_plain_keys_check_every_accent_and_both_limits(self):
        entries = [("base", "basé", 400), ("base", "bâse", 300), ("mere", "mère", 450),
                   ("eleve", "élève", 350), ("fee", "fée", 400), ("plain", "", 500)]
        scores = {"base": 310, "basé": 100, "bâse": 211, "mere": 250, "mère": 150,
                  "eleve": 249, "élève": 0}
        for rows in (entries, reversed(entries)):
            self.assertEqual(generator["german_plain_keys"](rows, scores.__getitem__), ["mere"])

    def test_german_context_requires_two_sources_and_no_competing_key(self):
        words = ["fähiger", "löschen", "süßlich", "nützliche", "größer", "spätere", "spaetere",
                 "hölzern", "höflich", "gehörig", "zügiger", "kühlend", "kühn"]
        spelling = ["FA\u0308HIGER", "süßlich", "nützliche", "größer", "spätere",
                    "hölzern", "hoelzern", "höflich", "gehörig", "zügiger", "kühlend", "kühn"]
        for source in (spelling, list(reversed(spelling))):
            lists = {"de": words, "en": ["hoeflich"], "fr": ["gehoerig"], "es": ["zuegiger"]}
            self.assertEqual(context_entries("de", {"kühlend"}, lists, lambda _: 250, source),
                             [("faehiger", "fähiger", 250), ("nuetzliche", "nützliche", 250)])
            self.assertFalse(context_entries("de", set(), lists, lambda _: 249, source))
            self.assertFalse(context_entries("de", set(), lists, lambda _: 300))

    def test_context_excludes_even_weak_competitors_and_preserves_primary_keys(self):
        samples = ["étoile", "E\u0301TOILE", "brûlée", "brûleé", "brûlée", "alliée", "alliee",
                   "filtré", "mûender", "gelées", "variété", "façade", "parlé", "é" * 33]
        for candidates in (samples, reversed(samples)):
            lists = {"fr": candidates, "es": ["gelees"], "de": ["münder"],
                     "vi": ["facade"], "en": ["variete"]}
            self.assertEqual(context_entries("fr", {"filtre"}, lists, lambda _: 225),
                             [("etoile", "étoile", 225)])

    def test_context_checks_folded_alternatives_and_frequency_floor(self):
        lists = {"es": ["cámara", "azúcar", "sillón", "mármol"], "fr": ["câmera", "marmôl"]}
        scores = {"cámara": 225, "azúcar": 224, "sillón": 225, "mármol": 226}
        self.assertEqual(context_entries("es", set(), lists, scores.get),
                         [("camara", "cámara", 225), ("sillon", "sillón", 225)])

    def test_long_context_still_requires_a_unique_key_in_every_list(self):
        scores = {"évitées": 200, "évider": 224, "évidées": 199, "entamés": 221,
                  "épuisés": 220, "epuises": 1, "épuisée": 201, "opérées": 202}
        lists = {"fr": scores, "en": ["entames"], "es": ["epuiseé"]}
        self.assertEqual(context_entries("fr", {"operees"}, lists, scores.get),
                         [("evitees", "évitées", 200)])

    def test_rare_long_spanish_words_require_an_unopposed_spelling(self):
        scores = {"polinización": 175, "prescripción": 174, "fricción": 199, "recuperará": 199,
                  "demolición": 189, "demolicion": 1, "dispersión": 182, "concesión": 180}
        lists = {"es": scores, "en": ["dispersion"], "fr": ["concesiôn"]}
        self.assertEqual(context_entries("es", set(), lists, scores.get),
                         [("polinizacion", "polinización", 175)])
        self.assertEqual(context_entries("fr", set(), {"fr": ["éparpillés"]}, lambda _: 190), [])

    def test_long_supplement_keeps_short_floor_and_raw_competition(self):
        scores = {"fruit": 400, "frôler": 274, "célèbre": 250,
                  "celebre": 240, "éclairage": 249, "village": 300}
        self.assertEqual(accent_entries("fr", scores, scores.get, 1, supplement_limit=4), [
            ("celebre", "", 240),
            ("celebre", "célèbre", 250),
            ("fruit", "", 400),
        ])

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

    def test_supplement_requires_an_accent_and_meets_score_and_size_bounds(self):
        candidates = ["tandis", "cote", "règle", "rêve", "étage", "côté"]
        scores = {"tandis": 430, "cote": 300, "règle": 274, "rêve": 275,
                  "reve": 264, "étage": 276, "côté": 280}

        def score(word):
            return scores.get(word, 0)

        self.assertEqual(accent_entries("fr", candidates, score, 1, supplement_limit=2), [
            ("etage", "étage", 276),
            ("reve", "", 264),
            ("reve", "rêve", 275),
            ("tandis", "", 430),
        ])


if __name__ == "__main__":
    unittest.main()
