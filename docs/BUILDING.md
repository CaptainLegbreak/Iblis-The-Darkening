# Building The Darkening

For maintainers. Players need none of this: the mod converts its art from their own files at the first start
(docs/CONVERTER.md). Moved here from the README on 2026-12-18.

## Building the mod (players)

Nothing to build (owner, 2026-12-18: "I want this mod to run purely off code and diablo 1 and hellfire mpqs").
It runs on Windows (64-bit) with Iblis Engine 0.1.0 or newer: its native code is Windows DLLs, so it doesn't load on
Iblis Engine's Linux build yet. A tester preview, engine and mod together, went to the owner on 2026-12-18; there is
no public release yet (docs/HANDOFF.md, "Latest"). The
pack for players holds the code and the tables, no art or sound. At the first start with it, Iblis Engine runs the
Darkening's converter (`convert/`, docs/CONVERTER.md): it makes every picture, sound and video from your own
`DIABDAT.MPQ`, Hellfire's `hellfire.mpq`, `hfmonk.mpq`, `hfmusic.mpq` and `hfvoice.mpq`, and Diablo II's `d2data.mpq`
(for its palette), into a cache under `%LOCALAPPDATA%\IblisEngine\Converted`, with a progress window. That takes under
a minute, once; a new version of the mod makes its cache afresh. The archives are found in the game's folder, a
`hellfire` folder in it, or GOG's install of Diablo. Leave out the Hellfire archives if you don't have Hellfire.

Maintainers build the pack for players from a full pack (the Python steps below) with `tools/engine_pack.py ...
--convert convert/build`, after `tools/convert_recipe.py` has written `mod/convert/` against it (docs/CONVERTER.md,
"Building and checking it"). The Python steps, which make the full pack the recipe is checked against:

    python tools/convert_sprites.py --listfile <listfile> <path>/DIABDAT.MPQ <path>/hellfire/*.mpq --seconds 160
    python tools/convert_levels.py <path>/DIABDAT.MPQ --hellfire <path>/hellfire/hellfire.mpq --listfile <listfile>
    python tools/convert_ui.py --listfile <listfile> <path>/DIABDAT.MPQ <path>/hellfire/hellfire.mpq
    python tools/extract_media.py --listfile <listfile> <path>/DIABDAT.MPQ <path>/hellfire/*.mpq
    python tools/classic_inventory.py
    python tools/build.py --d2 <Diablo II>/patch_d2.mpq      # out/pack/darkening/; run again until pack_assets says done
    python tools/belzebub_maps.py <"Diablo 1 HD MOD"> out/pack/darkening/data/global/darkening/art/levels   # The Darkening 2 only: its quests' maps

Pillow is needed, and numpy for The Darkening 2 (tools/old_butcher.py).

## The pack for Iblis Engine's mod loader

`tools/engine_pack.py` writes the mod as Iblis Engine loads it (Iblis-Engine `docs/MODDING.md`): `manifest.json`
with the four classes, patch tables (`patches/base/`), `strings/darkening.json`, and `deferred.txt` listing the
rows that wait on a step of the engine framework (Iblis-Engine `docs/DARKENING.md`). Every row is checked to be new to
Diablo II's tables: their keys are read from the player's Patch_D2.mpq, d2exp.mpq and d2data.mpq (`--d2-data`), or
given with `--d2-keys`; `--art` copies the art and sound a `build.py` pack holds.
`tools/install_pack.sh` builds it and installs it into a game folder's `Mods/iblis-darkening` (docs/HANDOFF.md,
"Building"); with `ZIP=1` it installs it as one file, `Mods/iblis-darkening.zip` (`tools/zip_pack.py`; owner,
2026-12-15: "make it less files"), which Iblis Engine reads as it reads the folder, unpacking each file once into its
cache under `%LOCALAPPDATA%\IblisEngine\ModCache` the first time the game asks for it (Iblis-Engine `docs/MODDING.md`,
E1). A game folder has the folder or the zip, never both; `ZIP=1` moves a folder it finds into `_old`. Where the work stands and what's next: docs/HANDOFF.md.
With the pack's player art (from `--art`, or `--plrgfx`) the four classes become whole-sprite players drawn from
Diablo I's own figures (`tools/player_sprites.py`, engine framework step D2): their own folders (DW, DR, DS, DM),
one-layer COFs, sets picked by armour weight, weapon and shield, Diablo I's timing and hit frames in
`animdata/darkening_classes.txt`. `--d2-pal` (Diablo II's `data/global/palette/act1/pal.dat`) gives them Diablo II's
colours; without the art they are drawn as the Barbarian, Amazon, Sorceress and Assassin.
With the pack's level art and `--d2-pal`, Diablo I's levels go on the engine's Diablo I tile layer
(`tools/d1_levels.py`, engine framework steps D4 and D4b), in Diablo I's own colours: Old Tristram, reached by Diablo's
red portal in a corner of the Rogue Encampment, and the 28 places below and beside it (Diablo's 16 levels, Hellfire's 8,
the four quests' set levels).

## Making the tables (maintainers)

The tables in `mod/` were first made from the owner's copies of Diablo I and Hellfire by the steps below, then frozen
into `mod/` with `tools/freeze.py`, which also marks what is Hellfire's. Players never run these. From here on the
tables in `mod/` are the mod's own, edited there; the rules files in `rules/` record why each value is what it is.


    python tools/blast.py        # self-test
    python tools/inventory.py --listfile <a Diablo I listfile> <path>/DIABDAT.MPQ <path>/hellfire/hellfire.mpq ...
    python tools/render_town.py <path>/DIABDAT.MPQ                       # out/old_tristram.png
    python tools/palettes.py --listfile <listfile> <path>/DIABDAT.MPQ <path>/hellfire/hellfire.mpq
    python tools/convert_sprites.py --listfile <listfile> <path>/DIABDAT.MPQ <path>/hellfire/*.mpq --seconds 160
    python tools/convert_levels.py <path>/DIABDAT.MPQ --hellfire <path>/hellfire/hellfire.mpq --listfile <listfile>
    python tools/convert_ui.py --listfile <listfile> <path>/DIABDAT.MPQ <path>/hellfire/hellfire.mpq
    python tools/extract_media.py --listfile <listfile> <path>/DIABDAT.MPQ <path>/hellfire/*.mpq
    python tools/exetables.py discover-anims <path>/Diablo.exe <DevilutionX source zip>   # once per program (layout)
    python tools/exetables.py extract <path>/Diablo.exe <path>/hellfire/hellfire.exe   # out/tables/
    python tools/translate_monsters.py --game hellfire --d2 <Diablo II>/patch_d2.mpq      # out/d2/tables/
    python tools/exetables.py discover-missiles <path>/Diablo.exe <DevilutionX assets/txtdata>   # once (layout)
    python tools/exearrays.py discover <path>/Diablo.exe <devilution checkout> --label diablo        # once (layout)
    python tools/exearrays.py discover <path>/hellfire.exe <devilution checkout> --label hellfire --hellfire
    python tools/exearrays.py extract <path>/Diablo.exe <path>/hellfire.exe                         # out/tables/*/arrays/
    python tools/exestrings.py extract <Diablo.exe> <hellfire.exe>           # the interface text in the code (stores, panels, items)
    python tools/translate_spells.py --game hellfire --d2 <Diablo II>/patch_d2.mpq
    python tools/translate_items.py --game hellfire --d2 <Diablo II>/patch_d2.mpq --objcurs out/d2/data/inv
    python tools/translate_classes.py --game hellfire --d2 <Diablo II>/patch_d2.mpq
    python tools/translate_objects.py --game hellfire --d2 <Diablo II>/patch_d2.mpq
    python tools/translate_towners.py --game hellfire        # after translate_items.py
    python tools/classic_inventory.py                        # the classic inventory panels and layout
    python tools/translate_quests.py --game hellfire         # after translate_items.py
    python tools/translate_levels.py --game hellfire         # after translate_monsters.py
    python tools/translate_missiles.py --game hellfire --d2 <Diablo II>/patch_d2.mpq
    python tools/translate_sounds.py --game hellfire         # after the monsters, items and missiles
    python tools/darkening.py drops --d2 <Diablo II>/patch_d2.mpq                           # out/d2/mod/ (layer 3)
    python tools/darkening.py trees                                                         # out/d2/mod/ (layer 3)
    python tools/darkening.py uniques                                                       # out/d2/mod/ (layer 3)
    python tools/darkening.py books --d2r <D2R extract>/data/global/excel/armor.txt         # out/d2/mod/ (layer 3)
    python tools/darkening.py keys                                                          # after books: key and quest items
    python tools/darkening.py shrines --d2 <Diablo II>/patch_d2.mpq                        # out/d2/mod/ (layer 3)
    python tools/darkening.py elixirs                                                       # out/d2/mod/ (layer 3)
    python tools/darkening.py cutquests --archives <path>/DIABDAT.MPQ \
        --transcripts <your sheet of the cut lines' words>                                  # Diablo I's cut quests, checked; the words only reach out/
    python tools/unused_art.py --diabdat <path>/DIABDAT.MPQ                                  # the unused pictures sheet
    python tools/translate_strings.py --game hellfire --d2 <Diablo II>/patch_d2.mpq   # after layer 3: names into string tables
    python tools/assemble.py --d2 <Diablo II>/patch_d2.mpq                            # last: the content pack, out/pack/darkening/
    python tools/pack_assets.py --limit 150      # the graphics and sounds into the pack, checked (run again until it says done)
    python tools/d2fields.py --codex <Iblis-Codex checkout>                           # only when Iblis Codex's table code changes
    python tools/freeze.py --into mod                                                 # copy the finished tables into mod/, marking Hellfire's
    python tools/d1_monster_numbers.py                                                # then 1.0's monsters on Diablo's own numbers (2026-12-07)
    python tools/d1_item_numbers.py                                                   # and 1.0's item bases (2026-12-07)
    python tools/d1_affix_numbers.py                                                  # and 1.0's affix and unique levels (2026-12-07)
    python tools/d1_book_list.py                                                      # and 1.0's book list, Diablo's (2026-12-07)

Pillow is needed for the PNGs.
