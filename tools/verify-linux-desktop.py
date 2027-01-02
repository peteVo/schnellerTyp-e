#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Opt-in scratch tests on an isolated headless Wayland/XWayland desktop."""
import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import re
import shlex
import select
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import urllib.request


SPANISH_TECHNICAL = "manana@example.org https://manana.test /tmp/espanol.md pinguino_2 manana42 si el tu te mas solo"


def require_desktop(sway, fcitx):
    for service, name in ((sway, "sway"), (fcitx, "fcitx5")):
        status = service.poll()
        if status is not None:
            raise RuntimeError(f"Private {name} exited with status {status}. See {name}.log")


def require_editor(process, client):
    status = process.poll()
    if status is not None:
        raise RuntimeError(f"{client} scratch editor exited with status {status}. See {client}.log")


def editor_snapshot(process, client, path):
    # A probe may leave a perfectly valid final snapshot after a crash.
    require_editor(process, client)
    snapshot = json.loads(path.read_text())
    require_editor(process, client)
    return snapshot


def wait_for(read, predicate=bool, timeout=15):
    deadline = time.monotonic() + timeout
    last = None
    while time.monotonic() < deadline:
        try:
            last = read()
            if predicate(last):
                return last
        except (OSError, ValueError, KeyError):
            pass
        time.sleep(0.05)
    raise RuntimeError(f"Timed out waiting for expected state; last observation: {last!r}")


def require_empty_password(snapshot, *, before_tab=False):
    focus = snapshot.get("focus")
    if focus not in ("normal", "second", "password", "none"):
        focus = "unknown"
    second_empty = snapshot.get("second") == ""
    password_empty = snapshot.get("password") == ""
    expected = "second" if before_tab else "password"
    if focus != expected or not second_empty or not password_empty:
        phase = "before Tab" if before_tab else "after Tab"
        raise RuntimeError(f"Scratch password transition failed {phase}: focus={focus} "
                           f"second_empty={second_empty} password_empty={password_empty}")


def enter_empty_password(state, key):
    """A compositor acknowledgement cannot establish focus or an editor clear."""
    require_empty_password(state(), before_tab=True)
    key("Tab")
    require_empty_password(state())


def require_gtk_source_clear(trace):
    """The source must publish a settled deletion before leaving the field."""
    events = re.findall(r"^scratch-second \d+ (selected|cleared|published)$", trace, re.M)
    if events != ["selected", "cleared", "published"]:
        raise RuntimeError(f"Expected GTK selection, clear and publication, observed {events}")


def require_gtk_password_trace(trace, length):
    """Require redacted presses and releases for the synthetic ASCII input."""
    counts = {"press": 0, "release": 0}
    for line in trace.splitlines():
        if not line.startswith("scratch-key "):
            continue
        match = re.fullmatch(r"scratch-key \d+ redacted (press|release) keyval=0 code=0 state=0 send_event=[01]", line)
        if not match:
            raise RuntimeError("Expected only redacted GTK events in the dummy field")
        counts[match[1]] += 1
    # The installed module can requeue events. Check exact text separately.
    if min(counts.values()) < length:
        raise RuntimeError("Incomplete redacted GTK dummy-field trace")


def held_key_text(snapshot):
    text = snapshot["normal"]
    if (snapshot.get("focus") != "normal" or snapshot.get("normalPreedit")
            or not re.fullmatch(r"x{3,} ", text)):
        raise RuntimeError("Expected held-key repeats and one space in the focused normal field")
    return text


def require_qt_clear(trace, phase):
    events = re.findall(r"^scratch-normal \d+ (selected|cleared)$", trace, re.M)
    if events != ["selected", "cleared"]:
        raise RuntimeError(f"Expected one Qt selection then clear after {phase}, observed {events}")


def require_clear_before_preedit(trace, *, expected_length=1):
    """Check editor callbacks for a single queued replacement, in delivery order."""
    cleared = False
    composing = 0
    for kind, length in re.findall(r"^scratch-(edit|preedit) \d+ normal length=(\d+)\b", trace, re.M):
        size = int(length)
        # A late reset can erase the preedit even after the selection was
        # cleared in time. Don't let a subsequent token satisfy this check.
        if composing and (kind == "edit" or not size):
            break
        if kind == "edit":
            if size:
                raise RuntimeError("GTK inserted text before the replacement preedit")
            cleared = True
        elif size:
            if not cleared:
                raise RuntimeError("GTK started replacement preedit before clearing the selection")
            composing = size
            if composing >= expected_length:
                return
    if composing:
        raise RuntimeError(f"GTK replacement preedit ended at {composing} of {expected_length} characters")
    raise RuntimeError("Missing GTK replacement preedit in the scratch trace")


def require_gtk_preedit_retired(trace, expected_length):
    """The focus callback can run before a late clear reaches the widget."""
    size = 0
    retired = inserted = False
    for kind, length in re.findall(r"^scratch-(edit|preedit) \d+ normal length=(\d+)\b", trace, re.M):
        length = int(length)
        if kind == "edit":
            if length:
                if not retired:
                    raise RuntimeError("GTK inserted text before retiring the complete preedit")
                inserted = True
            continue
        if length:
            if retired:
                raise RuntimeError("GTK restarted preedit during focus transfer")
            size = length
        elif size:
            if size != expected_length:
                raise RuntimeError(f"GTK retired preedit at {size} of {expected_length} characters")
            retired = True
    if not inserted:
        raise RuntimeError("Missing GTK insertion after preedit")


def require_gtk_commit_focus(trace, expected_length):
    """A focus change during insertion must not commit the old preedit again."""
    events = []
    for line in trace.splitlines():
        edit = re.match(r"^scratch-edit \d+ normal length=(\d+)\b", line)
        move = re.match(r"^scratch-commit-focus \d+ (\w+)$", line)
        if edit and (events or int(edit[1])):
            events.append(int(edit[1]))
        elif move:
            events.append(move[1])
    if events != [expected_length, "second"]:
        raise RuntimeError(f"Expected one insertion followed by nested focus transfer, observed {events}")


def require_cancelled_tab(trace, comparison, *, returned=False):
    """A Tab that commits into an auto-advancing field must not advance twice."""
    route = {"serialized": "signal", "batched": "reply"}[comparison]
    events = re.findall(r"^scratch-commit-(focus|return) \d+ (\w+)$|GTK3 async (\w+) Tab via (\w+)$", trace, re.M)
    expected = [("focus", "second", "", "")]
    if returned:
        expected.append(("return", "normal", "", ""))
    expected.append(("", "", "cancelled", route))
    if events != expected:
        raise RuntimeError(f"Expected nested focus before one cancelled Tab via {route}, observed {events}")


def require_early_return(trace, comparison):
    """GTK commits on focus loss before the asynchronous Tab completes."""
    events = []
    for line in trace.splitlines():
        edit = re.match(r"^scratch-edit \d+ normal length=(\d+)\b", line)
        move = re.match(r"^scratch-early-(?:focus|return) \d+ (\w+)$", line)
        callback = re.search(r"GTK3 async (skipped stale commit|retired Tab before finish|\w+ Tab via \w+)$", line)
        if edit:
            events.append(int(edit[1]))
        elif move:
            events.append(move[1])
        elif callback:
            events.append(callback[1])
    expected = [3, "second", "normal"]
    if comparison == "serialized":
        expected.extend(["skipped stale commit", "cancelled Tab via signal"])
    expected.append("retired Tab before finish")
    if events != expected:
        raise RuntimeError(f"Expected single local insertion and cancelled Tab, observed {events}")


def require_gtk_word_route(trace, comparison):
    """Verify actual signal delivery even when the daemon can decline batching."""
    route = {"serialized": "signal", "batched": "reply"}[comparison]
    callbacks = re.findall(r"GTK3 async (preedit|commit) via (\w+)$", trace, re.M)
    if set(callbacks) != {("preedit", route), ("commit", route)}:
        raise RuntimeError(f"Expected GTK preedit and commit via {route}, observed {sorted(set(callbacks))}")


def require_gtk_reply_route(trace, comparison, tabs):
    require_gtk_word_route(trace, comparison)
    route, action = {"serialized": ("signal", "forwarded Tab"), "batched": ("reply", "returned Tab")}[comparison]
    observed = re.findall(r"GTK3 async (forwarded Tab|returned Tab) via (\w+)$", trace, re.M)
    if any(phase != route for _, phase in observed):
        raise RuntimeError(f"Tab must use the same path as preedit and commit via {route}, observed {observed}")
    if [kind for kind, _ in observed] != [action] * tabs:
        raise RuntimeError(f"Expected {tabs} {action} callbacks via {route}, observed {observed}")


def require_selected_replacement(trace, expected_length):
    """Check a queued Ctrl+A and one word, without a Backspace in the burst."""
    selection = composing = False
    edits = []
    for line in trace.splitlines():
        if re.match(r"^scratch-selection \d+ normal start=0\b", line):
            # The endpoints may still be changing during notify::selection-bound.
            # This checks the notification order. The exact text check verifies
            # that the whole marker disappeared.
            selection = True
            continue
        event = re.match(r"^scratch-(edit|preedit) \d+ normal length=(\d+)\b", line)
        if not event:
            continue
        size = int(event[2])
        if event[1] == "preedit" and size:
            if not selection:
                raise RuntimeError("GTK began composition before the selection notification")
            if edits and edits[-1]:
                raise RuntimeError("GTK restarted composition after the selected replacement")
            composing = True
        elif event[1] == "edit":
            if size and not composing:
                raise RuntimeError("GTK inserted text before composing the selected replacement")
            edits.append(size)
    if edits not in ([expected_length], [0, expected_length]):
        raise RuntimeError(f"Expected a single GTK replacement of length {expected_length}, got edits {edits}")


def wait_for_browser_debugger(process, profile, log):
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

    def discover():
        status = process.poll()
        if status is not None:
            raise RuntimeError(f"Browser exited with status {status} before DevTools was ready.")
        metadata = (profile / "DevToolsActivePort").read_text().splitlines()
        if not metadata or not metadata[0].isdigit():
            return None
        with opener.open(f"http://127.0.0.1:{metadata[0]}/json", timeout=2) as response:
            targets = json.load(response)
        return next((target.get("webSocketDebuggerUrl") for target in targets
                     if target.get("type") == "page" and target.get("webSocketDebuggerUrl")), None)

    try:
        return wait_for(discover, timeout=30)
    except RuntimeError as error:
        diagnostic = "\n".join(log.read_text(errors="replace").splitlines()[-10:])
        raise RuntimeError(f"{profile.name} DevTools startup failed. {error}\n"
                           f"Log at {log}\n{diagnostic}") from error


def session(build, output, native_protocol=False, clients=None, installed=False, key_delay_ms=20,
            engine="addon", password_repeats=0, browser_command="chromium", standalone=False, qt_pause_repeats=0,
            automatic_profiles=False, trace_input=False, verify_settings=False, gtk_sync=False,
            gtk_delivery_repeats=0, gtk_delivery_backlog=False, gtk_spanish_clear=False, gtk_focus=False,
            gtk_commit_focus=False, gtk_commit_return=False, gtk_early_return=False):
    processes = []
    logs = []
    results = []
    runtime_directory = tempfile.TemporaryDirectory(prefix="st-desktop-", ignore_cleanup_errors=True)
    runtime = Path(runtime_directory.name)
    libdir = Path(subprocess.check_output(["pkg-config", "--variable=libdir", "Fcitx5Core"], text=True).strip())
    addon_dirs = str(libdir / "fcitx5")
    data_dirs = "/usr/local/share:/usr/share"
    if not installed:
        manifest = (build / "install_manifest.txt").read_text().splitlines()
        module = next(Path(line) for line in manifest if line.endswith("/schnellerTyp-e-fcitx5.so"))
        descriptor = next(Path(line) for line in manifest if line.endswith("/fcitx5/addon/schnellerTyp-e-fcitx5.conf"))
        addon_dirs = str(build / "stage" / module.parent.relative_to("/")) + ":" + addon_dirs
        data_dirs = str(build / "stage" / descriptor.parents[2].relative_to("/")) + ":" + data_dirs
    env = os.environ.copy()
    comparison = env.pop("SCHNELLERTYPE_GTK_COMPARISON", "")
    gtk_build = env.pop("SCHNELLERTYPE_GTK_BUILD", "")
    if comparison or gtk_build:
        if (comparison not in ("upstream", "serialized", "batched") or clients != ["gtk-wayland"]
                or gtk_sync or native_protocol or installed or not gtk_build):
            raise ValueError("Invalid private GTK comparison")
        private_dir = Path(gtk_build).resolve(strict=True)
        if private_dir.parent != build or not private_dir.name.startswith("gtk-order."):
            raise ValueError("Expected a scratch GTK build inside the probe directory")
        private_module = (private_dir / "out/gtk3/im-fcitx5.so").resolve(strict=True)
    for name in ("DISPLAY", "WAYLAND_DISPLAY", "SWAYSOCK", "HYPRLAND_INSTANCE_SIGNATURE",
                 "FCITX_CONFIG_HOME", "FCITX_CONFIG_DIRS", "FCITX_DATA_HOME",
                 "FCITX_ENABLE_SYNC_MODE", "SCHNELLERTYPE_GTK_BATCH", "SCHNELLERTYPE_GTK_COMMIT_FOCUS"):
        env.pop(name, None)
    if gtk_sync:
        env["FCITX_ENABLE_SYNC_MODE"] = "1"
    env.update(XDG_RUNTIME_DIR=str(runtime), XDG_CONFIG_HOME=str(output / "config"),
               XDG_CACHE_HOME=str(output / "cache"), XDG_DATA_HOME=str(output / "data"),
               XDG_DATA_DIRS=data_dirs,
               FCITX_ADDON_DIRS=addon_dirs,
               WLR_BACKENDS="headless", WLR_RENDERER="pixman", QT_IM_MODULE="fcitx",
               GTK_IM_MODULE="fcitx", XMODIFIERS="@im=fcitx", NO_AT_BRIDGE="1",
               XDG_CURRENT_DESKTOP="sway", QT_QPA_PLATFORMTHEME="", GTK_USE_PORTAL="0")
    config = output / "sway.conf"
    config.write_text("output HEADLESS-1 resolution 1280x800\nxwayland force\nseat seat0 fallback true\ninput * repeat_delay 200\ninput * repeat_rate 15\n")
    fcitx_config = output / "config/fcitx5"
    fcitx_config.mkdir(parents=True)
    (fcitx_config / "config").write_text("[Behavior]\nActiveByDefault=True\nShareInputState=All\n")
    (fcitx_config / "profile").write_text("""[Groups/0]
Name=Default
Default Layout=us
DefaultIM=schnellerTyp-e

[Groups/0/Items/0]
Name=keyboard-us
Layout=

[Groups/0/Items/1]
Name=schnellerTyp-e
Layout=

[GroupOrder]
0=Default
""")

    if engine == "keyboard":
        profile = fcitx_config / "profile"
        profile.write_text(profile.read_text().replace("DefaultIM=schnellerTyp-e", "DefaultIM=keyboard-us")
                           .replace("[Groups/0/Items/1]\nName=schnellerTyp-e\nLayout=\n", ""))

    def start(command, name):
        log = (output / f"{name}.log").open("w")
        logs.append(log)
        process = subprocess.Popen(command, env=env, stdout=log, stderr=log)
        processes.append(process)
        return process

    def run(*command):
        return subprocess.run(command, env=env, check=True, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout

    def set_mode(mode, method="Telex"):
        run("gdbus", "call", "--session", "--dest", "org.fcitx.Fcitx5", "--object-path",
            "/controller", "--method", "org.fcitx.Fcitx.Controller1.SetConfig",
            "fcitx://config/addon/schnellerTyp-e-fcitx5", f"<{{'Mode': <'{mode}'>, 'Method': <'{method}'>}}>")

    keyboard = None
    traces = []
    client = None

    def trace(event, **details):
        if trace_input:
            traces.append({"at_us": time.monotonic_ns() // 1000, "client": client,
                           "event": event, **details})

    def send(command):
        require_desktop(sway, fcitx)
        require_editor(application, client)
        action = next(iter(command))
        trace("send", action=action, length=len(command["text"]) if action == "text" else None)
        command["delayMs"] = key_delay_ms
        keyboard.stdin.write(json.dumps(command) + "\n")
        keyboard.stdin.flush()
        if not select.select([keyboard.stdout], [], [], 20)[0] or keyboard.stdout.readline().strip() != "ok":
            raise RuntimeError("Private keyboard failed to acknowledge input")
        trace("compositor_ack", action=action)

    def key(name):
        send({"key": name})
        time.sleep(0.1)

    def type_text(text):
        send({"text": text})
        time.sleep(0.2)

    def clear(expected_focus=None):
        focused = None
        if client in ("gtk-wayland", "qt-wayland", "qt-xwayland"):
            focused = wait_for(state, lambda value: value.get("focus") in ("normal", "second", "password"))["focus"]
        if expected_focus and focused != expected_focus:
            raise RuntimeError("Lost scratch focus before clearing")
        trace("clear_start", focus=focused)
        send({"key": "a", "ctrl": True})
        key("BackSpace")
        if focused:
            wait_for(state, lambda value: value.get("focus") == focused and value.get(focused) == ""
                     and (focused != "normal" or value.get("normalPreedit") == ""), timeout=3)
        trace("clear_end", focus=focused)

    try:
        sway = start(["sway", "-c", str(config)], "sway")
        socket = wait_for(lambda: list(runtime.glob("sway-ipc.*.sock")))[0]
        env["SWAYSOCK"] = str(socket)
        env["WAYLAND_DISPLAY"] = wait_for(lambda: [p.name for p in runtime.glob("wayland-*")
                                                   if not p.name.endswith(".lock")])[0]
        keyboard_log = (output / "keyboard.log").open("w")
        logs.append(keyboard_log)
        keyboard = subprocess.Popen([str(build / "schnellertype_wayland_keyboard")], env=env,
                                    stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=keyboard_log, text=True)
        processes.append(keyboard)
        if not select.select([keyboard.stdout], [], [], 10)[0] or keyboard.stdout.readline().strip() != "ready":
            raise RuntimeError("Private keyboard failed to initialize")
        display_file = output / "display.json"
        script = "import os,json,pathlib; pathlib.Path(" + repr(str(display_file)) + ").write_text(json.dumps({k:os.environ.get(k,'') for k in ['DISPLAY','WAYLAND_DISPLAY']}))"
        run("swaymsg", "exec", shlex.join([sys.executable, "-c", script]))
        env.update(wait_for(lambda: json.loads(display_file.read_text())))
        run("dbus-update-activation-environment", "--all")
        fcitx = start(["fcitx5", "--disable=notificationitem,notifications,classicui"], "fcitx5")
        wait_for(lambda: run("gdbus", "call", "--session", "--dest", "org.freedesktop.DBus",
                            "--object-path", "/org/freedesktop/DBus", "--method",
                            "org.freedesktop.DBus.NameHasOwner", "org.fcitx.Fcitx5"),
                 lambda value: "true" in value)
        if fcitx.poll() is not None:
            raise RuntimeError("Private Fcitx process failed to start")
        page = output / "scratch.html"
        page.write_text('''<!doctype html><meta charset="utf-8"><title>schnellerTyp-e scratch</title>
<input id="normal" autofocus><input id="second"><input id="password" type="password">
<style>input{display:block;margin:30px;font-size:24px;width:90%}</style>''')
        for name, command in [
            ("gtk-wayland", ["env", "GDK_BACKEND=wayland", f"GTK_IM_MODULE={'wayland' if native_protocol else 'fcitx'}", str(build / "schnellertype_gtk_probe")]),
            ("qt-wayland", ["env", "QT_QPA_PLATFORM=wayland", str(build / "schnellertype_qt_probe")]),
            ("qt-xwayland", ["env", "QT_QPA_PLATFORM=xcb", str(build / "schnellertype_qt_probe")]),
            ("chromium-wayland", None),
            ("chromium-xwayland", None),
        ]:
            if clients and name not in clients:
                continue
            client = name
            state_file = output / f"{name}.json"
            browser = name.startswith("chromium")
            connection = None
            if browser:
                import websocket  # Development-only Chromium probe dependency.

                profile = output / name
                command = [browser_command, f"--user-data-dir={profile}", "--no-first-run",
                           "--no-default-browser-check", "--disable-background-networking",
                           "--disable-sync", "--disable-extensions", "--password-store=basic",
                           "--host-resolver-rules=MAP * ~NOTFOUND",
                           "--remote-debugging-port=0", "--disable-dev-shm-usage",
                           f"--ozone-platform={'wayland' if name.endswith('-wayland') else 'x11'}",
                           *(["--enable-wayland-ime", "--wayland-text-input-version=3"] if native_protocol
                             else ["--gtk-version=4"]), page.as_uri()]
            else:
                command.append(str(state_file))
                if comparison:
                    command.insert(1, f"GTK_IM_MODULE_FILE={private_dir / 'immodules.cache'}")
                    if comparison == "batched":
                        command.insert(1, "SCHNELLERTYPE_GTK_BATCH=1")
                if trace_input and name == "gtk-wayland":
                    command.insert(1, "SCHNELLERTYPE_TRACE_SCRATCH_KEYS=1")
                    if gtk_early_return:
                        command.insert(1, "SCHNELLERTYPE_GTK_COMMIT_FOCUS=early")
                    elif gtk_commit_focus:
                        focus_mode = "return" if gtk_commit_return else "1"
                        command.insert(1, f"SCHNELLERTYPE_GTK_COMMIT_FOCUS={focus_mode}")
                if trace_input and name == "qt-wayland":
                    command.insert(1, "SCHNELLERTYPE_TRACE_SCRATCH_FOCUS=1")
            application = start(command, name)
            if browser:
                endpoint = wait_for_browser_debugger(application, profile, output / f"{name}.log")
                connection = websocket.create_connection(endpoint, suppress_origin=True, timeout=5)
                counter = 0

                def cdp(method, params):
                    nonlocal counter
                    counter += 1
                    connection.send(json.dumps({"id": counter, "method": method, "params": params}))
                    while True:
                        reply = json.loads(connection.recv())
                        if reply.get("id") == counter:
                            if "error" in reply:
                                raise RuntimeError(f"Browser command failed: {reply['error']}")
                            return reply["result"]

                def evaluate(expression):
                    return cdp("Runtime.evaluate", {"expression": expression, "returnByValue": True})["result"].get("value")

                def read_state():
                    return evaluate("Object.fromEntries(['normal','second','password'].map(id=>[id,document.getElementById(id).value]).concat([['focus',document.activeElement.id],['cursor',document.getElementById('normal').selectionStart]]))")
                evaluate("document.getElementById('normal').focus()")
            else:
                def read_state():
                    return editor_snapshot(application, name, state_file)

            def state():
                require_desktop(sway, fcitx)
                snapshot = read_state()
                require_desktop(sway, fcitx)
                return snapshot

            wait_for(state, lambda s: s and s.get("focus") == "normal")
            if comparison:
                # Check the scratch child only. Do not retain process maps or host paths.
                def module_loaded():
                    with Path(f"/proc/{application.pid}/maps").open() as mappings:
                        return any(line.rstrip().endswith(" " + str(private_module)) for line in mappings)
                wait_for(module_loaded)
                print(f"Verified private GTK module ({comparison}) in the scratch editor", flush=True)
            run("fcitx5-remote", "-o")
            selected = "schnellerTyp-e" if engine == "addon" else "keyboard-us"
            run("fcitx5-remote", "-s", selected)
            wait_for(lambda: run("fcitx5-remote", "-n").strip(), lambda value: value == selected)
            wait_for(lambda: run("fcitx5-remote").strip(), lambda value: value == "2")

            if verify_settings and name == "gtk-wayland":
                probe_env = {**env, "QT_QPA_PLATFORM": "offscreen", "QT_IM_MODULE": ""}
                for check_name, arguments, overrides in (
                    ("real addon settings UI", [], {}),
                    ("unavailable Fcitx settings UI", ["--unavailable"],
                     {"DBUS_SESSION_BUS_ADDRESS": f"unix:path={runtime / 'unavailable-settings-bus'}"}),
                ):
                    probe = subprocess.run(
                        [str(build / "schnellertype_settings_probe"), *arguments],
                        env={**probe_env, **overrides}, stdout=subprocess.PIPE,
                        stderr=subprocess.STDOUT, text=True, timeout=30)
                    with (output / "settings-widgets.log").open("a", encoding="utf-8") as log:
                        log.write(probe.stdout)
                    print(probe.stdout, end="", flush=True)
                    results.append({"client": "settings-widgets", "check": check_name,
                                    "passed": probe.returncode == 0})
                    if probe.returncode:
                        raise RuntimeError(f"{check_name} failed with status {probe.returncode}")
                break

            def check(label, field, expected, literal=None):
                if engine == "keyboard" and literal is not None:
                    expected = literal
                trace("check", label=label, field=field, expected_length=len(expected))
                try:
                    actual = wait_for(state, lambda s: s.get(field) == expected, timeout=3)
                except RuntimeError as error:
                    results.append({"client": name, "check": label, "field": field,
                                    "expected": expected, "passed": False, "error": str(error)})
                    raise
                trace("matched", focus=actual.get("focus"), normal_length=len(actual.get("normal", "")),
                      preedit_length=len(actual.get("normalPreedit", "")), cursor=actual.get("cursor"))
                results.append({"client": name, "engine": engine, "delay_ms": key_delay_ms, "transport": "native-protocol" if native_protocol else "toolkit-module", "check": label, "field": field, "expected": expected,
                                "actual": actual[field], "passed": True})
                print(f"PASS {name}: {label}", flush=True)

            def check_password_from_second(label, synthetic):
                key("Tab")
                wait_for(state, lambda value: value["focus"] == "password")
                clear()
                type_text(synthetic)
                check(label, "password", synthetic)
                clear()
                for field in ("second", "normal"):
                    send({"key": "Tab", "shift": True})
                    wait_for(state, lambda value: value["focus"] == field)

            def check_compose_undo(mode, live_field):
                clear()
                type_text("`'ex")
                key("BackSpace")
                check(f"{mode} standalone Backspace preserves composed accent", live_field, "é")
                send({"key": "z", "ctrl": True, "alt": True})
                check(f"{mode} standalone undo restores compose keys", live_field, "`'e")
                type_text(" ")
                check(f"{mode} standalone undo stays literal after commit", "normal", "`'e ")

            def check_standalone(mode, phrase, inventory, word, incomplete, technical):
                set_mode(mode)
                live_field = "normal" if browser else "normalPreedit"
                for label, (raw, expected) in (("standalone lexical sample", phrase),
                                               ("standalone compose inventory", inventory)):
                    clear()
                    type_text(raw + " ")
                    check(f"{mode} {label}", "normal", expected + " ")

                raw, accented = word
                clear()
                type_text(raw)
                check(f"{mode} standalone live preedit", live_field, accented)
                type_text(" ")
                check(f"{mode} standalone commit once", "normal", accented + " ")
                clear()
                type_text(raw)
                key("Escape")
                type_text(" ")
                check(f"{mode} standalone Escape restores original keys", "normal", raw + " ")

                check_compose_undo(mode, live_field)

                clear()
                type_text(technical + " `` `+ ")
                check(f"{mode} standalone technical tokens and literal keys", "normal", technical + " ` `+ ")

                clear()
                send({"layout": "de"})
                type_text("für € ")
                check(f"{mode} standalone German layout and AltGr", "normal", "für € ")
                clear()
                address = f"{raw}@{raw} "
                type_text(address)
                check(f"{mode} standalone AltGr address stays literal", "normal", address)
                send({"layout": "us"})

                clear()
                type_text(incomplete)
                check(f"{mode} standalone incomplete compose remains visible", live_field, incomplete)
                key("Tab")
                wait_for(state, lambda value: value["focus"] == "second")
                check(f"{mode} standalone focus loss commits unfinished keys once", "normal", incomplete)
                clear()
                type_text("e " + raw + " ")
                check(f"{mode} standalone next field composes independently", "second", "e " + accented + " ")

                check_password_from_second(f"{mode} standalone synthetic password stays literal", raw + " `'e 123")

            def check_automatic_profile(mode, phrase, word, literal):
                set_mode(mode)
                live_field = "normal" if browser else "normalPreedit"
                clear()
                type_text(phrase[0] + " ")
                check(f"{mode} profile mixed sample", "normal", phrase[1] + " ")
                clear()
                type_text(literal + " ")
                check(f"{mode} profile keeps ambiguous and technical text literal", "normal", literal + " ")

                raw, accented = word
                clear()
                type_text(raw)
                check(f"{mode} profile live preedit", live_field, accented)
                key("Escape")
                check(f"{mode} profile Escape restores original keys", live_field, raw)
                send({"key": "z", "ctrl": True, "alt": True})
                check(f"{mode} profile undo restores preedit", live_field, accented)
                type_text(" ")
                check(f"{mode} profile commits recovered preedit once", "normal", accented + " ")

                key("Tab")
                wait_for(state, lambda value: value["focus"] == "second")
                check_password_from_second(f"{mode} profile synthetic password stays literal", f"as {raw} 123")

            if gtk_delivery_repeats:
                trace_path = output / "gtk-wayland.log"

                def replacement_offset():
                    # Exclude setup and earlier trials. Observe callbacks only
                    # for traced bursts with the addon in the private editor.
                    if gtk_delivery_backlog and trace_input and engine == "addon":
                        return trace_path.stat().st_size
                    return None

                def replacement_trace(offset):
                    with trace_path.open("rb") as log:
                        log.seek(offset)
                        return log.read().decode(errors="replace")

                @contextmanager
                def delivery_window():
                    wait_for(state, lambda value: value.get("focus") == "normal")
                    if gtk_delivery_backlog:
                        # The compositor acknowledges these synthetic events
                        # while only the private GTK editor is suspended.
                        application.send_signal(signal.SIGSTOP)
                    try:
                        yield
                    finally:
                        if gtk_delivery_backlog:
                            application.send_signal(signal.SIGCONT)

                def deliver(*commands):
                    with delivery_window():
                        for command in commands:
                            send(command)
                    time.sleep(0.2)

                # Exercise the reported sequences without the selection wait
                # used to isolate unrelated assertions in the main matrix.
                for attempt in range(1, gtk_delivery_repeats + 1):
                    wait_for(state, lambda value: value.get("focus") == "normal")
                    if gtk_early_return:
                        set_mode("auto")
                        clear("normal")
                        type_text("hoom")
                        check(f"Preedit before Tab {attempt}", "normalPreedit", "hôm")
                        if state()["focus"] != "normal":
                            raise RuntimeError("Lost scratch focus before Tab")
                        offset = replacement_offset()
                        deliver({"key": "Tab"})
                        early_trace = wait_for(lambda: replacement_trace(offset),
                                               lambda log: "GTK3 async retired Tab before finish" in log, timeout=3)
                        require_early_return(early_trace, comparison)
                        check(f"Local commit once {attempt}", "normal", "hôm")
                        check(f"Early return clears preedit {attempt}", "normalPreedit", "")
                        check(f"Early return destination empty {attempt}", "second", "")
                        if state()["focus"] != "normal":
                            raise RuntimeError("Lost scratch focus after early return")
                        clear("normal")
                        type_text("tooi ")
                        check(f"Independent word after early return {attempt}", "normal", "tôi ")
                        continue
                    if gtk_focus or gtk_commit_focus:
                        set_mode("auto")
                        clear("normal")
                        # End at the commit. Never queue typing across the focus boundary.
                        expected = "hôm" if gtk_focus else "hôm "
                        label = "Commit focus" if gtk_commit_focus else "Queued Tab"
                        offset = replacement_offset()
                        if gtk_focus:
                            deliver({"text": "hoom"}, {"key": "Tab"})
                        else:
                            deliver({"text": "hoom "})
                        destination = "normal" if gtk_commit_return else "second"
                        wait_for(state, lambda value: value["focus"] == destination, timeout=3)
                        check(f"{label} commits once {attempt}", "normal", expected)
                        check(f"{label} leaves destination empty {attempt}", "second", "")
                        if gtk_commit_focus:
                            commit_trace = replacement_trace(offset)
                            if gtk_focus:
                                # The commit can publish focus before the separate
                                # ForwardKey signal arrives. Do not type until it
                                # has been accounted for.
                                commit_trace = wait_for(lambda: replacement_trace(offset),
                                                        lambda log: "GTK3 async cancelled Tab via" in log,
                                                        timeout=3)
                                require_cancelled_tab(commit_trace, comparison, returned=gtk_commit_return)
                            require_gtk_commit_focus(commit_trace, len(expected))
                            require_gtk_preedit_retired(commit_trace, len(expected.rstrip()))
                            check(f"Commit focus clears preedit {attempt}", "normalPreedit", "")
                        if state()["focus"] != destination:
                            raise RuntimeError("Lost scratch destination before independent input")
                        if gtk_commit_return:
                            clear("normal")
                            check(f"Refocused entry accepts clear {attempt}", "normal", "")
                            check(f"Refocused entry keeps focus {attempt}", "focus", "normal")
                            continue
                        type_text("tooi ")
                        check(f"Independent destination after backlog {attempt}", "second", "tôi ")
                        clear("second")
                        send({"key": "Tab", "shift": True})
                        wait_for(state, lambda value: value["focus"] == "normal", timeout=3)
                        check(f"Source unchanged after returning {attempt}", "normal", expected)
                        continue
                    if gtk_spanish_clear:
                        if engine == "addon":
                            set_mode("Spanish")
                            check_compose_undo("Spanish", "normalPreedit")
                        else:
                            # Plain Fcitx has no compose undo. Start from the same committed field.
                            clear()
                            type_text("`'e ")
                            check("Spanish literal marker", "normal", "`'e ")
                        raw = SPANISH_TECHNICAL + " `` `+ "
                        split = raw.index("@") if gtk_delivery_backlog else 0
                        offset = replacement_offset()
                        # Replay 5a82ea1's clear without the later empty-field barrier.
                        # For backlog comparisons only, queue through the first word.
                        with delivery_window():
                            send({"key": "a", "ctrl": True})
                            key("BackSpace")
                            if split:
                                send({"text": raw[:split]})
                        type_text(raw[split:])
                        try:
                            check(f"Spanish technical tokens after clear {attempt}", "normal",
                                  SPANISH_TECHNICAL + " ` `+ ", raw)
                        finally:
                            # Diagnose ordering on a failed exact check too.
                            if offset is not None:
                                require_clear_before_preedit(replacement_trace(offset),
                                                             expected_length=len(raw.partition(" ")[0]))
                                print(f"GTK selection cleared before replacement preedit {attempt}", flush=True)
                        continue
                    if engine == "addon":
                        set_mode("es")
                    send({"layout": "de"})
                    clear()
                    address = "manana@manana "
                    deliver({"text": address})
                    check(f"AltGr address {attempt}", "normal", address)
                    clear()
                    spaced_symbol = "für € "
                    deliver({"text": spaced_symbol})
                    check(f"AltGr symbol between spaces {attempt}", "normal", spaced_symbol)
                    send({"layout": "us"})

                    if engine == "addon":
                        set_mode("auto")
                    clear()
                    marker = "replace 12345 "
                    type_text(marker)
                    check(f"Selection marker {attempt}", "normal", marker)
                    offset = replacement_offset()
                    deliver({"key": "a", "ctrl": True}, {"text": "hoom "})
                    try:
                        check(f"Immediate selection replacement {attempt}", "normal", "hôm ", "hoom ")
                    finally:
                        if offset is not None:
                            require_selected_replacement(replacement_trace(offset), len("hôm "))
                            print(f"GTK selection preceded single replacement {attempt}", flush=True)
                if comparison in ("serialized", "batched"):
                    require_gtk_reply_route(trace_path.read_text(errors="replace"), comparison,
                                            gtk_delivery_repeats if gtk_focus and not gtk_commit_focus else 0)
                    print(f"Verified GTK callback route ({comparison})", flush=True)
                break

            def held_key_pause(attempt=None):
                suffix = f" {attempt}" if attempt else ""
                observe_clear = trace_input and name == "qt-wayland"
                expected_focus = "normal" if observe_clear else None

                def transition(phase, option):
                    if observe_clear:
                        log_path = output / "qt-wayland.log"
                        offset = log_path.stat().st_size
                    trace(f"{phase}_start")
                    run("fcitx5-remote", option)
                    clear(expected_focus)
                    if observe_clear:
                        with log_path.open("rb") as log:
                            log.seek(offset)
                            require_qt_clear(log.read().decode("utf-8", errors="replace"), phase)
                        trace(f"{phase}_clear_verified", attempt=attempt)

                clear(expected_focus)
                send({"key": "x", "holdMs": 600})
                type_text(" ")
                held = wait_for(state, lambda value: len(value["normal"]) >= 4 and value["normal"].endswith(" "))
                check("held key repeat" + suffix, "normal", held_key_text(held))
                transition("pause", "-c")
                type_text("hoom ")
                check("Fcitx pause" + suffix, "normal", "hoom ")
                transition("resume", "-o")
                type_text("hoom ")
                check("Fcitx resume" + suffix, "normal", "hôm ", "hoom ")

            if qt_pause_repeats:
                if engine == "addon":
                    set_mode("Automatic")
                for attempt in range(1, qt_pause_repeats + 1):
                    held_key_pause(attempt)
            elif password_repeats and name in ("qt-wayland", "gtk-wayland"):
                toolkit = "GTK" if name == "gtk-wayland" else "Qt"
                gtk_log = output / "gtk-wayland.log" if trace_input and toolkit == "GTK" else None
                if engine == "addon":
                    set_mode("Automatic (Vietnamese + English)")
                for attempt in range(1, password_repeats + 1):
                    # Mirror the failing VI + EN transition in a fresh private session.
                    # Keep the original delays after Backspace and Tab. Check the
                    # destination before typing, even if the compositor acknowledged Tab.
                    wait_for(state, lambda value: value["focus"] == "normal")
                    key("Tab")
                    wait_for(state, lambda value: value["focus"] == "second")
                    type_text("nuawx ")
                    check(f"{toolkit} source before clear {attempt}", "second", "nữa ", "nuawx ")
                    source_offset = gtk_log.stat().st_size if gtk_log else None
                    send({"key": "a", "ctrl": True})
                    key("BackSpace")
                    try:
                        enter_empty_password(state, key)
                    except RuntimeError:
                        if gtk_log:
                            # The trial has already failed. Record late GTK events
                            # without sending another key or retrying the check.
                            trace("gtk_transition_failed", attempt=attempt)
                            time.sleep(0.25)
                        raise
                    offset = gtk_log.stat().st_size if gtk_log else None
                    if gtk_log:
                        with gtk_log.open("rb") as log:
                            log.seek(source_offset)
                            require_gtk_source_clear(log.read(offset - source_offset).decode(errors="replace"))
                    synthetic = "heens nuawx"
                    type_text(synthetic)
                    check(f"{toolkit} password transition {attempt}", "password", synthetic)
                    check(f"{toolkit} source stays clear {attempt}", "second", "")
                    if gtk_log:
                        with gtk_log.open("rb") as log:
                            log.seek(offset)
                            require_gtk_password_trace(log.read().decode(errors="replace"), len(synthetic))
                    clear("password")
                    for field in ("second", "normal"):
                        send({"key": "Tab", "shift": True})
                        wait_for(state, lambda value: value["focus"] == field)
                # Navigation uses Tab without a pending commit. Only the
                # source word should exercise the composition callbacks.
                if gtk_log and comparison in ("serialized", "batched"):
                    require_gtk_word_route(gtk_log.read_text(errors="replace"), comparison)
            elif password_repeats:
                if not browser:
                    raise RuntimeError("Password comparison requires a Chromium client")
                for attempt in range(password_repeats):
                    evaluate("for(const id of ['normal','second','password'])document.getElementById(id).value='';document.getElementById('normal').focus()")
                    wait_for(state, lambda value: value["focus"] == "normal")
                    type_text("hoom ")
                    key("Tab")
                    type_text("tooi ")
                    key("Tab")
                    wait_for(state, lambda value: value["focus"] == "password")
                    expected = "hoom nuawx repeatedoo 12345"
                    type_text(expected)
                    actual = state()["password"]
                    passed = actual == expected
                    results.append({"client": name, "engine": engine, "delay_ms": key_delay_ms,
                                    "check": "password transition", "attempt": attempt + 1,
                                    "expected": expected, "actual": actual, "passed": passed})
                    print(f"{'PASS' if passed else 'FAIL'} {name} {engine} {key_delay_ms}ms password {attempt + 1}: {actual!r}", flush=True)
            else:
                if engine == "addon":
                    if standalone:
                        check_standalone(
                            "French",
                            ("Bonjour, comment ca va? L'etudiant est tres interessant.",
                             "Bonjour, comment ça va? L'étudiant est très intéressant."),
                            ("`'e`ge`^e`:e`ga`^a`:a`^i`:i`^o`:o`gu`^u`:u`:y`,c`&o`&a "
                             "`'E`gE`^E`:E`gA`^A`:A`^I`:I`^O`:O`gU`^U`:U`:Y`,C`&O`&A",
                             "éèêëàâäîïôöùûüÿçœæ ÉÈÊËÀÂÄÎÏÔÖÙÛÜŸÇŒÆ"),
                            ("etudiant", "étudiant"), "`g",
                            "etudiant@example.org https://etudiant.test /tmp/etudiant.cpp etudiant() tres[0] ou a du sur",
                        )
                        check_standalone(
                            "Spanish",
                            ("Buenos dias. `?Manana tambien hablas espanol? Corazon y pinguino.",
                             "Buenos días. ¿Mañana también hablas español? Corazón y pingüino."),
                            ("`'a`'e`'i`'o`'u`:u`~n`?`! `'A`'E`'I`'O`'U`:U`~N", "áéíóúüñ¿¡ ÁÉÍÓÚÜÑ"),
                            ("manana", "mañana"), "`'",
                            SPANISH_TECHNICAL,
                        )
                    if automatic_profiles:
                        check_automatic_profile(
                            "Automatic (English + German)",
                            ("Ich moechte Kaffee. Strasse fuer das Hotel. Let's get coffee.",
                             "Ich möchte Kaffee. Straße für das Hotel. Let's get coffee."),
                            ("moechte", "möchte"),
                            "The gross total caused a fuss. Wasser Kuss Masse heens https://strasse.test /tmp/fuer.md",
                        )
                        check_automatic_profile(
                            "Automatic (English + French)",
                            ("Bonjour, comment ca va? L'etudiant needs coffee.",
                             "Bonjour, comment ça va? L'étudiant needs coffee."),
                            ("etudiant", "étudiant"),
                            "I will resume at the cafe. ou a du sur heens https://etudiant.test l'etudiant@example.org",
                        )
                        check_automatic_profile(
                            "Automatic (English + Spanish)",
                            ("Buenos dias! Manana tambien hablo espanol. Pass the coffee.",
                             "Buenos días! Mañana también hablo español. Pass the coffee."),
                            ("manana", "mañana"),
                            "si el tu te mas solo heens moechte etudiant manana@example.org /tmp/espanol.md",
                        )
                        check_automatic_profile(
                            "Automatic (European)",
                            ("Ich moechte Kaffee. Bonjour, comment ca va? Manana tambien.",
                             "Ich möchte Kaffee. Bonjour, comment ça va? Mañana también."),
                            ("Strasse", "Straße"),
                            "I will resume at the cafe. I play solo. He will die. No gross change. /tmp/etudiant.txt",
                        )
                    for mode, label, street in [
                        ("Automatic (Vietnamese + English)", "VI + EN", "Strasse"),
                        ("Automatic", "VI + EN + DE", "Straße"),
                    ]:
                        set_mode(mode)
                        clear()
                        type_text("heens nuawx ww New York Strasse ")
                        check(f"{label} Telex committed sample", "normal", f"hến nữa w New York {street} ")
                        set_mode(mode, "VNI")
                        clear()
                        type_text("he6n1 nu7a4 New York Strasse ")
                        check(f"{label} VNI committed sample", "normal", f"hến nữa New York {street} ")
                    set_mode("Automatic (Vietnamese + English)")
                    clear()
                    type_text("heens")
                    key("Escape")
                    type_text(" ")
                    check("VI + EN Escape restores original keys", "normal", "heens ")
                    clear()
                    type_text("as")
                    key("Escape")
                    send({"key": "v", "ctrl": True, "alt": True})
                    live_field = "normal" if browser else "normalPreedit"
                    check("VI + EN force Vietnamese", live_field, "á")
                    send({"key": "z", "ctrl": True, "alt": True})
                    check("VI + EN undo the override", live_field, "as")
                    key("Tab")
                    check("VI + EN focus loss commits once", "normal", "as")
                    type_text("nuawx ")
                    check("VI + EN next field composes independently", "second", "nữa ")
                    clear()
                    key("Tab")
                    require_empty_password(state())
                    type_text("heens nuawx")
                    check("VI + EN synthetic password stays literal", "password", "heens nuawx")
                    clear()
                    for field in ("second", "normal"):
                        send({"key": "Tab", "shift": True})
                        wait_for(state, lambda value: value["focus"] == field)
                    set_mode("Automatic")
                    clear()
                    type_text("teen queen ")
                    check("Three-language Vietnamese priority", "normal", "tên quên ")
                    set_mode("Automatic (Vietnamese + English)")
                    clear()
                    type_text("teen queen Strasse ")
                    check("Two-language Vietnamese priority", "normal", "tên quên Strasse ")
                    set_mode("Automatic")
                for label, raw, expected in [
                    ("mixed languages", "tooi ddeens Berlin und moechte coffee ", "tôi đến Berlin und möchte coffee "),
                    ("delayed Telex", "nuawx ", "nữa "),
                    ("literal undo", "ww ", "w "),
                    ("English and identifiers", "This is coffee test@example.com ", "Thí í coffee test@example.com "),
                    ("short Vietnamese after English", "This is nos maf af ", "Thí í nó mà à "),
                ]:
                    clear()
                    type_text(raw)
                    check(label, "normal", expected, raw)
                if engine == "addon":
                    # Browser versions expose IME updates differently to DOM
                    # composition events; value is the observable live outcome.
                    live_field = "normal" if browser else "normalPreedit"
                    clear()
                    type_text("nosf")
                    check("live tone replacement", live_field, "nò")
                    send({"key": "z", "ctrl": True, "alt": True})
                    check("undo current tone edit before Space", live_field, "nó")
                    type_text("z")
                    check("remove current tone before Space", live_field, "no")
                    type_text(" ")
                    check("corrected tone commits once", "normal", "no ")
                    clear()
                    type_text("as")
                    key("Escape")
                    send({"key": "v", "ctrl": True, "alt": True})
                    check("force Vietnamese without Space", live_field, "á")
                    send({"key": "z", "ctrl": True, "alt": True})
                    check("undo temporary mode override", live_field, "as")
                    type_text(" ")
                    check("word override does not learn a preference", "normal", "as ")
                    clear()
                    type_text("hoom")
                    key("Left")
                    key("BackSpace")
                    check("edit inside unfinished word", live_field, "hm")
                    send({"key": "z", "ctrl": True, "alt": True})
                    check("undo edit inside unfinished word", live_field, "hôm")
                    key("End")
                    type_text(" ")
                    check("caret-edited word commits once", "normal", "hôm ")
                clear()
                type_text("hoom")
                key("Escape")
                type_text(" ")
                check("Escape restores literal input", "normal", "hoom ")
                clear()
                type_text("hoom")
                key("BackSpace")
                type_text("m ")
                check("Backspace edits preedit", "normal", "hôm ", "hoom ")
                clear()
                type_text("hoom")
                key("Return")
                check("Enter commits once", "normal", "hôm", "hoom")
                clear()
                type_text("hoom")
                key("Tab")
                check("focus loss commits once", "normal", "hôm", "hoom")
                type_text("tooi ")
                check("second field is independent", "second", "tôi ", "tooi ")
                key("Tab")
                wait_for(state, lambda value: value["focus"] == "password")
                type_text("hoom nuawx")
                check("password bypass", "password", "hoom nuawx")
                for field in ("second", "normal"):
                    send({"key": "Tab", "shift": True})
                    wait_for(state, lambda value: value["focus"] == field)
                clear()
                wait_for(state, lambda value: value["normal"] == "")
                type_text("hoom ")
                check("return from password field", "normal", "hôm ", "hoom ")
                clear()
                placeholder = "replace 12345 "
                type_text(placeholder)
                check("selection fixture text is committed", "normal", placeholder)
                send({"key": "a", "ctrl": True})
                if name == "gtk-wayland":
                    wait_for(state, lambda value: value.get("focus") == "normal"
                             and value.get("normalSelection") == len(placeholder), timeout=3)
                type_text("hoom ")
                check("selection replacement", "normal", "hôm ", "hoom ")
                if name != "gtk-wayland":  # GTK 3 Entry provides no built-in undo stack.
                    clear()
                    check("delete composed text", "normal", "")
                    send({"key": "z", "ctrl": True})
                    check("undo deletion restores composed text", "normal", "hôm ", "hoom ")
                    send({"key": "z", "ctrl": True, "shift": True})
                    check("redo deletion of composed text", "normal", "")
                clear()
                pasted = "Clipboard: hoom, tiếng Việt, Größe"
                subprocess.run(["wl-copy", "--type", "text/plain;charset=utf-8"], input=pasted,
                               env=env, text=True, check=True)
                send({"key": "v", "ctrl": True})
                check("Unicode paste stays literal", "normal", pasted)
                type_text(" hoom ")
                check("typing after paste", "normal", pasted + " hôm ", pasted + " hoom ")
                clear()
                type_text("coffee hoom")
                def find_client(node):
                    if node.get("pid") == application.pid or (browser and node.get("focused") and node.get("pid")):
                        return node
                    for child in node.get("nodes", []) + node.get("floating_nodes", []):
                        found = find_client(child)
                        if found:
                            return found
                    return None
                node = find_client(json.loads(run("swaymsg", "-t", "get_tree")))
                if not node:
                    raise RuntimeError("Scratch editor is missing from the private compositor")
                if browser:
                    rect = evaluate("(()=>{const r=document.getElementById('normal').getBoundingClientRect();return {x:r.left,y:r.top,height:r.height,viewportWidth:innerWidth,viewportHeight:innerHeight,dpr:devicePixelRatio}})()")
                    scale = rect["dpr"]
                    x = node["rect"]["x"] + node["window_rect"]["x"] + (node["window_rect"]["width"] - rect["viewportWidth"] * scale) / 2 + (rect["x"] + 5) * scale
                    y = node["rect"]["y"] + node["window_rect"]["y"] + node["window_rect"]["height"] - rect["viewportHeight"] * scale + (rect["y"] + rect["height"] / 2) * scale
                else:
                    rect = state()["normalRect"]
                    x = node["rect"]["x"] + node["window_rect"]["x"] + rect["x"] + (10 if name == "gtk-wayland" else 4)
                    y = node["rect"]["y"] + node["window_rect"]["y"] + rect["y"] + rect["height"] // 2
                send({"click": {"x": int(x), "y": int(y)}})
                time.sleep(0.2)
                wait_for(state, lambda value: value["cursor"] == 0)
                type_text("tooi ")
                check("mouse placement commits once and edits at caret", "normal", "tôi coffee hôm", "tooi coffee hoom")
                clear()
                send({"layout": "de"})
                type_text("für € ")
                check("German layout and AltGr", "normal", "für € ")
                send({"layout": "us"})
                clear()
                for _ in range(3):
                    send({"key": "x", "caps": True})
                type_text(" ")
                check("Caps Lock preserves case", "normal", "XXX ")
                held_key_pause()
                clear()
                type_text("tooi ddeens Berlin und moechte coffee " * 20)
                check("20-sentence typing", "normal", "tôi đến Berlin und möchte coffee " * 20, "tooi ddeens Berlin und moechte coffee " * 20)
                if name == "chromium-xwayland" and engine == "addon":
                    clear()
                    type_text("hoom")
                    send({"key": "l", "ctrl": True, "alt": True})
                    check("learn current word shortcut", "normal", "hoom")
                    type_text(" hoom ")
                    check("learned spelling stays literal", "normal", "hoom hoom ")
                    report = json.loads(run(str(build / "schnellertype-setup"), "--json"))
                    if report.get("schemaVersion") != 1 or "hoom" in json.dumps(report):
                        raise RuntimeError("Diagnostic export schema or privacy check failed")
                    (output / "diagnostics.json").write_text(json.dumps(report, indent=2))
                    results.append({"client": name, "engine": engine, "check": "diagnostic export excludes learned word", "passed": True})
                    print(f"PASS {name}: diagnostic export excludes learned word", flush=True)
            require_editor(application, client)
            if connection:
                connection.close()
            run("swaymsg", "kill")
            try:
                application.wait(timeout=5)
            except subprocess.TimeoutExpired:
                application.terminate()
                application.wait(timeout=5)
            time.sleep(0.3)
        require_desktop(sway, fcitx)
    except Exception as error:
        results.append({"passed": False, "error": str(error)})
        raise
    finally:
        if (output / "fcitx5.log").exists():
            loaded = "Loaded addon schnellerTyp-e-fcitx5" in (output / "fcitx5.log").read_text()
            (output / "context.json").write_text(json.dumps({"engine": engine, "delay_ms": key_delay_ms,
                "addon_loaded": loaded, "native_protocol": native_protocol,
                "gtk_sync": env.get("FCITX_ENABLE_SYNC_MODE", "unset"), "browser": browser_command,
                "gtk_comparison": comparison or "installed",
                "gtk_disable_snooper": env.get("FCITX_DISABLE_SNOOPER", "unset"),
                "standalone": standalone, "automatic_profiles": automatic_profiles,
                "qt_pause_repeats": qt_pause_repeats, "password_repeats": password_repeats,
                "gtk_delivery_repeats": gtk_delivery_repeats,
                "gtk_spanish_clear": gtk_spanish_clear,
                "gtk_focus": gtk_focus,
                "gtk_commit_focus": gtk_commit_focus,
                "gtk_commit_return": gtk_commit_return,
                "gtk_early_return": gtk_early_return,
                "gtk_delivery_backlog": gtk_delivery_backlog}, indent=2))
        (output / "results.json").write_text(json.dumps(results, indent=2, ensure_ascii=False))
        if trace_input:
            (output / "input-trace.json").write_text(json.dumps(traces, indent=2))
        if env.get("SWAYSOCK"):
            subprocess.run(["swaymsg", "exit"], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for process in reversed(processes):
            if process.poll() is None:
                process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
        for log in logs:
            log.close()
        try:
            runtime_directory.cleanup()
        except PermissionError:
            pass  # The private portal's FUSE mount disappears when its bus exits.

    if any(not row["passed"] for row in results):
        raise RuntimeError("Desktop verification failed; see results.json")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("build-native"))
    parser.add_argument("--browser", default="chromium", help="Chromium-compatible browser executable")
    parser.add_argument("--key-delay-ms", type=int, choices=range(0, 1001), default=20, metavar="0..1000")
    parser.add_argument("--engine", choices=["addon", "keyboard"], default="addon")
    parser.add_argument("--password-repeats", type=int, default=0)
    parser.add_argument("--qt-pause-repeats", type=int, default=0, choices=range(31), metavar="0..30",
                        help="Repeat held key, Fcitx pause, selection clear and resume on traced Qt Wayland")
    parser.add_argument("--standalone", action="store_true", help="Include the standalone French and Spanish mode checks")
    parser.add_argument("--automatic-profiles", action="store_true",
                        help="Include checks for the stable European and pairwise Automatic profiles")
    parser.add_argument("--trace-input", action="store_true",
                        help="Record command timing and GTK delivery on the private scratch desktop")
    parser.add_argument("--verify-settings", action="store_true",
                        help="Exercise native settings widgets against the private Fcitx addon")
    parser.add_argument("--gtk-sync", action="store_true",
                        help="Compare the GTK toolkit module under synchronous key processing in a private session")
    parser.add_argument("--gtk-delivery-repeats", type=int, default=0, choices=range(31), metavar="0..30",
                        help="Repeat the GTK AltGr and immediate Ctrl+A replacement scenarios")
    parser.add_argument("--gtk-delivery-backlog", action="store_true",
                        help="Queue the scenario input while the private GTK editor is suspended")
    parser.add_argument("--gtk-spanish-clear", action="store_true",
                        help="Replay the Linux 0.6.1 Spanish clear and technical text sequence")
    parser.add_argument("--gtk-focus", action="store_true",
                        help="Queue a word ending in Tab, then verify both scratch fields")
    parser.add_argument("--gtk-commit-focus", action="store_true",
                        help="Move focus inside GTK insertion and check for a second commit")
    parser.add_argument("--gtk-commit-return", action="store_true",
                        help="Return to the same entry during a private nested Tab commit")
    parser.add_argument("--gtk-early-return", action="store_true",
                        help="Return to the original entry before the Tab reply")
    parser.add_argument("--installed", action="store_true", help="Test the pacman-installed addon instead of staging the build")
    parser.add_argument("--clients", nargs="+", choices=["gtk-wayland", "qt-wayland", "qt-xwayland", "chromium-wayland", "chromium-xwayland"])
    parser.add_argument("--native-wayland-protocol", action="store_true",
                        help="Exercise the experimental native text-input protocol instead of toolkit modules")
    parser.add_argument("--session", type=Path, help=argparse.SUPPRESS)
    args = parser.parse_args()
    if not 0 <= args.password_repeats <= 100:
        parser.error("password repetitions must be between 0 and 100")
    if args.qt_pause_repeats and (args.clients != ["qt-wayland"] or not args.trace_input
                                  or args.native_wayland_protocol or args.password_repeats
                                  or args.standalone or args.automatic_profiles):
        parser.error("Qt pause replay requires only the traced Qt Wayland toolkit client")
    if (args.standalone or args.automatic_profiles) and (args.engine != "addon" or args.password_repeats):
        parser.error("mode checks require the addon matrix without password repetitions")
    if args.verify_settings and (args.engine != "addon" or args.password_repeats or args.standalone
                                 or args.automatic_profiles or args.clients != ["gtk-wayland"]):
        parser.error("settings verification requires only the GTK Wayland addon client and no typing scenarios")
    if args.gtk_sync and (args.clients != ["gtk-wayland"] or args.native_wayland_protocol):
        parser.error("GTK sync comparison requires only the GTK Wayland client with its toolkit module")
    if args.gtk_delivery_repeats and (args.clients != ["gtk-wayland"] or args.native_wayland_protocol
                                      or args.standalone or args.automatic_profiles or args.password_repeats
                                      or args.verify_settings):
        parser.error("GTK delivery comparison requires only the GTK Wayland toolkit client")
    if args.gtk_delivery_backlog and not args.gtk_delivery_repeats:
        parser.error("GTK delivery backlog requires the focused delivery comparison")
    if args.gtk_spanish_clear and not args.gtk_delivery_repeats:
        parser.error("Spanish clear replay requires the focused GTK delivery comparison")
    if args.gtk_commit_return and not (args.gtk_commit_focus and args.gtk_focus):
        parser.error("Return requires the combined Tab and insertion focus test")
    if args.gtk_early_return and (not args.trace_input or args.gtk_focus or args.gtk_commit_focus
                                  or args.gtk_sync or os.environ.get("SCHNELLERTYPE_GTK_COMPARISON")
                                  not in ("serialized", "batched")):
        parser.error("Early return requires a dedicated private asynchronous GTK trace")
    if args.gtk_commit_focus and not args.trace_input:
        parser.error("Commit focus requires a traced GTK comparison")
    if (args.gtk_commit_focus and args.gtk_focus
            and os.environ.get("SCHNELLERTYPE_GTK_COMPARISON") not in ("serialized", "batched")):
        parser.error("Nested Tab requires the private asynchronous GTK module")
    if (args.gtk_focus or args.gtk_commit_focus or args.gtk_early_return) and (
            not args.gtk_delivery_backlog or args.gtk_spanish_clear or args.engine != "addon"):
        parser.error("Queued focus requires a separate GTK backlog comparison with the addon")
    build = args.build_dir.resolve()
    if args.session:
        if (os.environ.get("SCHNELLERTYPE_TEST_OUTPUT") != str(args.session.resolve())
            or os.environ.get("DBUS_SESSION_BUS_ADDRESS") == os.environ.get("SCHNELLERTYPE_ORIGINAL_BUS")):
            parser.error("Internal session mode requires the harness's private D-Bus session")
        session(build, args.session.resolve(), args.native_wayland_protocol, args.clients,
                args.installed, args.key_delay_ms, args.engine, args.password_repeats, args.browser,
                standalone=args.standalone, automatic_profiles=args.automatic_profiles,
                qt_pause_repeats=args.qt_pause_repeats,
                trace_input=args.trace_input, verify_settings=args.verify_settings, gtk_sync=args.gtk_sync,
                gtk_delivery_repeats=args.gtk_delivery_repeats, gtk_delivery_backlog=args.gtk_delivery_backlog,
                gtk_spanish_clear=args.gtk_spanish_clear, gtk_focus=args.gtk_focus,
                gtk_commit_focus=args.gtk_commit_focus, gtk_commit_return=args.gtk_commit_return,
                gtk_early_return=args.gtk_early_return)
        return
    commands = ["sway", "swaymsg", "fcitx5", "fcitx5-remote", "dbus-run-session", "pkg-config", "wl-copy"]
    if not args.clients or any(client.startswith("chromium") for client in args.clients):
        commands.append(args.browser)
    for command in commands:
        if not shutil.which(command):
            parser.error(f"Missing development tool: {command}")
    for probe in ("schnellertype_qt_probe", "schnellertype_gtk_probe", "schnellertype_wayland_keyboard"):
        if not (build / probe).is_file():
            parser.error("Build with SCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES=ON first")
    if args.verify_settings and not (build / "schnellertype_settings_probe").is_file():
        parser.error("Build the native settings probe with tests and Linux desktop probes enabled")
    if not args.installed:
        subprocess.run(["cmake", "--install", str(build)], check=True,
                       env={**os.environ, "DESTDIR": str(build / "stage")})
    output = Path(tempfile.mkdtemp(prefix="desktop-verification-", dir=build))
    print(f"Scratch desktop logs and results: {output}", flush=True)
    result = subprocess.run(["dbus-run-session", "--", sys.executable, str(Path(__file__).resolve()),
                             "--build-dir", str(build), "--session", str(output),
                             *(["--native-wayland-protocol"] if args.native_wayland_protocol else []),
                             *(["--clients", *args.clients] if args.clients else []),
                             *(["--installed"] if args.installed else []),
                             *(["--standalone"] if args.standalone else []),
                             *(["--automatic-profiles"] if args.automatic_profiles else []),
                             *(["--trace-input"] if args.trace_input else []),
                             *(["--verify-settings"] if args.verify_settings else []),
                             *(["--gtk-sync"] if args.gtk_sync else []),
                             "--gtk-delivery-repeats", str(args.gtk_delivery_repeats),
                             *(["--gtk-delivery-backlog"] if args.gtk_delivery_backlog else []),
                             *(["--gtk-spanish-clear"] if args.gtk_spanish_clear else []),
                             *(["--gtk-focus"] if args.gtk_focus else []),
                             *(["--gtk-commit-focus"] if args.gtk_commit_focus else []),
                             *(["--gtk-commit-return"] if args.gtk_commit_return else []),
                             *(["--gtk-early-return"] if args.gtk_early_return else []),
                             "--key-delay-ms", str(args.key_delay_ms), "--engine", args.engine,
                             "--qt-pause-repeats", str(args.qt_pause_repeats),
                             "--password-repeats", str(args.password_repeats), "--browser", args.browser],
                            env={**os.environ, "SCHNELLERTYPE_TEST_OUTPUT": str(output),
                                 "SCHNELLERTYPE_ORIGINAL_BUS": os.environ.get("DBUS_SESSION_BUS_ADDRESS", "")})
    raise SystemExit(result.returncode)


if __name__ == "__main__":
    main()
