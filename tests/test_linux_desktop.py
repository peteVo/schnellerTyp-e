# SPDX-License-Identifier: MIT
"""Probe lifetime tests. No display, input devices or live editor required."""

from pathlib import Path
import runpy
import unittest
from unittest.mock import Mock


desktop = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/verify-linux-desktop.py"))


class PauseReplayTest(unittest.TestCase):
    def test_held_key_requires_repeats_followed_by_one_space(self):
        validate = desktop["held_key_text"]
        self.assertEqual(validate({"focus": "normal", "normal": "xxx "}), "xxx ")
        for text in ("xx ", "    ", "x xx ", "xxx  ", "xxx", "other "):
            with self.subTest(text=text), self.assertRaises(RuntimeError):
                validate({"focus": "normal", "normal": text})
        for extra in ({"focus": "none"}, {"focus": "password"}, {"normalPreedit": "x"}):
            with self.subTest(extra=extra), self.assertRaises(RuntimeError):
                validate({"focus": "normal", "normal": "xxxx "} | extra)

    def test_normal_selection_and_clear_must_arrive_in_order(self):
        validate = desktop["require_qt_clear"]
        select = "scratch-normal 11 selected\n"
        clear = "scratch-normal 12 cleared\n"
        for phase in ("pause", "resume"):
            validate(select + clear, phase)
            for log in ("", clear, select, clear + select, (select + clear) * 2,
                        (select + clear).replace("normal", "source"),
                        select + "scratch-dispatch 14 erase begin\n"):
                with self.subTest(log=log, phase=phase), self.assertRaisesRegex(RuntimeError, phase):
                    validate(log, phase)


class ReplyRouteTest(unittest.TestCase):
    def test_commit_must_retire_the_complete_preedit_before_insertion(self):
        verify = desktop["require_gtk_preedit_retired"]
        part = "scratch-preedit 8 normal length=1\n"
        full = "scratch-preedit 9 normal length=3\n"
        clear = "scratch-preedit 10 normal length=0\n"
        edit = "scratch-edit 11 normal length=4 cursor=0\n"
        verify(part + full + clear + edit, 3)
        verify(clear + full + clear + clear + edit, 3)
        for trace in (edit, clear + edit, part + clear + edit, full + clear, full + edit + clear,
                      part + clear + full + clear + edit, full + clear + edit + part,
                      full + clear.replace("normal", "second") + edit):
            with self.subTest(trace=trace), self.assertRaisesRegex(RuntimeError, "preedit"):
                verify(trace, 3)

    def test_commit_can_move_focus_inside_the_edit(self):
        verify = desktop["require_gtk_commit_focus"]
        edit = "scratch-edit 11 normal length=4 cursor=0\n"
        move = "scratch-commit-focus 12 second\n"
        clear = "scratch-edit 13 normal length=0 cursor=0\n"
        verify(clear + edit + move, 4)
        for trace in (edit, move, move + edit, edit + edit + move, edit + move + edit,
                      edit + move * 2, edit + move + clear, edit + move.replace("second", "none"),
                      edit.replace("length=4", "length=3") + move):
            with self.subTest(trace=trace), self.assertRaisesRegex(RuntimeError, "focus"):
                verify(trace, 4)

    def test_nested_tab_is_cancelled_only_after_focus_moves(self):
        verify = desktop["require_cancelled_tab"]
        move = "scratch-commit-focus 12 second\n"
        for variant, route in (("serialized", "signal"), ("batched", "reply")):
            cancel = f"** Message: GTK3 async cancelled Tab via {route}\n"
            verify(move + cancel, variant)
            for log in (move, cancel, cancel + move, move + cancel * 2, move.replace("second", "none") + cancel,
                        move + cancel.replace(route, "other"), move + cancel.replace("cancelled", "forwarded"),
                        move + cancel + cancel.replace("cancelled", "returned")):
                with self.subTest(log=log), self.assertRaisesRegex(RuntimeError, "Tab"):
                    verify(log, variant)

    def test_returning_to_the_same_entry_does_not_restore_the_cancelled_tab(self):
        verify = desktop["require_cancelled_tab"]
        move = "scratch-commit-focus 12 second\n"
        back = "scratch-commit-return 13 normal\n"
        for variant, route in (("serialized", "signal"), ("batched", "reply")):
            cancel = f"** Message: GTK3 async cancelled Tab via {route}\n"
            verify(move + back + cancel, variant, returned=True)
            for log in (move + cancel, move + cancel + back, back + move + cancel,
                        move + back * 2 + cancel, move + back.replace("normal", "second") + cancel,
                        move + back + cancel.replace("cancelled", "forwarded")):
                with self.subTest(log=log), self.assertRaisesRegex(RuntimeError, "Tab"):
                    verify(log, variant, returned=True)
            with self.assertRaisesRegex(RuntimeError, "Tab"):
                verify(move + back + cancel, variant)

    def test_focus_out_commits_once_before_the_tab_response(self):
        verify = desktop["require_early_return"]
        edit = "scratch-edit 21 normal length=3 cursor=0\n"
        move = "scratch-early-focus 22 second\nscratch-early-return 23 normal\n"
        skip = "GTK3 async skipped stale commit\n"
        cancel = "GTK3 async cancelled Tab via signal\n"
        done = "GTK3 async retired Tab before finish\n"
        for variant, signals in (("serialized", skip + cancel), ("batched", "")):
            verify(edit + move + signals + done, variant)
            for log in (move + signals + done, edit + move + signals + edit + done,
                        edit + signals + done + move, edit + move + signals,
                        edit + move + signals + "GTK3 async forwarded Tab via signal\n" + done,
                        edit + move + signals + skip + done):
                with self.subTest(log=log, variant=variant), self.assertRaisesRegex(RuntimeError, "Tab"):
                    verify(log, variant)
        with self.assertRaisesRegex(RuntimeError, "Tab"):
            verify(edit + move + cancel + done, "serialized")
        # Arch f89c001. Refocus selected the local commit, so the late
        # insertion replaced it and left the final text looking correct.
        replaced = "scratch-edit 27 normal length=0 cursor=0\n" + edit
        with self.assertRaisesRegex(RuntimeError, "Tab"):
            verify(edit + move + done + replaced + "GTK3 async forwarded Tab via signal\n", "serialized")
        with self.assertRaisesRegex(RuntimeError, "Tab"):
            verify(edit + move + done + skip + cancel, "serialized")

    def test_require_the_actual_gtk_reply_path(self):
        verify = desktop["require_gtk_reply_route"]
        for variant, route, action in (("serialized", "signal", "forwarded"), ("batched", "reply", "returned")):
            preedit = f"** Message: GTK3 async preedit via {route}\n"
            commit = f"** Message: GTK3 async commit via {route}\n"
            tab = f"** Message: GTK3 async {action} Tab via {route}\n"
            navigation = tab.replace(route, "uncommitted")
            desktop["require_gtk_word_route"](preedit + commit + navigation, variant)
            with self.assertRaisesRegex(RuntimeError, "preedit and commit"):
                desktop["require_gtk_word_route"](commit + navigation, variant)
            verify(preedit + commit, variant, 0)
            verify((preedit + commit + tab) * 2, variant, 2)
            other = "signal" if route == "reply" else "reply"
            for trace in ("", preedit, commit, (preedit + commit).replace(route, other),
                          preedit + commit + commit.replace(route, other)):
                with self.subTest(trace=trace), self.assertRaisesRegex(RuntimeError, "preedit and commit"):
                    verify(trace, variant, 0)
            wrong = "returned" if action == "forwarded" else "forwarded"
            for trace in (preedit + commit, preedit + commit + tab * 3,
                          preedit + commit + tab.replace(action, wrong) * 2,
                          preedit + commit + tab * 2 + tab.replace(action, wrong)):
                with self.subTest(trace=trace), self.assertRaisesRegex(RuntimeError, "Tab callbacks"):
                    verify(trace, variant, 2)
            with self.assertRaisesRegex(RuntimeError, "preedit and commit"):
                verify(preedit + commit + tab.replace(route, "uncommitted") * 2, variant, 2)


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

    def test_gtk_source_clear_requires_one_ordered_publication(self):
        verify = desktop["require_gtk_source_clear"]
        selected = "scratch-second 11 selected\n"
        cleared = "scratch-second 12 cleared\n"
        published = "scratch-second 13 published\n"
        verify(selected + "other event\n" + cleared + published)
        for stale in ("", selected, cleared + published, selected + cleared,
                      selected + published + cleared, selected + cleared * 2 + published,
                      selected + cleared + published.replace("second", "normal")):
            with self.assertRaises(RuntimeError):
                verify(stale)

    def test_gtk_password_trace_must_be_present_and_redacted(self):
        verify = desktop["require_gtk_password_trace"]
        press = "scratch-key 12 redacted press keyval=0 code=0 state=0 send_event=0\n"
        release = press.replace("press", "release")
        verify(press + release + press + release, 2)
        for invalid in ("", press * 2, release * 2, press + release.replace("code=0", "code=42"),
                        press.replace("redacted", "second") + release,
                        press + release.replace("state=0", "state=1"),
                        press.replace("keyval=0", "keyval=999") + release):
            with self.assertRaisesRegex(RuntimeError, "redacted") as error:
                verify(press + release + invalid, 2)
            self.assertNotIn("999", str(error.exception))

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
