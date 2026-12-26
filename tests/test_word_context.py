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

    def test_tags_use_folds_ignore_ranges_and_require_repetition(self):
        tagged = ("1\tétait\têtre\tAUX\t_\tTense=Imp|VerbForm=Fin\t0\troot\t_\t_\n"
                  "2-3\taux\t_\t_\t_\t_\t_\t_\t_\t_\n")
        self.assertEqual(context.word_tags(tagged.encode(), "fr"), {})
        self.assertEqual(context.word_tags((tagged * 2).encode(), "fr"), {"etait": "AUXFin"})
        tags = {"a": "DET", "b": "NOUN"}
        self.assertEqual(list(context.histories(["a", "b"], tags)), [("DET", "NOUN"), ("NOUN",)])
        self.assertEqual(list(context.histories(["a", "x"], tags)), [])

    def test_grammar_does_not_override_an_ambiguous_pair(self):
        model = context.Grammar(b"", "fr")
        model.tags = {"ici": "ADV", "une": "DET"}
        model.contexts[("DET",), "ecole"]["école"] = 100
        specific = model.contexts[("ADV", "DET"), "ecole"]
        specific["école"] = 4
        self.assertEqual(model.restore(["ici", "une"], "ecole"), "école")
        specific["ecole"] = 1
        self.assertIsNone(model.restore(["ici", "une"], "ecole"))
        specific["école"] = 49
        self.assertEqual(model.restore(["ici", "une"], "ecole"), "école")

    def test_diversity_counts_neighbors_and_vetoes_conflicts(self):
        def model(text):
            return context.Grammar(text.encode(), "fr")

        predict = context.diverse_prediction
        repeated = "# text = une école\n" * 10
        models = {"fr": model(repeated), "en": context.Grammar(b"", "en")}
        self.assertIsNone(predict(models, "une", "ecole"))
        varied = repeated + "# text = cette école\n"
        models["fr"] = model(varied)
        self.assertEqual(predict(models, "une", "ecole"), ("fr", "école", True))
        self.assertEqual(predict(models, "the", "ecole"), ("fr", "école", False))
        for prefix, word in (("", "ecole"), ("une", "Ecole"), ("une", "ECOLE")):
            self.assertIsNone(predict(models, prefix, word))
        for spelling in ("Écolé", "ecole"):
            models["fr"] = model(varied + "# text = " + spelling)
            self.assertIsNone(predict(models, "une", "ecole"))
        models["fr"] = model(varied)
        models["en"].plain.add("ecole")
        self.assertIsNone(predict(models, "une", "ecole"))

    def test_grammar_language_margin_and_guard(self):
        training = ("# text = une école\n1\tune\tun\tDET\t_\t_\t0\troot\t_\t_\n" * 5).encode()
        french = context.Grammar(training, "fr")
        english = context.Grammar(b"", "en")
        models = {"fr": french, "en": english}
        predict = context.grammar_prediction
        self.assertEqual(predict(models, "une", "ecole"), ("fr", "école", True))
        english.plain.add("ecole")
        self.assertEqual(predict(models, "une", "ecole"), ("fr", "école", False))
        self.assertIsNone(predict(models, "une", "Ecole"))
        self.assertIsNone(predict(models, "", "ecole"))
        self.assertIsNone(predict({"fr": french, "es": french}, "une", "ecole"))

    def test_switches_only_attach_plain_words_to_foreign_prefixes(self):
        samples = {"fr": [("un deux trois", "cafe", "café"), ("", "ici", "ici")],
                   "en": [("one two three", "four", "four")]}
        self.assertCountEqual(context.switch_controls(samples),
                              [("fr", "one two three", "ici", "ici"), ("en", "un deux trois", "four", "four")])
        with self.assertRaises(ValueError):
            list(context.switch_controls({"fr": [("", "ici", "ici")]}))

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
