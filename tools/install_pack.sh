#!/bin/bash
# Rebuild the Darkening's pack for Iblis Engine (tools/engine_pack.py) and install it into a game folder's
# Mods/iblis-darkening. FULL=1 installs the whole pack (the first time, or after the art changed); otherwise the art
# already there is kept. Each run replaces the tables, strings, manifest, the converted
# art the pack makes (missiles, monsters, objects, UI) and the native libraries. Nothing here is committed: the inputs are the
# player's own files (docs/HANDOFF.md, "What you need from the owner's PC").
#
#   ART=out/pack/darkening D2PAL=<act1 pal.dat> GAME=<Diablo II folder> tools/install_pack.sh
#
# ART    the pack tools/build.py made from the player's Diablo and Hellfire files (art and sound)
# D2PAL  Diablo II's data/global/palette/act1/pal.dat, from the player's own MPQs
# GAME   the Diablo II folder the engine runs in (its Patch_D2.mpq is read for Diablo II's tables)
# KEYS   optional: a JSON {table: [key column, [keys]]} of Diablo II's own rows, to check new keys against
#        (without it they are read from GAME's MPQs)
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
: "${ART:?set ART to the tools/build.py pack}" "${D2PAL:?set D2PAL to act1 pal.dat}" "${GAME:?set GAME to the Diablo II folder}"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
cd "$HERE"
python3 tools/engine_pack.py --out "$OUT" --art "$ART" --d2-pal "$D2PAL" --native native/build --d2-data "$GAME" \
    ${KEYS:+--d2-keys "$KEYS"} > "$OUT.log" 2>&1 || { tail -20 "$OUT.log"; exit 1; }
M="$GAME/Mods/iblis-darkening"
if [ -n "$FULL" ]; then
    mkdir -p "$M"
    cp -a "$OUT/." "$M/"
fi
for d in animdata patches strings data/darkening data/global/excel data/global/items data/global/missiles data/global/monsters data/global/objects data/global/sfx data/global/ui data/global/darkening/levels; do
    mkdir -p "$M/$d"
    cp -a "$OUT/$d/." "$M/$d/"
done
cp "$OUT/deferred.txt" "$OUT/manifest.json" "$M/"
mkdir -p "$M/native"
cp native/build/*.dll "$M/native/"
echo "installed into $M (report: $OUT.log)"
