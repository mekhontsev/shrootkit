#!/bin/sh
# Test the actual frame implementation from an existing Weston build.
set -eu
[ "$#" -eq 2 ] || { echo "Usage: $0 WESTON_SOURCE WESTON_BUILD" >&2; exit 2; }
source_dir=$1
build_dir=$2
tests_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' 0
trap 'exit 130' INT
trap 'exit 143' TERM
flags=$(pkg-config --cflags --libs wayland-client cairo pangocairo fontconfig pixman-1 libpng)
# pkg-config emits compiler arguments, not one shell argument.
${CC:-cc} -Wall -Wextra -I"$source_dir" -I"$build_dir" \
    "$tests_dir/weston_frame.c" \
    "$build_dir/shared/libcairo-shared.a" "$build_dir/shared/libshared.a" \
    $flags -lm -Wl,--wrap=malloc,--wrap=free -o "$work/frame"
WESTON_DATA_DIR="$source_dir/data" "$work/frame"
