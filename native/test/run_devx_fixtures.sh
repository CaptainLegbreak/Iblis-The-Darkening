#!/bin/sh
# Builds the Darkening's generators both ways (Diablo, Hellfire) with devx_fixtures.cpp and runs them under Wine
# against DevilutionX's level fixtures.
#   sh native/test/run_devx_fixtures.sh DEVILUTIONX_CHECKOUT MOD_FOLDER
# DEVILUTIONX_CHECKOUT: a clone of github.com/diasurgical/devilutionX (only test/ is read); MOD_FOLDER: the engine mod
# folder the Darkening's tools built (its converted TIL and DUN files). Needs MSVC's cl and link on PATH (msvc-wine).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
NATIVE=$(dirname "$HERE")
DEVX=$1
MOD=$2
ENGINE_INCLUDE=${IBLIS_ENGINE_INCLUDE:-$NATIVE/../../iblis-engine/engine/include}
WORK=$(mktemp -d)
python3 "$HERE/devx_cases.py" "$DEVX" "$WORK/cases.inc"
winpath() { echo "Z:$(cd "$1" && pwd)\\" | sed 's|/|\\|g'; }
for build in diablo hellfire; do
	DEF=""
	[ $build = hellfire ] && DEF="/DHELLFIRE"
	mkdir -p "$WORK/$build"
	for f in "$NATIVE"/devilution/Source/*.cpp "$NATIVE/src/darkening_native.cpp" "$HERE/devx_fixtures.cpp"; do
		cl /nologo /c /O2 /EHs $DEF /I"$NATIVE/src" /I"$ENGINE_INCLUDE" /I"$WORK" "$f" /Fo"$WORK/$build/$(basename "$f" .cpp).obj" >/dev/null
	done
	link /nologo /OUT:"$WORK/$build/devx_fixtures.exe" "$WORK"/$build/*.obj >/dev/null
	wine "$WORK/$build/devx_fixtures.exe" "$(winpath "$MOD")" "$(winpath "$DEVX/test/fixtures")" || true
done
