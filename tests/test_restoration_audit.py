# SPDX-License-Identifier: MIT
"""Offline controls for the causal restoration audit."""
from collections import defaultdict
from pathlib import Path
import runpy
import unittest


audit = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/audit-restoration.py"))


class RestorationAuditTest(unittest.TestCase):
    def test_same_prefix_through_space_but_not_escape(self):
        def key(text, escape=False):
            return audit["boundary"](text, audit["tokens"](text)[1], escape)
        self.assertEqual(key("une ecole"), key("une ecole demain"))
        self.assertNotEqual(key("une ecole"), key("une ecole", True))
        self.assertEqual(key("une ecole demain"), key("une ecole ici", True))
        self.assertNotEqual(key("une ecole"), key("une ecole.fr"))

    def test_competing_labels_precede_lexical_classification(self):
        forms = {("fr", ""): {"cote": (500, [("côté", 480), ("côte", 450)])}}
        def classify(target, actual="cote", conflict=False):
            return audit["reason"](forms, "auto-fr-en", "cote", target, actual, conflict)
        self.assertEqual(classify("côté", conflict=True), "conflict")
        self.assertEqual(classify("côté"), "abstain-top")
        self.assertEqual(classify("côte"), "abstain-second")
        self.assertEqual(classify("coté"), "absent")
        self.assertEqual(classify("côte", "côté"), "wrong-choice")
        self.assertEqual(classify("cote", "côté"), "extra-edit")

    def test_model_requires_a_margin_and_enabled_language(self):
        tables = {("fr", ""): {"cote": (500, [("côté", 480), ("côte", 450)])}, ("es", ""): {}}
        weights = {"fr": defaultdict(float), "es": defaultdict(float)}
        def choose(enabled=("fr",), history=("une",)):
            return audit["propose"](tables, weights, enabled, history, "cote")
        self.assertEqual(choose(), "cote")
        first, second = audit["options"](tables["fr", ""], ["une"], "cote")
        weights["fr"][first[1][0]] = 6
        self.assertEqual(choose(), "côté")
        self.assertEqual(choose(("es",)), "cote")
        self.assertEqual(choose(history=()), "cote")
        weights["fr"][second[1][0]] = 5
        self.assertEqual(choose(), "cote")


if __name__ == "__main__":
    unittest.main()
