# SPDX-License-Identifier: MIT
"""GDB command file used only by verify-linux-desktop's Qt Wayland probe."""
import io
import os
import re
import signal
import time

import gdb


def symbol(value):
    # Never render arguments, locals, addresses, source paths or template values.
    name = (value or "").split("(", 1)[0].split("<", 1)[0][:96]
    return name if re.fullmatch(r"[A-Za-z_~][A-Za-z0-9_:~.]*", name) else "?"


def stacks(report, child):
    first = gdb.selected_thread()
    threads = sorted(child.threads(), key=lambda thread: thread.num != first.num)
    report.write(f"threads={len(threads)} limits=12x40\n")
    for number, thread in enumerate(threads[:12]):
        report.write(f"thread {number}" + (" (stopped)" if not number else "") + "\n")
        try:
            thread.switch()
            frame = gdb.newest_frame()
            for depth in range(40):
                if frame is None:
                    break
                module = os.path.basename(gdb.solib_name(frame.pc()) or "probe")
                line = frame.find_sal().line
                report.write(f"#{depth} {symbol(module)} {symbol(frame.name())} line={line}\n")
                frame = frame.older()
        except gdb.error:
            report.write("unwind unavailable\n")


def run():
    # starti stops before probe initialization. Keep the actual compositor PID.
    child = gdb.selected_inferior()
    if not child.pid:
        return 1
    stops = []
    gdb.events.stop.connect(stops.append)
    with open(os.environ["ST_QT_REPORT"], "x", encoding="ascii") as report:
        print(f"pid={child.pid}", file=report, flush=True)
        # A stop precedes delivery. Retain only the latest candidate in
        # memory and publish it only if that signal terminates the probe.
        pending = None
        command = "continue"
        while child.pid:
            stops.clear()
            gdb.execute(command)
            if not child.pid:
                break
            if not stops or not isinstance(stops[-1], gdb.SignalEvent):
                return 1
            pending = stops[-1].stop_signal
            when = time.monotonic_ns() // 1000
            trace = io.StringIO()
            try:
                stacks(trace, child)
            except Exception:
                trace.write("stack unavailable\n")
            command = f"signal {pending}"

        fatal = gdb.parse_and_eval("$_exitsignal")
        if fatal.type.code == gdb.TYPE_CODE_VOID:
            code = int(gdb.parse_and_eval("$_exitcode"))
            report.write(f"exit={code}\n")
            return code
        number = int(fatal)
        name = signal.Signals(number).name
        matched = pending == name
        timestamp = when if matched else time.monotonic_ns() // 1000
        report.write(f"{name} status={-number} monotonic_us={timestamp}\n")
        report.write(trace.getvalue() if matched else "stack unavailable\n")
        return 128 + number


gdb.execute(f"quit {run()}")
