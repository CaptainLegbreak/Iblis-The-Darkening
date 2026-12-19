# The player's converter

How the Darkening becomes a mod of code and tables only, its art and sound made on the player's machine from his own
Diablo and Hellfire archives the first time the game starts.

## The decision (owner, 2026-12-18)

- "I want this mod to run purely off code and diablo 1 and hellfire mpqs": the mod's zip holds its code (the native
  libraries), its tables and its text, and none of Blizzard's art or sound, converted or not.
- The conversion is done **once, into a local cache** (the owner's choice of three: once into a cache, every start, or
  a separate tool), the first time the game starts with the mod, and again only when the mod's converter changes.
- It is done by **native code** in the mod, not by the Python tools (the owner's choice, of shipping the Python tools
  with a private Python, native code, or Python first and native later). The Python tools stay the maintainers' tools
  and the reference the native converter is checked against.

## Where it starts from (2026-12-18)

The Python pipeline (BUILDING.md, "Building the mod (players)") run from the owner's GOG copy of Diablo and Hellfire
(DIABDAT.MPQ md5 011bc6518e6166206231080a4440b373; hellfire.mpq, hfmonk.mpq, hfmusic.mpq, hfvoice.mpq) on a two-core
Linux box, each step timed:

| Step | Time | Made |
|---|---|---|
| convert_sprites | 395 s | 2000 of 2001 sprites (monsters\darkmage\dmagew.cl2 is cut short in the archive itself), 24 colour-table folders, 39 palettes |
| convert_levels | 8 s | the eight tilesets and their levels |
| convert_ui | 7 s | 89 pictures, 4 font tables |
| extract_media | 48 s | 1419 sounds, music and videos (418 MB) |
| build (pack_assets) | 4 s | 3818 files copied into the pack |

About eight minutes in Python; the native converter should take about a minute, with a progress bar, resumable.

What the run showed:

- Of the 3875 files that both this run's pack and the owner's art pack (work\out\pack, made by earlier sessions) hold,
  3846 are the same byte for byte, and the 29 that differ are tables the mod ships itself (and two item pictures,
  remade on 2026-12-18): the conversion is deterministic, and the Python output is a sound reference.
- The players' steps in BUILDING.md no longer make the whole pack: classic_inventory reads the maintainers' tables
  (out/tables/hellfire/arrays/InvRect.tsv), and engine_pack wants missile art (missiles\rglows1.dc6) no step converts.
  The owner's art pack also holds 240 files no players' step makes, most of which nothing names (left from earlier
  runs). The converter's target is therefore what the mod uses, listed file by file (below), not that folder.

## How it works

**The engine (Iblis-Engine):** a mod's manifest names its converter:

    "convert": { "library": "native\\darkening_convert.dll", "version": "<the converter's version>",
                 "sources": [ { "file": "DIABDAT.MPQ" }, { "file": "hellfire.mpq", "optional": true }, ... ] }

At start, before the mod's files are read, the engine looks for the cache (under %LOCALAPPDATA%\IblisEngine, named by
the mod and the version). If it isn't complete, the engine finds the sources (the game folder, its hellfire folder,
then the GOG install the registry names), shows a progress screen, and calls the library's one export,
`IblisModConvert`, with a host: read a file from a source archive (through Storm, which reads Diablo's archives as it
reads Diablo II's), read a file of the mod itself, write a file into the cache, report progress, ask whether to stop.
A cache left half done is carried on from where it stopped. Then the cache is a layer of the mod: a file the game asks
for and the mod's zip doesn't hold is served from it.

**The mod (this repository):** `convert/`, C++ of the repository's own (not Devilution's code, which stays in
`native/` under its own licence), built into `native\darkening_convert.dll`. It does what the Python tools do, in the
same order, each part checked against them:

1. Diablo's sprites (CEL and CL2, with their colour tables) to DC6: `d1sprite.py`, `dc6.py`, `convert_sprites.py`.
2. The tilesets and levels: `d1gfx.py`, `convert_levels.py`, `d1_levels.py`, `d1_duns.py`.
3. The UI art and fonts: `convert_ui.py`.
4. Sounds, music and videos: `extract_media.py`, `d2_wav.py`.
5. What the pack makes from those: the inventory panels (`classic_inventory.py`), the item pictures
   (`translate_items.py`), the four classes' figures (`player_sprites.py`), monsters (`monster_pack.py`), objects
   (`object_pack.py`), missiles and spells (`missile_pack.py`, `spell_pack.py`), and the art `engine_pack.py` cuts
   for the panels.

**The check:** the maintainers' build writes `convert/expected.txt`, every file the converter must make with its
size and hash (numbers, not art: it may be committed), from the Python pipeline run on their own copy. The converter
checks its output against it; a player whose archives differ (another version of Diablo) is told which files came out
different. A part is done when its files match the list.

## Building and checking it

    cmake -S convert -B convert/build -G Ninja -DIBLIS_ENGINE_INCLUDE=<Iblis-Engine>/engine/include   # MSVC, for x64
    ninja -C convert/build                       # darkening_convert.dll and darkening_convert_cli.exe

The maintainers' round, on their own copy of Diablo and Hellfire:

1. Build the full pack as before (`tools/engine_pack.py ... --art ...`, no `--convert`).
2. `tools/convert_recipe.py --pack <that pack> --listfile <listfile> DIABDAT.MPQ hellfire.mpq hfmonk.mpq hfmusic.mpq
   hfvoice.mpq` rewrites `mod/convert/recipe.txt` and `expected.txt`, checking every line's operation gives the pack's
   file byte for byte; commit them.
3. `darkening_convert_cli --mod mod --out <a folder> --source DIABDAT.MPQ=<path> ...` makes the files natively; they
   must be the pack's, byte for byte.
4. The pack for players: `tools/engine_pack.py ... --convert convert/build` adds the converter, the recipe and the
   manifest's `"convert"`, and leaves out what the recipe makes.

## Order of work

1. The engine's side: the manifest key, the cache, the progress screen and the file layer, with the converter's
   first part, the sounds, music and videos (step 4), copied out of the archives. **Done 2026-12-18** (Iblis-Engine
   PR 673; here `convert/`, `tools/convert_recipe.py`, `mod/convert/`): 1419 files (286 copied as they are, 1133
   rewritten as 16-bit 22,050 Hz), made in 1.5 to 2 seconds where the Python steps take over a minute, identical byte
   for byte to the Python pack's; the player's pack is 393 MB where it was 745.
2. The sprites (step 1), the bulk of the time. **Done 2026-12-18**: the recipe finds every file of the pack that an
   operation makes from the archives by its bytes, wherever the pack puts it. 3601 files: 2004 sprites as DC6
   (`dc6`, rules/art_fix.json's corrections as settings), 24 colour-table folders (`cat256`), 35 level palettes
   (`palbgr`), 405 copied as they are and the 1133 sounds. Natively 18 seconds on two cores where the Python's sprites
   take about 7 minutes (`convert_recipe.py` itself takes 14, as it runs the Python on every sprite); every file
   identical to the Python pack's. The player's pack is down to 239 MB. The sprites the pack's own steps redraw
   (player_sprites, monster_pack, object_pack and the like: about 3000 DC6 and the COF files) are step 5's.
3. The tilesets, levels and UI (steps 2 and 3). **Done 2026-12-18**: the menu pictures (89 PCX, Diablo's and
   Hellfire's) as DC6 and pal.dat (`pcxdc6`, `pcxpal`), every one identical to the Python's; the level files the game
   reads (DUN, TIL, SOL, AMP) and the tile CELs and MINs were already copies. The pack for players leaves out what only
   the build reads: the level JSONs of tools/convert_levels.py and the menu step's ui_art.json (nothing in native/ or
   the engine opens them; the game reads the DUN, TIL, SOL and AMP, native/src/darkening_native.cpp). engine_pack.py
   never copies an `_old` folder (one had come in with the owner's art pack). 3779 files, 9 seconds natively.
4. The pack's own art (step 5), part by part. **Done 2026-12-18**: the sprites the pack's steps make from the
   converted ones (the classes, monsters, towners, missiles, objects, spells, inventory pictures and panels) take
   frames out of them, raise them, set them on a canvas, cut the objects' floors, fit the widest missiles, turn the
   fades round and change their colours to Diablo II's; `tools/convert_derived.py` finds, for each, which frames of
   which converted sprites and how, and the recipe's `dc6map`, `dc6pad` and `dc6scale` lines have the converter do the
   same (the spell icons rescaled, with Diablo II's own icons from the player's d2data.mpq). The colours go to Diablo
   II's Act I palette, read from d2data.mpq (a new source, in the game's folder). The levels' .d1pal files are
   `d1pal`, the tile sheets `tiles` (Diablo's pillars drawn from each tileset's CEL and MIN) and Old Tristram's squares
   `town`. 6818 files, about 22 seconds natively on two cores, every one identical to the Python's.
5. The pack without art. **Done 2026-12-18**: `tools/engine_pack.py --convert` leaves out everything the recipe makes,
   the build's own files (the level JSONs, ui_art.json, the inventory panels' preview PNGs) and any `_old` folder. The
   player's pack is 1.3 MB: the manifest, the tables, the strings, the COF and animdata files (frame counts, speeds
   and boxes) and the code. Checked in game from an empty cache: the conversion (45 s under Wine), the Diablo Warrior
   in the Rogue Encampment, Old Tristram and the Cathedral drawn from the converted files.