# SPDX-License-Identifier: MIT
"""Check the locked inputs without running or training a selector."""

from pathlib import Path
import runpy
import unittest


ROOT = Path(__file__).resolve().parents[1]
QUALITY = ROOT / "tests/quality"
verifier = runpy.run_path(str(ROOT / "tools/verify-automatic-quality.py"))


def inputs(path):
    for line in path.read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#"):
            category, raw, expected = line.split("\t")
            if not raw or not expected or (raw != expected) != (category == "positive"):
                raise ValueError(f"{path.name} has an invalid {category} row")
            yield raw


class FrozenInputsTest(unittest.TestCase):
    def test_manifest_and_daily_coverage(self):
        cases = verifier["verified_cases"](QUALITY)
        self.assertGreaterEqual(len(cases), 54)
        self.assertEqual(len(cases), len({path for _, path, _ in cases}))
        daily = [(mode, counts) for mode, path, counts in cases if path.name.startswith("daily-")]
        self.assertCountEqual([mode for mode, _ in daily], verifier["PROFILES"])
        for mode, counts in daily:
            with self.subTest(mode=mode):
                for count, minimum in zip(counts, (150, 150, 50, 30, 30), strict=True):
                    self.assertGreaterEqual(int(count), minimum)

    def test_daily_inputs_do_not_repeat_earlier_scenarios(self):
        # Different profiles intentionally reuse literals and mixed passages.
        daily = set(QUALITY.glob("daily-*.tsv"))
        earlier = {raw for path in set(QUALITY.glob("*.tsv")) - daily for raw in inputs(path)}
        for path in daily:
            with self.subTest(path=path.name):
                rows = list(inputs(path))
                self.assertEqual(len(rows), len(set(rows)))
                self.assertFalse(earlier.intersection(rows))


if __name__ == "__main__":
    unittest.main()
