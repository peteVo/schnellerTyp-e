# SPDX-License-Identifier: MIT
"""Probe lifetime tests. No display, input devices or live editor required."""

from pathlib import Path
import runpy
import unittest
from unittest.mock import Mock


desktop = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/verify-linux-desktop.py"))


class EditorLifetimeTest(unittest.TestCase):
    def test_scratch_services_must_still_be_running(self):
        sway, fcitx = Mock(), Mock()
        sway.poll.return_value = fcitx.poll.return_value = None
        desktop["require_desktop"](sway, fcitx)
        for process, name in ((sway, "sway"), (fcitx, "fcitx5")):
            for status in (0, -11):
                with self.subTest(name=name, status=status):
                    process.poll.return_value = status
                    with self.assertRaisesRegex(RuntimeError, f"{name} exited with status {status}"):
                        desktop["require_desktop"](sway, fcitx)
            process.poll.return_value = None

    def test_password_transition_requires_confirmed_clear_and_focus(self):
        cleared = {"focus": "password", "second": "", "password": ""}
        desktop["require_empty_password"](cleared)
        for stale in ({"focus": "none"}, {"focus": "second"}, {"second": "x"}, {"password": "x"}):
            with self.subTest(stale=stale), self.assertRaises(RuntimeError):
                desktop["require_empty_password"](cleared | stale)
        with self.assertRaises(RuntimeError):
            desktop["require_empty_password"]({"focus": "password"})

    def test_running_editor(self):
        process, path = Mock(), Mock()
        process.poll.return_value = None
        path.read_text.return_value = '{"focus": "normal"}'
        self.assertEqual(desktop["editor_snapshot"](process, "qt-wayland", path), {"focus": "normal"})

    def test_exit_before_input_or_snapshot(self):
        process, path = Mock(), Mock()
        for status in (0, -6):
            with self.subTest(status=status):
                process.poll.return_value = status
                with self.assertRaisesRegex(RuntimeError, f"status {status}"):
                    desktop["require_editor"](process, "qt-wayland")
                with self.assertRaisesRegex(RuntimeError, "qt-wayland.log"):
                    desktop["editor_snapshot"](process, "qt-wayland", path)
                path.read_text.assert_not_called()

    def test_exit_during_matching_read_stops_wait(self):
        process, path = Mock(), Mock()
        process.poll.side_effect = [None, -6]
        path.read_text.return_value = '{"normal": "expected"}'
        with self.assertRaisesRegex(RuntimeError, "qt-wayland scratch editor exited with status -6"):
            desktop["wait_for"](lambda: desktop["editor_snapshot"](process, "qt-wayland", path),
                                lambda state: state["normal"] == "expected")
        path.read_text.assert_called_once_with()


if __name__ == "__main__":
    unittest.main()
