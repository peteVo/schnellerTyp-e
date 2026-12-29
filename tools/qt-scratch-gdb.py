# SPDX-License-Identifier: MIT
"""GDB command file used only by verify-linux-desktop's Qt Wayland probe."""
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
        gdb.execute("continue")
        if not stops:
            return int(gdb.parse_and_eval("$_exitcode"))
        event = stops[0]
        if not isinstance(event, gdb.SignalEvent):
            report.write("unexpected debugger stop\n")
            return 1
        signum = signal.Signals[event.stop_signal]
        print(f"{signum.name} status={-signum.value} monotonic_us={time.monotonic_ns() // 1000}",
              file=report, flush=True)
        try:
            stacks(report, child)
        except Exception:
            report.write("stack unavailable\n")
        return 128 + signum.value


gdb.execute(f"quit {run()}")
