# SPDX-License-Identifier: MIT
"""Probe lifetime tests. No display, input devices or live editor required."""

from pathlib import Path
import runpy
import unittest
from unittest.mock import Mock


desktop = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/verify-linux-desktop.py"))


class AsyncDispatchTest(unittest.TestCase):
    def test_interruption_requires_pending_then_detached_error_and_clean_fields(self):
        check = desktop["require_interruption"]
        trace = "fault submitted\nfault waiting\nfault disconnected\nfault reply detached error\n"
        state = dict(focus="second", normal="7 hôm ", second="", normalPreedit="", password="")
        check(trace, state)
        for invalid in (trace.replace("waiting", "submitted"), trace.replace("error", "result"),
                        trace.replace("detached", "active"), trace + "fault destination preedit\n",
                        trace + "fault destination edit\n", trace + "fault submitted\n"):
            with self.assertRaises(RuntimeError):
                check(invalid, state)
        for key in state:
            with self.assertRaises(RuntimeError):
                check(trace, {**state, key: "unexpected"})

    def test_reconnect_append_requires_preserved_text_and_collapsed_end_caret(self):
        ready = desktop["source_ready_for_append"]
        state = dict(focus="normal", normal="7 hôm ", second="tôi ", password="",
                     normalPreedit="", cursor=6, normalSelection=0)
        self.assertTrue(ready(state))
        self.assertFalse(ready(dict(state, normalSelection=6)))
        self.assertFalse(ready(dict(state, cursor=0)))
        for field in ("focus", "normal", "second", "password", "normalPreedit"):
            with self.assertRaises(RuntimeError):
                ready({**state, field: "unexpected"})

    def test_transition_uses_native_mode_and_checks_readback(self):
        modes = [row[0] for row in desktop["GTK_TRANSITIONS"]]
        self.assertEqual(modes[:2], ["Spanish", "Automatic"])
        verify = desktop["require_confirmed_mode"]
        for mode in modes:
            reply = f"(<{{'Mode': <'{mode}'>, 'Method': <'Telex'>}}>, [])"
            verify(reply, mode, "Telex")
            with self.assertRaises(RuntimeError):
                verify(reply, mode, "VNI")
        for stale in ("()", "(<{'Mode': <'Spanish'>, 'Method': <'Telex'>}>, [('Mode', <'Automatic'>)])"):
            with self.assertRaises(RuntimeError):
                verify(stale, "Automatic", "Telex")

    def test_transition_rejects_stale_preedit_wrong_focus_and_other_fields(self):
        verify = desktop["require_transition_state"]
        clean = {"focus": "normal", "normal": "hôm ", "normalPreedit": "", "second": "", "password": ""}
        verify(clean, "hôm ")
        for field, value in (("focus", "second"), ("normal", "hhôm "), ("normalPreedit", "h"),
                             ("second", "h"), ("password", "h")):
            with self.subTest(field=field), self.assertRaises(RuntimeError):
                verify(clean | {field: value}, "hôm ")

    def test_failure_summary_omits_keys_other_fields_and_payloads(self):
        trace = ("scratch-key 1 normal press keyval=55\n"
                 "scratch-preedit 2 normal length=1 payload\n"
                 "scratch-edit 3 second length=8\n"
                 "scratch-selection 4 normal start=0 end=12\n"
                 "scratch-edit 5 normal length=0 cursor=0\n")
        summary = desktop["replacement_callbacks"]
        self.assertEqual(summary(trace), "2 preedit length=1 | 4 selection start=0 | 5 edit length=0")
        self.assertEqual(len(summary(trace * 20).split(" | ")), 32)

    def test_recorded_backspace_boundary(self):
        # VERIFICATION.md, GTK selection and preedit order. Retain the
        # editor callbacks only, with their original monotonic timestamps.
        installed = ("scratch-preedit 764145407 normal length=6\n"
                     "scratch-edit 764145670 normal length=0\n"
                     "scratch-edit 764145699 normal length=6\n")
        private = ("scratch-edit 799102587 normal length=0\n"
                   "scratch-preedit 799105755 normal length=1\n")
        with self.assertRaisesRegex(RuntimeError, "before clearing"):
            desktop["require_clear_before_preedit"](installed)
        desktop["require_clear_before_preedit"](private)

    def test_all_backspace_replay_positions(self):
        # One unhandled Backspace followed by the six letters queued
        # before @. FIFO replies alone leave seven possible positions for
        # the editor clear. Model a reset that commits pending preedit.
        for before_clear in range(7):
            with self.subTest(before_clear=before_clear):
                events = [f"preedit 1 normal length={i}" for i in range(1, 7)]
                replay = ["edit 1 normal length=0"]
                if before_clear:
                    replay.append(f"edit 1 normal length={before_clear}")
                events[before_clear:before_clear] = replay
                trace = "".join(f"scratch-{event}\n" for event in events)
                check = desktop["require_clear_before_preedit"]
                if before_clear:
                    with self.assertRaisesRegex(RuntimeError, "before clearing"):
                        check(trace, expected_length=6)
                else:
                    check(trace, expected_length=6)


class ReplacementOrderTest(unittest.TestCase):
    clear = "scratch-edit 21 normal length=0 cursor=0\n"
    compose = "scratch-preedit 22 normal length=1\n"
    select = "scratch-selection 20 normal start=0 end=0\n"
    commit = "scratch-edit 23 normal length=4 cursor=0\n"

    def test_selection_before_one_replacement(self):
        desktop["require_selected_replacement"](self.select + self.compose + self.clear + self.commit, 4)

    def test_final_length_cannot_hide_late_selection(self):
        for prefix in ("", self.select.replace("normal", "second"), self.select.replace("start=0", "start=14")):
            with self.subTest(prefix=prefix), self.assertRaisesRegex(RuntimeError, "before the selection"):
                desktop["require_selected_replacement"](prefix + self.compose + self.select + self.commit, 4)

    def test_selection_requires_one_complete_insertion(self):
        for edits in ("", self.commit * 2, self.commit + self.clear, self.commit.replace("length=4", "length=7"),
                      self.commit.replace("length=4", "length=17") + self.clear + self.commit):
            with self.subTest(edits=edits), self.assertRaisesRegex(RuntimeError, "single GTK replacement"):
                desktop["require_selected_replacement"](self.select + self.compose + edits, 4)
        with self.assertRaisesRegex(RuntimeError, "before composing"):
            desktop["require_selected_replacement"](self.select + self.commit, 4)
        with self.assertRaisesRegex(RuntimeError, "restarted"):
            desktop["require_selected_replacement"](self.select + self.compose + self.commit + self.compose, 4)

    def test_clear_precedes_new_word(self):
        desktop["require_clear_before_preedit"](
            "scratch-preedit 20 normal length=0\n" + self.clear + self.compose
            + "scratch-edit 23 normal length=7 cursor=0\n")

    def test_late_clear_fails_even_if_the_final_text_matches(self):
        with self.assertRaisesRegex(RuntimeError, "before clearing"):
            desktop["require_clear_before_preedit"](self.compose + self.clear + self.compose)

    def test_address_cannot_restart_without_an_empty_notification(self):
        trace = (self.clear + "scratch-preedit 21 normal length=7\n"
                 + self.compose + "scratch-preedit 24 normal length=18\n")
        with self.assertRaisesRegex(RuntimeError, "ended at 7"):
            desktop["require_clear_before_preedit"](trace, expected_length=18)

    def test_address_can_arrive_in_batches(self):
        desktop["require_clear_before_preedit"](
            self.clear + self.compose + "scratch-preedit 23 normal length=7\n"
            "scratch-preedit 24 normal length=18\nscratch-preedit 25 normal length=0\n",
            expected_length=18)

    def test_reset_or_commit_after_at_cannot_be_hidden_by_the_next_word(self):
        for event in ("scratch-preedit 24 normal length=0", "scratch-edit 24 normal length=7 cursor=7"):
            trace = (self.clear + self.compose + "scratch-preedit 23 normal length=7\n"
                     + event + "\nscratch-preedit 25 normal length=18\n")
            with self.subTest(event=event), self.assertRaisesRegex(RuntimeError, "ended at 7 of 18"):
                desktop["require_clear_before_preedit"](trace, expected_length=18)

    def test_truncated_trace_is_not_a_complete_address(self):
        with self.assertRaisesRegex(RuntimeError, "ended at 1 of 18"):
            desktop["require_clear_before_preedit"](self.clear + self.compose, expected_length=18)

    def test_nonempty_edit_is_not_a_clear(self):
        with self.assertRaisesRegex(RuntimeError, "inserted text"):
            desktop["require_clear_before_preedit"]("scratch-edit 20 normal length=4\n" + self.compose)

    def test_require_both_callbacks_in_the_same_field(self):
        for trace in ("", self.clear, self.clear.replace("normal", "second") + self.compose,
                      self.clear + self.compose.replace("length=1", "length=0")):
            with self.subTest(trace=trace), self.assertRaises(RuntimeError):
                desktop["require_clear_before_preedit"](trace)


class EditorLifetimeTest(unittest.TestCase):
    def test_tab_only_after_verified_clear(self):
        cleared = {"focus": "second", "second": "", "password": ""}
        ready = cleared | {"focus": "password"}
        key = Mock()
        state = Mock(side_effect=[cleared, ready])
        desktop["enter_empty_password"](state, key)
        key.assert_called_once_with("Tab")
        self.assertEqual(state.call_count, 2)
        for stale in ({"focus": "none"}, {"focus": "password"}, {"second": "private source"},
                      {"focus": "normal"}, {"password": "private dummy"}):
            key.reset_mock()
            with self.subTest(stale=stale), self.assertRaisesRegex(RuntimeError, "before Tab") as error:
                desktop["enter_empty_password"](Mock(return_value=cleared | stale), key)
            self.assertNotIn("private", str(error.exception))
            key.assert_not_called()

    def test_failed_tab_does_not_accept_stale_source(self):
        key = Mock()
        stale = Mock(return_value={"focus": "second", "second": "", "password": ""})
        with self.assertRaisesRegex(RuntimeError, "focus=second"):
            desktop["enter_empty_password"](stale, key)
        key.assert_called_once_with("Tab")
        self.assertEqual(stale.call_count, 2)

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

    def test_password_transition_reports_only_focus_and_clear_flags(self):
        state = {"focus": "second", "second": "private source", "password": ""}
        with self.assertRaisesRegex(RuntimeError, "focus=second second_empty=False password_empty=True") as result:
            desktop["require_empty_password"](state)
        self.assertNotIn("private source", str(result.exception))
        with self.assertRaisesRegex(RuntimeError, "focus=unknown second_empty=True password_empty=False") as result:
            desktop["require_empty_password"]({"focus": "private focus", "second": "", "password": "private input"})
        self.assertNotIn("private", str(result.exception))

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
