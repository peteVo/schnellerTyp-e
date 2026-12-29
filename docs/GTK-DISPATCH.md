# R10 private GTK 3 delivery comparison

Use an unprivileged disposable Linux job with the dependencies in
[linux-input-method](../.github/workflows/build.yml). No host keyboard
hook, service restart, global synchronization option or persistent
installation is needed. Run from the repo root. Supply the separate
fcitx5-gtk source location already used by that job.

```sh
cmake -S . -B build -G Ninja -DCMAKE_INSTALL_PREFIX=/usr \
  -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_FCITX5=ON \
  -DSCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES=ON -DSCHNELLERTYPE_WERROR=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
python3 tools/verify-linux-desktop.py --build-dir build --clients gtk-wayland \
  --trace-input --gtk-delivery-backlog --gtk-delivery-repeats 3 \
  --gtk-transitions --key-delay-ms 5
```

The last command stages the addon under build/stage. The installed
component in this comparison is the GTK input module. The probe opens
a private D-Bus session with headless Sway, a private Fcitx daemon and a
disposable GTK editor. Only that editor is suspended while the private
Wayland keyboard queues Ctrl+A, Backspace and the complete replacement.
The final delimiter is part of the same burst. A compositor acknowledgement
does not mean the editor has acted. Stop if the target or focus is uncertain.

## Compare modules

Ubuntu uses [fcitx5-gtk 5.1.8](https://github.com/fcitx/fcitx5-gtk/tree/ecd41935f2dbc2afbd6854dcd786234ecde60c35).
Use the two commands independently so a failed installed test does not
prevent inspection of either log.

```sh
bash tools/verify-gtk-order.sh build build/fcitx5-gtk-src upstream
bash tools/verify-gtk-order.sh build build/fcitx5-gtk-src serialized
```

The serialized comparison also runs the installed transition baseline
first. A failure there keeps the combined command red even if every
private case passes. Check each labeled block. Look for confirmation
that the scratch process mapped the private module. Never point a system
GTK cache or a real application at the comparison module.

For each mode, wait for a committed numeric marker. Check the exact
address, Vietnamese word, French sentence or European language switch,
zero leftover preedit and empty neighboring fields. Require field deletion
before the first replacement preedit and an uninterrupted preedit through
the full address. The separate Tab test verifies a commit, focus transfer,
independent typing in the destination and an unchanged source upon return.
Run-specific traces stay under build/desktop-verification-*. Compare
monotonic timestamps only within one scratch process.

## Why this belongs at the frontend boundary

The [unhandled reply](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/gtk3/fcitximcontext.cpp#L630-L641)
and ForwardKey paths enqueue events in GDK. A later request can update
preedit before GTK handles the earlier shortcut. GTK reset can then
commit a partial replacement. Sending the shortcut again in the addon
has no editor acknowledgement and risks a second delivery.

The private module holds one request active across both reply routes
until GTK returns, including synchronous reset callbacks. Rebinding or
losing focus detaches the old owner and discards cached window events.
The finishing pointer keeps a nested focus change from admitting a new
request until signal dispatch returns. A late forwarded event from the
old batch must not be posted into the new focus.

## Private boundary checks

Arch uses [078d30f](https://github.com/fcitx/fcitx5-gtk/tree/078d30fd7949b0e2f48e1187e9dea51711c8d4fb).
Both scratch builds retain upstream licenses and apply the same zero-fuzz
patch to a temporary archive. Neither module is installed or shipped.
The two hosts differ, so timings cannot isolate version effects.

One active request plus 512 waiting copies is the per-context limit.
Beyond that the editor requests a bell, reports each rejected event without
its contents and consumes it. The comparison fails on any such report.
This **loses rejected input**, potentially just one half of a press/release.
GTK's boolean filter and snooper have no defer-and-retry result. Returning
false would allow the newest key to overtake accepted work. A lossless
design needs producer flow control before GTK dispatch.

GClient emits connected on replacement. Detach before initializing that
connection, even when the client pointer is unchanged. The active reply
owns its weak reference and copy until callback return. A detached batch
cannot begin another commit, preedit, deletion, forward or focus-out
notification. Signal arguments stay borrowed. This cannot retract an
already running handler or attribute independent signals outside a batch.
The [finish API](https://github.com/fcitx/fcitx5-gtk/blob/ecd41935f2dbc2afbd6854dcd786234ecde60c35/fcitx-gclient/fcitxgclient.c#L645-L656)
also maps transport errors to false. Without a distinct delivery outcome
and generation token, exactly-once disconnect recovery remains open.

The display-free test compiles extracted helpers and the reply body with
stand-ins for nested delivery and an invalidated or replaced connection.
It does not kill a live daemon. Transition traces measure monotonic time
from queue entry through submission to callback completion including GTK
delivery, excluding canceled requests. Require nonnegative intervals and
no overlapping submissions per context. These are scratch measurements,
not physical latency or core benchmark results. GTK 4, real devices and a
supported deployment path remain open.

## Results at a55efcf

| Scratch job | Native tests | Installed full address | Private serialized GTK | Ordered transitions |
| --- | ---: | --- | ---: | ---: |
| [Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52081336860/job/161038561928) | 21/21 | extra prefix | 231 passes | 12/12 |
| [Ubuntu PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52081344526/job/161038585573) | 21/21 | extra prefix | 231 passes | 12/12 |
| [Arch push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52081336860/job/161038561889) | 21/21 | extra prefix | 231 passes | 12/12 |
| [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52081344526/job/161038585560) | 21/21 | extra prefix | 231 passes | 12/12 |

Every installed run began composing before the clear and failed on
the first transition, so no later installed transition is counted.
Both unmodified private upstream runs on Ubuntu failed that case too.
In the separate Spanish clear test both installed Ubuntu runs lost
the initial word and left the address starting with the at sign.
Both workflows passed six of eight jobs. Arch built the package but
failed the installed editor check. The test script preserves that
failure even when its later private comparison succeeds.

The Arch push reached preedit length 15 at 234426563 µs, before selection
at 234426749. The installed result duplicated the first 15 address
characters. In the private process selection arrived at 238265151,
the field cleared at 238269029, reset ran at 238269050 with 39 events
still queued, then preedit began at 238271928. In the Ubuntu push
private process the corresponding times were 873095314, 873098448,
873098461 and 873100906. These are ordering observations, not timings
to encode as sleeps.

Each private run also dispatched six forwarded Tab presses inline.
The mode change is now confirmed via GetConfig before sending input.
The earlier d0905db prototype exposed a probe error in the second
transition. Fcitx expects Automatic and Spanish as enum labels. Sending
settings IDs could silently leave the old mode active. The corrected
runs supersede those private transition results. Real desktop acceptance
and the production frontend decision remain open.

## Results at 879a154

At `879a154c644e857a1481d33f86495e0d137228a9` each job passed 21/21
native tests and 231 private GTK checks including 12 ordered transitions
and six inline forwarded Tab presses. No rejection or overlapping submission
was reported. Each installed comparison failed the Spanish address test
with duplicated text and preedit before deletion. The unmodified Ubuntu
upstream control also failed. Both workflows finished with 6/8 jobs green.

Private transition completions only, in microseconds. Total percentiles
come from per-event sums. A completion can be a press or a release.
These samples include a synthetic backlog, not display or device latency.

| Job | Upstream | Samples | Queue p95 | Service p95 | Total p50 | Total p95 | Total p99 | Total max |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| [Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52083896436/job/161046777880) | ecd4193 | 740 | 14848 | 1808 | 7774 | 15063 | 17250 | 17936 |
| [Ubuntu PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52083900608/job/161046791203) | ecd4193 | 740 | 31486 | 3617 | 14206 | 31723 | 34474 | 35466 |
| [Arch push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52083896436/job/161046777982) | 078d30f | 740 | 14523 | 1796 | 7537 | 14652 | 16333 | 16940 |
| [Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52083900608/job/161046791317) | 078d30f | 744 | 23680 | 2814 | 10768 | 23996 | 34869 | 74488 |

Queueing dominates typical backlog delays. The longest Arch PR service
interval alone took 74144 microseconds. No live daemon interruption,
forced saturation or nested main loop was part of the desktop replay.
Those results cannot establish lossless admission or recovery.

## Disposable daemon interruption

Use the build above with either pinned source and run
`bash tools/verify-gtk-order.sh build build/fcitx5-gtk-src disconnect`.
This selects only the private module and scratch client. The regular
serialized matrix also includes this test. The probe requires a private
session bus, headless compositor, mapped module and a daemon child whose
PID owns the controller. It never looks up a process by name to signal it.

1. Kill the idle child. Require loss of bus ownership and proxy cleanup.
   Send only the dummy literal `7 ` to the still focused field. Require
   exactly one literal and no submission. Restart, confirm a new focused
   connection and verify `hoom ` produces `hôm ` with ten completed events.
2. Stop the child and confirm the stopped state before sending `x`.
   Require one submitted press and a waiting release. Tell the scratch
   editor to move focus directly, without a Tab through the stopped daemon.
   Once focus has moved, kill the child. Require a detached error callback,
   no destination preedit or edit before independent input and no retry.
3. Restart, reconfirm controller ownership and mode. Check `tôi ` in the
   second field, return and compose again in the first. Compare both fields.

The pinned GClient sources have identical SHA-256
`dd3a60011900970863683debb0cda7308d2f85b5e97d0ea9ba2676237aeb2b62`.
Their async callback passes through the GDBus result. The private module
checks for GTask errors before interpreting false as unhandled and cancels
on unknown result types. This is implementation-specific. A task error
cannot establish whether a running server committed before losing a reply.
Stopping before submission guarantees this server cannot process the press.
Discarding it and its queued release intentionally loses input.

The per-process synchronous control in [verification](../VERIFICATION.md)
blocks the GTK caller and avoids this local backlog, but leaves producer
queues outside its control. Both pinned synchronous paths discard the D-Bus
error, return false on failure and can block GTK through a timeout. Neither
provides safe replay. A supported solution needs admission control before
dispatch, connection and focus generations on signals, distinct unhandled
and unknown outcomes, and durable request acknowledgements or deduplication
if retries are allowed. No global configuration change is proposed.

### Hosted interruption results at f53a083

[Arch push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52086405512/job/161054767603),
[Arch PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52086411622/job/161054787085),
[Ubuntu push](https://github.com/peteVo/schnellerTyp-e/actions/runs/52086405512/job/161054767912)
and [Ubuntu PR](https://github.com/peteVo/schnellerTyp-e/actions/runs/52086411622/job/161054786799)
all passed 21 native tests and the separate 231 private dispatch checks.
Both workflows passed six of eight jobs. Installed delivery remained red.

All four new fault runs verified the offline literal, first restart,
pending press and queued release, focus transfer, detached task error,
second restart and clean destination before independent typing. Each
produced `tôi ` in the destination while preserving `7 hôm ` in the source.
No stale edit was observed in this sequence. The interrupted press was
lost and its release canceled. This does not cover a server that commits
before dying or a reply delivered after a new connection becomes active.

**All four failed the final append.** Shift+Tab returned to the first
field and the next input left `hôm ` instead of `7 hôm hôm `. The hosted
snapshot only measured selection after the edit. In a disposable local
GTK 3.24.49 editor with two GtkEntry fields, the simple IM context and a
private dummy X display, moving focus backward selected positions 0–6
with cursor 6. Direct GDK input to that entry reproduced replacement.
Sending End with its mapped hardware code collapsed the selection to
zero, left cursor 6, passed the new source readiness check and produced
the exact append with the second field unchanged. The corrected harness
now checks both fields before End and waits for that insertion point.
Only the local GTK test and Python regression covered this correction.
Repeat the disconnect-only command on the next native run before
claiming complete reconnect coverage.

### Corrected append at ead0d6e

Local disposable Debian 13, GTK 3.24.49, Fcitx 5.1.12 and headless Sway
1.10.1. Both ecd4193 and 078d30f passed all seven disconnect assertions.
Each logged a selection length of six on return, then a collapsed End
caret, exact source append and unchanged destination. The first used
the serialized private module and the disconnect environment from the
script directly, the second ran the disconnect command above. The local
build included the GCC 14 preview-only erase change. No installed replay.
One press lost and one release canceled per interruption remain expected.

### Supported addon boundary at 3245717

The [Arch installed trace](https://github.com/peteVo/schnellerTyp-e/actions/runs/52123052836/job/161172169457)
shows a more severe ordering than the partial prefix above. At 439724698 µs
preedit reached 18 characters. At 439724816 the field reached 25, then
selection started at zero at 439724965 and the field emptied at 439725365.
The final field was empty. Suppressing intermediate preedit alone would
still allow the delimiter commit to precede the pending clear.

In [GTK 3 at 078d30f](https://github.com/fcitx/fcitx5-gtk/blob/078d30fd7949b0e2f48e1187e9dea51711c8d4fb/gtk3/fcitximcontext.cpp#L630-L641)
both the unhandled reply and the forward path (line 1304) post GDK events.
Fcitx 5.1.12 inputcontext.h lines 160–193 expose surrounding text updates,
commit with a cursor *after* insertion, range deletion and forwarding.
None takes an expected editor revision or acknowledges an earlier shortcut.
Lines 213–234 reserve event blocking for the frontend. Even a surrounding
text change cannot identify a specific Ctrl+A or an already empty field.
Deleting from a snapshot could affect another selection. A supported
frontend needs to complete earlier GTK dispatch before admitting the next
request and invalidate outstanding work on focus loss. A separate delivery
outcome is still required for transport interruption. Keep the installed
test and the disconnect requirements unchanged.

## Separate Qt Wayland abort diagnostic (opt in)

For a disposable Ubuntu 24.04 runner with the Linux input-method job's
desktop dependencies, Python-enabled GDB and permission to debug its own
child, use a local RelWithDebInfo build. Matching local debug symbols for
Qt Wayland, libwayland-client, libc and Fcitx Qt improve attribution.
Do not change ptrace policy, global core handling or keyboard settings.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_INSTALL_PREFIX=/usr -DSCHNELLERTYPE_BUILD_APP=OFF \
  -DSCHNELLERTYPE_BUILD_FCITX5=ON -DSCHNELLERTYPE_WERROR=ON \
  -DSCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES=ON
cmake --build build --parallel 2
ST_TEST_QT_GDB=1 python3 -m unittest discover -s tests -p test_qt_crash_stack.py
python3 tools/verify-linux-desktop.py --build-dir build --clients qt-wayland \
  --standalone --automatic-profiles --trace-input --qt-crash-stack
```

This standalone diagnostic changes timing. Keep the ordinary client gate
and its first failure. No automatic retry. Only the harness's own Qt probe
runs under GDB. The reported PID is the editor, not GDB. Inspect
`qt-wayland.log` in the printed scratch directory alongside `input-trace.json`,
`context.json`, `results.json` and the private Sway and Fcitx logs. The
debugger replaces the editor console log with the PID and confirmed exit
outcome. It forwards signal stops to the probe and keeps one provisional
stack in memory. Only a matching fatal termination publishes that stack
with its monotonic time. Handled signals leave no log entry. The stopped
thread comes first, up to 12 threads and 40 frames each. Only module
basenames, symbol prefixes and line numbers are retained. A question
mark or line 0 means information is unavailable. No debugger arguments,
locals, memory, raw console or core dump are collected. The existing
trace is synthetic. Never point this at user applications or profiles.
A fatal SIGABRT yields debugger exit 134 and editor status -6. An ordinary
exit 134 remains 134. Preserve that failure even if a valid snapshot remains.
A missing or inconsistent outcome or a debugger shutdown timeout leaves
the editor result unconfirmed and fails the diagnostic run.
