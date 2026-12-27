# SPDX-License-Identifier: MIT
"""Synthetic tests only. No PUD text required."""
from pathlib import Path
import runpy
import unittest

select = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/verify-pud.py"))["select"]


class ParallelPilotTest(unittest.TestCase):
    def test_repeat_and_prior_exclusion_before_matching(self):
        plain = ("fr", "a", 2, "one two cote", "cote")
        accented = ("fr", "b", 2, "six ten cote", "côte")
        self.assertEqual(select([plain, accented], set()), [plain, accented])
        self.assertFalse(select([plain, accented], {plain[3]}))
        duplicate = ("fr", "c", 3, "One two cote", "côté")
        self.assertFalse(select([plain, accented, duplicate], set()))

    def test_shared_source_id_used_once_across_languages(self):
        rows = [("fr", "a", 2, "one two cote", "cote"), ("fr", "b", 2, "six ten cote", "côte"),
                ("es", "a", 4, "one two envio", "envio"), ("es", "c", 5, "six ten envio", "envío")]
        chosen = select(rows, set())
        self.assertEqual(len(chosen), 2)
        self.assertEqual(len({row[1] for row in chosen}), 2)
        self.assertEqual(select(rows[::-1], set()), chosen)


if __name__ == "__main__":
    unittest.main()
