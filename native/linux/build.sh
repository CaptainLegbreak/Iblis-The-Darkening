#!/bin/bash
# The Darkening's native code for the Linux engine: darkening.so and darkening_diablo.so, which Iblis Engine loads beside
# the .dll the manifest names (Iblis-Engine docs/LINUX.md). The Windows build is CMakeLists.txt's.
#     native/linux/build.sh IBLIS_ENGINE_INCLUDE OUT
set -eu
HERE=$(cd "$(dirname "$0")/.." && pwd); INC=$1; OUT=$(mkdir -p "$2" && cd "$2" && pwd)
CXX=${CXX:-clang++}
# As MSVC compiles them: its extensions, signed char, wrapping integers, no aliasing or missing-return assumptions
FLAGS=(-c -O1 -std=c++17 -fPIC -w -fms-extensions -fdeclspec -fsigned-char -fno-strict-aliasing -fwrapv -fno-strict-return
       -fno-delete-null-pointer-checks -fvisibility-inlines-hidden -include windows.h -I"$HERE/linux" -I"$HERE/src" -I"$INC")
for lib in darkening darkening_diablo; do
  O=$OUT/obj-$lib; mkdir -p "$O"; DEF=(); [ $lib = darkening ] && DEF=(-DHELLFIRE)
  for f in "$HERE"/devilution/Source/*.cpp "$HERE"/src/*.cpp; do
    X=(); case $f in */items.cpp) X=(-include "$HERE/src/items_names.h");; esac
    echo "$CXX ${FLAGS[*]@Q} ${DEF[*]@Q} ${X[*]@Q} '$f' -o '$O/$(basename "$f" .cpp).o'"
  done | xargs -d '\n' -P "$(nproc)" -I{} bash -c '{}'
  $CXX -shared -Wl,-Bsymbolic -Wl,-z,defs -o "$OUT/$lib.so" "$O"/*.o -ldl -lm
  echo "$OUT/$lib.so"
done
