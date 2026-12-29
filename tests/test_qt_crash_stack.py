# SPDX-License-Identifier: MIT
"""Opt-in debugger tests with a disposable substitute for the Qt probe."""
import os
from pathlib import Path
import runpy
import shutil
import signal
import subprocess
import tempfile
import unittest
from unittest.mock import patch

desktop = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/verify-linux-desktop.py"))


class QtStackTest(unittest.TestCase):
    def test_missing_debugger(self):
        with patch("shutil.which", return_value=None):
            with self.assertRaisesRegex(RuntimeError, "requires Python-enabled GDB"):
                desktop["start_qt_debugger"](None, None, {}, False)

    @unittest.skipUnless(os.environ.get("ST_TEST_QT_GDB") == "1" and shutil.which("cc"),
                         "requires opt-in Linux debugger fixture")
    def test_fixture(self):
        with tempfile.TemporaryDirectory(prefix="private-canary ") as directory:
            root = Path(directory)
            fixture = root / "fixture.c"
            fixture.write_text(r"""
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static void *worker(void *unused) { for (;;) pause(); }
static void deliberate_abort(const char *private_argument, int depth) {
    if (depth) deliberate_abort(private_argument, depth - 1);
    abort();
}
int main(void) {
    fprintf(stderr, "secret-canary");
    int mode = atoi(getenv("FIXTURE_MODE"));
    if (mode != 1) return mode;
    pthread_t thread;
    if (pthread_create(&thread, NULL, worker, NULL)) return 2;
    deliberate_abort("secret-canary", 55);
}
""")
            subprocess.run(["cc", "-g", "-O0", "-pthread", str(fixture), "-o",
                            str(root / "schnellertype_qt_probe")], check=True)
            for mode in (0, 23, 1):
                output = root / str(mode)
                output.mkdir()
                with desktop["start_qt_debugger"](root, output, dict(os.environ, FIXTURE_MODE=str(mode)), False) as proc:
                    status = proc.wait(timeout=15)
                    self.assertEqual(status, 128 + signal.SIGABRT if mode == 1 else mode)
                    report = proc.qt_report.read_text()
                    self.assertNotIn("canary", report)
                    self.assertNotIn("/", report)
                    self.assertLess(len(report), 100000)
                    if mode == 1:
                        self.assertRegex(report, r"deliberate_abort line=[1-9]")
                        self.assertIn("worker", report)
                        self.assertIn("#39 ", report)
                        self.assertNotIn("#40 ", report)
                        with self.assertRaisesRegex(RuntimeError, "status -6"):
                            desktop["require_editor"](proc, "qt-wayland")
                    else:
                        self.assertRegex(report, r"^pid=\d+\n$")
