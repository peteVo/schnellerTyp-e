#!/usr/bin/env bash
# Private GTK 3 comparison only. Never install the module or change the session.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
build=$(realpath "${1:?expected probe build directory}")
source_dir=$(realpath "${2:?expected fcitx5-gtk 5.1.8 checkout}")
revision=ecd41935f2dbc2afbd6854dcd786234ecde60c35
test "$(git -C "$source_dir" rev-parse HEAD)" = "$revision"
work=$(mktemp -d "$build/gtk-order.XXXXXX")
mkdir "$work/src"
git -C "$source_dir" archive "$revision" | tar -xf - -C "$work/src"
variant=${3:-serialized}
case "$variant" in
    serialized) patch --batch --fuzz=0 -p1 -d "$work/src" < "$root/tools/gtk3-dispatch.patch" ;;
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
        --trace-input "$@" | tee "$work/$variant-$label.log" || result=1
    output=$(sed -n 's/^Scratch desktop logs and results: //p' "$work/$variant-$label.log")
    if [[ $variant != upstream ]] && ! grep -Fq "$marker" "$output/gtk-wayland.log"; then
        echo "Missing proof of private module dispatch for $label" >&2
        return 1
    fi
    if [[ $variant == serialized && $label == focus ]]; then
        local forwarded
        forwarded=$(grep -Fc 'GTK3 async serialized forwarded Tab (' "$output/gtk-wayland.log" || true)
        echo "Forwarded Tab presses dispatched inline: $forwarded"
        if [[ $forwarded != 6 ]]; then
            echo "Expected one forwarded Tab per queued focus transition" >&2
            return 1
        fi
    elif [[ $variant == batched && $label == focus ]]; then
        local returned
        returned=$(grep -Fc 'GTK3 async returned Tab via reply' "$output/gtk-wayland.log" || true)
        echo "Unhandled Tab presses dispatched after batched commit: $returned"
        if [[ $returned != 6 ]]; then
            echo "Expected one returned Tab per queued focus transition" >&2
            return 1
        fi
    fi
    return "$result"
}
compare_bursts() {
    compare rapid --gtk-delivery-repeats 6 --gtk-delivery-backlog --key-delay-ms 5 || status=1
    compare spanish --gtk-delivery-repeats 6 --gtk-delivery-backlog --gtk-spanish-clear --key-delay-ms 20 || status=1
    compare focus --gtk-delivery-repeats 6 --gtk-delivery-backlog --gtk-focus --key-delay-ms 5 || status=1
    compare commit-focus --gtk-delivery-repeats 3 --gtk-delivery-backlog --gtk-commit-focus --key-delay-ms 5 || status=1
    if [[ $variant != upstream ]]; then
        compare password --password-repeats 15 --key-delay-ms 5 || status=1
        compare commit-tab --gtk-delivery-repeats 3 --gtk-delivery-backlog --gtk-commit-focus --gtk-focus --key-delay-ms 5 || status=1
        compare return-tab --gtk-delivery-repeats 3 --gtk-delivery-backlog --gtk-commit-focus --gtk-focus --gtk-commit-return --key-delay-ms 5 || status=1
        compare early-return --gtk-delivery-repeats 3 --gtk-delivery-backlog --gtk-early-return --key-delay-ms 5 || status=1
    fi
}
status=0
compare_bursts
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
    # Keep every unbatched run. Only the private editor in these
    # additional sessions requests ProcessKeyEventBatch.
    variant=batched
    compare_bursts
fi
exit "$status"
