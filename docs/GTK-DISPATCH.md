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

The pinned source is [fcitx5-gtk 5.1.8](https://github.com/fcitx/fcitx5-gtk/tree/ecd41935f2dbc2afbd6854dcd786234ecde60c35).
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

This is a test prototype. Its queue limit aborts the scratch process.
Production work still needs bounded overload handling, nested signal
and disconnect coverage, review of cancellation for non-key signals,
latency evidence and a supported frontend distribution path. A zero-fuzz
dry run against [upstream 078d30f](https://github.com/fcitx/fcitx5-gtk/tree/078d30fd7949b0e2f48e1187e9dea51711c8d4fb)
shows the patch still applies. That revision was not run. Do not distribute
the private module or claim GTK 4, real-device or supported desktop acceptance.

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
