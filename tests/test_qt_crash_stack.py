# SPDX-License-Identifier: MIT
"""Opt-in debugger tests with a disposable substitute for the Qt probe."""
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import Mock, patch

desktop = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/verify-linux-desktop.py"))


class QtStackTest(unittest.TestCase):
    def test_missing_debugger(self):
        with patch("shutil.which", return_value=None):
            with self.assertRaisesRegex(RuntimeError, "requires Python-enabled GDB"):
                desktop["start_qt_debugger"](None, None, {}, False)

    def test_debugger_failures_are_not_editor_crashes(self):
        with tempfile.TemporaryDirectory() as directory:
            report = Path(directory) / "report"
            process = Mock(qt_report=report)
            process.wait.return_value = 1
            with self.assertRaisesRegex(RuntimeError, "debugger startup failed"):
                desktop["finish_qt_debugger"](process)
            report.write_text("pid=123\n")
            for status in (0, 1, -6):
                process.wait.return_value = status
                with self.assertRaisesRegex(RuntimeError, "debugger failed"):
                    desktop["finish_qt_debugger"](process)
            process.wait.side_effect = subprocess.TimeoutExpired("gdb", 5)
            with self.assertRaisesRegex(RuntimeError, "debugger shutdown timed out"):
                desktop["finish_qt_debugger"](process)

    @unittest.skipUnless(os.environ.get("ST_TEST_QT_GDB") == "1" and shutil.which("cc"),
                         "requires opt-in Linux debugger fixture")
    def test_fixture(self):
        with tempfile.TemporaryDirectory(prefix="private-canary ") as directory:
            root = Path(directory)
            fixture = root / "fixture.c"
            fixture.write_text(r"""
#include <pthread.h>
#include <signal.h>
static volatile sig_atomic_t handled;
static void catch_signal(int number) { handled = number; }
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
    if (mode == 2 || mode == 3) {
        signal(SIGUSR1, catch_signal);
        raise(SIGUSR1);
        if (handled != SIGUSR1) return 42;
        if (mode == 2) return 0;
    } else if (mode != 1) return mode;
    pthread_t thread;
    if (pthread_create(&thread, NULL, worker, NULL)) return 2;
    deliberate_abort("secret-canary", 55);
}
""")
            subprocess.run(["cc", "-g", "-O0", "-pthread", str(fixture), "-o",
                            str(root / "schnellertype_qt_probe")], check=True)
            for mode, expected in ((0, 0), (23, 23), (2, 0), (1, 134), (3, 134), (134, 134)):
                output = root / str(mode)
                output.mkdir()
                with desktop["start_qt_debugger"](root, output, dict(os.environ, FIXTURE_MODE=str(mode)), False) as proc:
                    status = proc.wait(timeout=15)
                    self.assertEqual(status, expected)
                    report = proc.qt_report.read_text()
                    self.assertNotIn("canary", report)
                    self.assertNotIn("/", report)
                    self.assertLess(len(report), 100000)
                    self.assertNotIn("SIGUSR1", report)
                    if mode in (1, 3):
                        self.assertRegex(report, r"deliberate_abort line=[1-9]")
                        self.assertIn("worker", report)
                        self.assertIn("#39 ", report)
                        self.assertNotIn("#40 ", report)
                        with self.assertRaisesRegex(RuntimeError, "status -6"):
                            desktop["require_editor"](proc, "qt-wayland")
                    else:
                        self.assertEqual(desktop["qt_editor_status"](proc.qt_report, status), expected)
                        self.assertRegex(report, rf"^pid=\d+\nexit={expected}\n$")
