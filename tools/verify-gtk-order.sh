#!/usr/bin/env bash
# Private GTK 3 comparison only. Never install the module or change the session.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
build=$(realpath "${1:?expected probe build directory}")
source_dir=$(realpath "${2:?expected pinned fcitx5-gtk checkout}")
revision=$(git -C "$source_dir" rev-parse HEAD)
case "$revision" in
    ecd41935f2dbc2afbd6854dcd786234ecde60c35|078d30fd7949b0e2f48e1187e9dea51711c8d4fb) ;;
    *) echo "Unverified GTK source" >&2; exit 2 ;;
esac
work=$(mktemp -d "$build/gtk-order.XXXXXX")
mkdir "$work/src"
git -C "$source_dir" archive "$revision" | tar -xf - -C "$work/src"
variant=${3:-serialized}
case "$variant" in
    serialized|disconnect)
        patch --batch --fuzz=0 -p1 -d "$work/src" < "$root/tools/gtk3-dispatch.patch"
        # Exercise the exact patched cleanup functions without a display.
        sed -n '/^static void release_async_key(/,/^static void fcitx_im_context_finalize(/{
            /^static void fcitx_im_context_finalize(/!p
        }' "$work/src/gtk3/fcitximcontext.cpp" > "$work/dispatch-state.inc"
        sed -n '/^static void _fcitx_im_context_process_key_cb(/,/^}/{
            /gpointer user_data) {/,/^}/p
        }' "$work/src/gtk3/fcitximcontext.cpp" > "$work/dispatch-reply.inc"
        c++ -std=c++17 -Wall -Wextra -Werror -I"$work" \
            "$root/tests/gtk_dispatch_state.cpp" -o "$work/check-dispatch"
        "$work/check-dispatch"
        ;;
    upstream) ;; # Same commit, build flags, addon, compositor and synthetic inputs.
    *) echo "Unknown frontend comparison" >&2; exit 2 ;;
esac
cmake -S "$work/src" -B "$work/out" -G Ninja -DENABLE_GIR=OFF \
    -DENABLE_GTK2_IM_MODULE=OFF -DENABLE_GTK4_IM_MODULE=OFF \
    -DBUILD_ONLY_PLUGIN=ON -DCMAKE_POSITION_INDEPENDENT_CODE=ON
cmake --build "$work/out" --target im-fcitx5-gtk3 --parallel 2
query=$(command -v gtk-query-immodules-3.0 || find "$(pkg-config --variable=libdir gtk+-3.0)" \
    -name gtk-query-immodules-3.0 -executable -print -quit)
test -x "$query"
"$query" "$work/out/gtk3/im-fcitx5.so" > "$work/immodules.cache"
grep -q '^"fcitx" ' "$work/immodules.cache"

compare() {
    local label=$1 output result=0
    local marker='GTK3 async serialized dispatch active'
    case "$label" in
        filter-*) marker+=' (filter)' ;;
        snooper-*) marker+=' (snooper)' ;;
    esac
    shift
    echo "Private asynchronous GTK 3 dispatch ($revision, $variant): $label"
    env -u FCITX_ENABLE_SYNC_MODE -u IBUS_ENABLE_SYNC_MODE \
        SCHNELLERTYPE_GTK_COMPARISON="$variant" SCHNELLERTYPE_GTK_BUILD="$work" \
        python3 "$root/tools/verify-linux-desktop.py" --build-dir "$build" --clients gtk-wayland \
        --trace-input "$@" | tee "$work/$label.log" || result=1
    output=$(sed -n 's/^Scratch desktop logs and results: //p' "$work/$label.log")
    if [[ $variant == serialized ]] && ! grep -Fq "$marker" "$output/gtk-wayland.log"; then
        echo "Missing proof of private module dispatch for $label" >&2
        return 1
    fi
    if grep -Eq '^scratch-dispatch (rejected|overlapping)' "$output/gtk-wayland.log"; then
        echo "Dispatch admission or ordering failed" >&2
        return 1
    fi
    if [[ $variant == serialized && $label == transitions ]]; then
        python3 "$root/tools/gtk-dispatch-times.py" "$output/gtk-wayland.log" || return 1
    fi
    if [[ $variant == serialized && $label == focus ]]; then
        local forwarded
        forwarded=$(grep -Fc 'GTK3 async serialized forwarded Tab (' "$output/gtk-wayland.log" || true)
        echo "Forwarded Tab presses dispatched inline: $forwarded"
        if [[ $forwarded != 6 ]]; then
            echo "Expected one forwarded Tab per queued focus transition" >&2
            return 1
        fi
    fi
    return "$result"
}
status=0
if [[ $variant == serialized || $variant == disconnect ]]; then
    echo "Private GTK daemon interruption ($revision)"
    env -u FCITX_ENABLE_SYNC_MODE -u IBUS_ENABLE_SYNC_MODE \
        SCHNELLERTYPE_GTK_FAULT=1 SCHNELLERTYPE_GTK_COMPARISON=serialized \
        SCHNELLERTYPE_GTK_BUILD="$work" \
        python3 "$root/tools/verify-linux-desktop.py" --build-dir "$build" \
        --clients gtk-wayland --trace-input | tee "$work/disconnect.log" || status=1
    output=$(sed -n 's/^Scratch desktop logs and results: //p' "$work/disconnect.log")
    if [[ -n $output && -f "$output/gtk-wayland.log" ]]; then
        grep '^fault ' "$output/gtk-wayland.log" || status=1
    else
        status=1
    fi
    if [[ $variant == disconnect ]]; then exit "$status"; fi
fi
transitions=(--gtk-transitions --gtk-delivery-repeats 3 --gtk-delivery-backlog --key-delay-ms 5)
if [[ $variant == serialized ]]; then
    echo "Installed asynchronous GTK 3 dispatch: transitions"
    env -u FCITX_ENABLE_SYNC_MODE -u IBUS_ENABLE_SYNC_MODE -u SCHNELLERTYPE_GTK_COMPARISON \
        -u SCHNELLERTYPE_GTK_BUILD -u GTK_IM_MODULE_FILE \
        python3 "$root/tools/verify-linux-desktop.py" --build-dir "$build" --clients gtk-wayland \
        --trace-input "${transitions[@]}" || status=1
fi
SCHNELLERTYPE_GTK_RESET_TRACE=1 compare transitions "${transitions[@]}" || status=1
compare rapid --gtk-delivery-repeats 6 --gtk-delivery-backlog --key-delay-ms 5 || status=1
compare spanish --gtk-delivery-repeats 6 --gtk-delivery-backlog --gtk-spanish-clear --key-delay-ms 20 || status=1
compare focus --gtk-delivery-repeats 6 --gtk-delivery-backlog --gtk-focus --key-delay-ms 5 || status=1
if [[ $variant == serialized ]]; then
    compare profiles --standalone --automatic-profiles || status=1
    # Keep the default matrix. Exercise both entry points independently in
    # fresh editor processes and require a marker from the actual callback.
    for route in filter snooper; do
        (
            if [[ $route == filter ]]; then
                export FCITX_DISABLE_SNOOPER=1
            else
                export FCITX_DISABLE_SNOOPER=0 IBUS_DISABLE_SNOOPER=0 FCITX_NO_SNOOPER_APPS='^$'
            fi
            failed=0
            compare "$route-rapid" --gtk-delivery-repeats 2 --gtk-delivery-backlog --key-delay-ms 5 || failed=1
            compare "$route-spanish" --gtk-delivery-repeats 2 --gtk-delivery-backlog --gtk-spanish-clear --key-delay-ms 20 || failed=1
            exit "$failed"
        ) || status=1
    done
fi
exit "$status"
