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
patch --batch --fuzz=0 -p1 -d "$work/src" < "$root/tools/gtk3-dispatch.patch"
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
    shift
    echo "Private asynchronous GTK 3 dispatch ($revision): $label"
    env -u FCITX_ENABLE_SYNC_MODE -u IBUS_ENABLE_SYNC_MODE GTK_IM_MODULE_FILE="$work/immodules.cache" \
        python3 "$root/tools/verify-linux-desktop.py" --build-dir "$build" --clients gtk-wayland \
        --trace-input "$@" | tee "$work/$label.log" || result=1
    output=$(sed -n 's/^Scratch desktop logs and results: //p' "$work/$label.log")
    if ! grep -Fq 'GTK3 async serialized dispatch active' "$output/gtk-wayland.log"; then
        echo "Missing proof of private module dispatch for $label" >&2
        return 1
    fi
    return "$result"
}
status=0
compare rapid --gtk-delivery-repeats 6 --gtk-delivery-backlog --key-delay-ms 5 || status=1
compare spanish --gtk-delivery-repeats 6 --gtk-delivery-backlog --gtk-spanish-clear --key-delay-ms 20 || status=1
compare profiles --standalone --automatic-profiles || status=1
exit "$status"
