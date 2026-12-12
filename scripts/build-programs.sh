#!/bin/sh
# Build every ready-to-run program in this repository into one folder,
# with an MD5SUMS.txt beside them. The release workflow uses it; it runs
# the same on a PC.
#
#   scripts/build-programs.sh /path/to/pico-sdk [out-dir]
#
# A program is any folder under examples/ (and bluetooth/btpair) with a
# CMakeLists.txt, except the ones listed in NOT_PROGRAMS: demonstrations
# for programmers, not things to run.
set -eu

NOT_PROGRAMS="stackguard showpic"

sdk="${1:?usage: $0 /path/to/pico-sdk [out-dir]}"
here="$(cd "$(dirname "$0")/.." && pwd)"
out="${2:-$here/build/programs}"
work="$here/build/work"
mkdir -p "$out" "$work"

for dir in "$here/bluetooth/btpair" "$here"/examples/*/; do
    dir="${dir%/}"
    name="$(basename "$dir")"
    [ -f "$dir/CMakeLists.txt" ] || continue
    case " $NOT_PROGRAMS " in *" $name "*) continue ;; esac

    echo "== $name"
    cmake -S "$dir" -B "$work/$name" -G Ninja \
        -DPICO_SDK_PATH="$sdk" -DCMAKE_BUILD_TYPE=Release >"$work/$name.log" 2>&1 \
        || { cat "$work/$name.log"; exit 1; }
    ninja -C "$work/$name" >>"$work/$name.log" 2>&1 \
        || { tail -40 "$work/$name.log"; exit 1; }
    cp "$work/$name/$name.uf2" "$out/"
done

cd "$out"
md5sum *.uf2 > MD5SUMS.txt
cat MD5SUMS.txt
