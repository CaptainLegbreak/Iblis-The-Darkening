# Iblis: The Darkening

Diablo I and Hellfire played inside Diablo II, on [Iblis Engine](https://github.com/CaptainLegbreak/Iblis-Engine):
Old Tristram, the Cathedral, Catacombs, Caves and Hell, the Hive and the Crypt, and the Warrior, Rogue, Sorcerer
and Monk, with Diablo II's controls, items, skills and multiplayer. The mod's design is `IBLIS_MODS_DESIGN_r5.md`
§6.2 and `IBLIS_CLASS_SKILLS.md` on the owner's Drive.

## No game files in this repository

The mod is built from **the player's own** Diablo I and Hellfire files (`DIABDAT.MPQ`, and for Hellfire
`hellfire.mpq`, `hfmonk.mpq`, `hfmusic.mpq`, `hfvoice.mpq`), converted on the player's machine, the way
DevilutionX works. This repository holds the converter, the data that is ours (tables, design), and docs. It never
holds Blizzard's art, sound, video, text or level data, converted or not; `out/` and every archive and asset
extension are git-ignored for that reason.

## Layout

- `tools/`: the converter. `mpq.py` reads Diablo I's archives (with `blast.py`, the PKWARE explode they use),
  `inventory.py` is step 1 of the pipeline, `d1gfx.py` decodes the level graphics, `render_town.py` and
  `palettes.py` make the first previews.
- `docs/PIPELINE.md`: what gets converted to what, in which order, and the decisions still open.
- `out/`: local output on the player's machine (ignored).

## Running it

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

Pillow is needed for the PNGs.
