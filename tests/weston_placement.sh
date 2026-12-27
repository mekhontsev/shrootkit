#!/bin/sh
# Exercise the installed desktop shell, XWM and Xwayland without a parent display.
set -eu
tests_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' 0
trap 'exit 130' INT
${CC:-cc} -Wall -Wextra "$tests_dir/weston_placement.c" -o "$work/placement" -lX11
printf '[autolaunch]\npath=%s/placement\nwatch=true\n' "$work" >"$work/test.ini"

# Weston watches the client but does not propagate its exit status.
export XDG_RUNTIME_DIR="$work" HOME="$work"
if ! timeout 15s weston --backend=headless --renderer=pixman --width=800 --height=600 \
        --xwayland --config="$work/test.ini" >"$work/log" 2>&1 ||
        ! grep -qx 'X11 placement: passed' "$work/log" ||
        grep -q 'BUG: finalizing a layer' "$work/log"; then
    cat "$work/log" >&2
    exit 1
fi
echo 'Weston X11 placement and teardown: passed'
