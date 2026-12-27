"""Summarize private GTK transition timings without printing event content."""
import math
import re
import sys
from pathlib import Path

samples = []
for line in Path(sys.argv[1]).read_text(errors="replace").splitlines():
    if not line.startswith("scratch-dispatch "):
        continue
    match = re.fullmatch(r"scratch-dispatch (\d+) (\d+) (\d+)", line)
    if not match:
        sys.exit("Invalid private GTK dispatch trace")
    queued, sent, done = map(int, match.groups())
    if not queued <= sent <= done:
        sys.exit("Out-of-order private GTK dispatch trace")
    samples.append((sent - queued, done - sent, done - queued))
if not samples:
    sys.exit("Missing private GTK dispatch samples")
print("Private GTK completions", len(samples), "microseconds p50 p95 p99 max")
for name, values in zip(("queue", "service", "total"), zip(*samples)):
    ordered = sorted(values)
    print(name, *(ordered[math.ceil(len(values) * p / 100) - 1] for p in (50, 95, 99, 100)))
