# SPDX-License-Identifier: MIT
"""Offline experiment checks. No external treebank is required."""

from collections import Counter
import importlib.util
from pathlib import Path
import tempfile
import unittest


path = Path(__file__).resolve().parents[1] / "tools/compare-word-context.py"
spec = importlib.util.spec_from_file_location("word_context", path)
context = importlib.util.module_from_spec(spec)
spec.loader.exec_module(context)


class ContextTest(unittest.TestCase):
    def test_surface_words_and_boundaries(self):
        data = "# text = Une étoile ! Deux AUTRES\n# text = Lune\n1\tignored\n".encode()
        self.assertEqual(list(context.pairs(data, "fr")), [
            ("", "Une", "Une"), ("Une", "etoile", "étoile"),
            ("", "Deux", "Deux"), ("Deux", "AUTRES", "AUTRES"), ("", "Lune", "Lune"),
        ])

    def test_history_is_causal_and_drops_at_gaps(self):
        samples = list(context.pairs("# text = Il a reçu un colis ! La fin\n# text = Bonjour\n".encode(), "fr"))
        self.assertEqual(list(context.windows(samples, 1)), samples)
        self.assertEqual([p for p, _, _ in context.windows(samples, 2)],
                         ["", "Il", "Il a", "a recu", "recu un", "", "La", ""])

    def test_language_specific_folds(self):
        self.assertEqual(context.fold("grüße", "de"), "gruesse")
        self.assertEqual(context.fold("pingüino", "es"), "pinguino")
        self.assertEqual(context.fold("cœur", "fr"), "coeur")

    def test_following_apostrophes_is_a_separate_slice(self):
        data = ("# text = J'ai écouté qu’elle préfère voir l'été !\n"
                "# text = Lui aussi. N'est-il jamais d'accord ?\n"
                "# text = L'ami\n# text = va bien\n").encode()
        self.assertEqual(list(context.after_apostrophe(data, "fr")), [
            ("J'ai", "ecoute", "écouté"), ("qu’elle", "prefere", "préfère")])
        self.assertIn(("", "ecoute", "écouté"), list(context.pairs(data, "fr")))
        self.assertEqual(list(context.after_apostrophe(b"# text = don't forget\n", "en")),
                         [("don't", "forget", "forget")])

    def test_support(self):
        self.assertIsNone(context.supported(Counter(a=1), 2))
        self.assertIsNone(context.supported(Counter(a=18, b=1), 2))
        self.assertEqual(context.supported(Counter(a=19, b=1), 2), "a")
        words, pairs = context.train([("ce", "mot", "mot")] * 2)
        self.assertFalse(words)
        self.assertEqual(pairs, {("ce", "mot"): "mot"})

    def test_safety_veto(self):
        samples = {"fr": [("", "etude", "étude"), ("", "resume", "résumé")] * 5}
        self.assertEqual(context.unopposed(samples), {"etude": "étude"})
        samples["es"] = [("", "Etude", "Etude")]
        self.assertFalse(context.unopposed(samples))

    def test_tampering(self):
        with tempfile.TemporaryDirectory() as scratch:
            directory = Path(scratch)
            (directory / "fr-train.conllu").write_bytes(b"# text = changed")
            with self.assertRaisesRegex(ValueError, "pinned"):
                context.verified_samples(directory, "fr", "train")


if __name__ == "__main__":
    unittest.main()
