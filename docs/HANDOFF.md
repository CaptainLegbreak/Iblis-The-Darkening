# Handoff: Iblis: The Darkening, asset work (updated 2026-11-30, 02:30 PT)

For the chat that picks this up on the owner's PC. Read `README.md` and `docs/PIPELINE.md` first.

## Where it stands

- Repo started 2026-11-30 (commit 0bc5b9f on `main`).
  - `tools/blast.py`: PKWARE explode, a port of zlib's blast.c; self-test passes.
  - `tools/mpq.py`: an MPQ reader for Diablo I and Hellfire archives. **Works on the owner's files as written**
    (all five archives; every file is imploded or stored, no wave compression).
  - `tools/inventory.py`: step 1, the archives listed by kind. Run 2026-11-30; results in PIPELINE.md.
  - `tools/d1gfx.py`: decoders for PAL, the level CEL (all six piece encodings), MIN, TIL and DUN.
  - `tools/render_town.py`: **Old Tristram rendered from the owner's DIABDAT.MPQ** (5,888 x 3,168 PNG, 9 s).
  - `tools/palettes.py`: the palette comparison for decision 3 (settled: see PIPELINE.md).
  - `tools/render_dun.py`: every dungeon tileset (Cathedral, Catacombs, Caves, Hell, Crypt, Hive) as a megatile
    atlas, and the fixed quest layouts (Leoric's tomb, Lazarus's lair, the Chamber of Bone, Diablo's lair...).
  - `tools/d1sprite.py` + `tools/preview_sprites.py`: CEL and CL2 sprites (8 directions, widths found from the
    frame headers) with their TRN colour variants: all four classes, monsters, towners, inventory items.
  - `tools/dc6.py` + `tools/convert_sprites.py`: every sprite to DC6 in `out/d2/` (2,000 of 2,001; see
    PIPELINE.md). Long runs on the PC: the shell there stops a command after about 3 minutes and kills anything
    left in the background, so the converter takes `--seconds 160` and continues where it stopped on the next run.
  - `tools/exetables.py` + `tools/exetables_layout.json`: the game data tables read from the owner's Diablo.exe
    and hellfire.exe to `out/tables/` (layer 1 of the data plan in PIPELINE.md). Re-finding the layout needs
    DevilutionX's assets/txtdata as a reference (in `Diablo Mod\DevilutionX-master.zip`); extraction doesn't.
  - `tools/translate_monsters.py` + `rules/monsters.json`: layer 2 for monsters, Diablo I's numbers as Diablo II
    monstats rows for Normal, Nightmare and Hell in `out/d2/tables/`. Reads monstats.txt and monlvl.txt from the
    owner's Diablo II 1.14d `patch_d2.mpq` (`Diablo Mod\Diablo II`); the rules are explained in PIPELINE.md.
    Also writes `darkening_levels.tsv`: each dungeon level's area level beside the nearest Diablo II areas.
  - `tools/translate_items.py` + `rules/items.json`: layer 2 for items, balanced against Diablo II (bases in
    three tiers, affixes and uniques at Diablo II levels, "Heirloom" on same-named uniques, Diablo I pictures) in
    `out/d2/tables/`, `out/d2/darkening/inv/` (pictures) and `out/d2/darkening/flp/` (drop animations);
    `items_report.txt` lists the fits and every exception. `rules/stats.json` defines the Darkening's new item
    stats. The drop-animation table is located once per program with `exetables.py discover-anims`.
  - `tools/translate_spells.py` + `rules/spells.json`: layer 2 for spells, all 51 as Diablo II skill rows on
    Diablo II model skills, with Diablo I's formulas, requirements and the design's trees (`out/d2/tables/`).
  - `tools/darkening.py` + `rules/darkening/`: layer 3, the Darkening's own changes on top of layer 2, written to
    `out/d2/mod/`. `drops` (rules/darkening/drops.json): treasure classes per monster and difficulty at Diablo
    I's rates with Diablo II's rare and unique chances, the bosses' fixed drops, rare-capable affixes,
    spellbooks in Diablo II's equipment classes, density 1.5 and the experience dial; `drops_report.txt`.
    `trees` (rules/darkening/classes.json): the class trees on Diablo II's skill pages, the book page, the
    classes and their Hellfire Torch line; `trees_report.txt`.
    `uniques` (rules/darkening/uniques.json): signatures for the Heirlooms too close to their namesakes.
    `books` (rules/darkening/books.json, `--d2r` D2R's armor.txt from `Desktop\Diablo Mod\D2R_EXTRACT`):
    which spells books carry and their grimoire prices.
    `shrines` (rules/darkening/shrines.json): Diablo I's shrines, once per character for the permanent ones.
    `elixirs` (rules/darkening/elixirs.json): a permanent +1 within +5 per attribute per difficulty, any class.
  - `tools/translate_objects.py` + `rules/objects.json`: layer 2 for the objects as Diablo II objects rows, each
    on a Diablo II object of the same role (`out/d2/tables/objects.tsv`, `objects_report.txt`).
  - `tools/classic_inventory.py` + `rules/inventory.json`: the classic (Diablo I) inventory panel extended with
    Diablo II's slots, and its layout (`out/d2/data/inv/classic/`, `out/d2/tables/inventory_classic.tsv`).
  - `tools/preview_classic_ui.py`: a mock-up of the classic screen with Diablo II's extras (`--d2` the Diablo II
    folder), to `out/previews/inv/classic_ui.png`.
  - `tools/translate_missiles.py` + `rules/missiles.json`: layer 2 for the missiles as Diablo II missiles rows
    (`out/d2/tables/missiles.tsv`, `missiles_report.txt`).
  - `tools/translate_sounds.py` + `rules/sounds.json`: layer 2 for the sounds (sounds, monsounds, item, speech and
    class voice tables, `sounds_report.txt`); run after the monsters, items and missiles.
  - `tools/translate_strings.py` + `rules/strings.json`: layer 2 for the text; run after layer 3. Keys every name and line
    into the tables and writes `out/d2/tables/strings.tsv`, `out/d2/data/local/lng/eng/darkening.tbl` and
    `patchstring.tbl` (Diablo II's with the Darkening's added), `strings_report.txt`.
  - `tools/tbl.py`: Diablo II .tbl reader and writer (`dump`, `check`).
  - `tools/unused_art.py` + `rules/unused_art.json`: the 60 unused inventory pictures and what uses them.
  - `darkening.py keys` (`rules/darkening/keys.json`: the Black Reliquary, plus the cut quests' items) and
    `darkening.py cutquests` (`rules/darkening/cut_quests.json`; `cut_items.json` feeds `translate_items.py`,
    the cut quests' monsters `translate_monsters.py`).
  - `tools/assemble.py` + `rules/pack.json`: the content pack (`out/pack/darkening/`, `out/pack/pack_report.txt`,
    `pack_problems.txt`); run last. Checks every cell against `tools/d2_fields.json`, which `tools/d2fields.py`
    makes from an Iblis Codex checkout (field lists and Fog's reader).
  - `tools/translate_levels.py` + `rules/levels.json`: layer 2 for the areas as Diablo II levels, their monster pools
    and Diablo I's ways between them (`out/d2/tables/levels.tsv`, `level_travel.tsv`, `levels_report.txt`).
  - `tools/translate_quests.py` + `rules/quests.json`: layer 2 for the 24 quests, 1:1 with Diablo I (`out/d2/tables/
    quests.tsv`, `quest_talk.tsv`, `quests_report.txt`). It reads the text ids from `tools/exearrays_layout.json`.
  - `tools/translate_towners.py` + `rules/towners.json`: layer 2 for the townspeople and Diablo I's shops
    (`out/d2/tables/towners.tsv`, `shops.tsv`, `shop_items.tsv`, `shop_levels.tsv`, `towners_report.txt`).
  - `tools/translate_classes.py` + `rules/classes.json`: layer 2 for the four classes as Diablo II charstats rows
    (`out/d2/tables/charstats.tsv`, `classes_report.txt`).
  - `tools/exearrays.py` (+ `tools/exearrays_layout.json`): every other initialised table in the programs
    (classes, objects, shrines, quest dialog, townspeople, dungeon patterns, stores, sounds, interface), found
    by matching the Devilution source (github.com/diasurgical/devilution, cloned to scratch on the PC) and read
    from the player's program into `out/tables/<game>/arrays/`. Discovery takes 2-3 minutes a program, close to
    the shell's 3-minute limit; `--towners-only` redoes just the townspeople.
  - `tools/convert_levels.py`: tilesets, collision (SOL) and the 44 fixed layouts plus Old Tristram to
    `out/d2/levels/` (JSON). `tools/extract_media.py`: sounds, music, speech and videos to `out/d2/media/`.
- **Where it runs:** the owner's PC, `Desktop\Diablo Mod\IBLIS_DARKENING_D1\work` (`tools\` is a copy of the
  repo's tools, `out\` the output). The install is `C:\Program Files (x86)\GOG Galaxy\Games\Diablo`. The
  listfile is `Desktop\Diablo Mod\IBLIS_DARKENING_D1\tools\listfile_diablo.txt` + `listfile_hellfire.txt`
  (from earlier extraction work; origin unknown, not committed); concatenated in `work\out\listfile.txt`.
  That folder also has an earlier extraction (`IBLIS_DARKENING_D1\extracted`) and an older reader (`mpq1.py`).
- **Rule:** no game files in the repo, converted or not. Everything the tools produce goes to `out/`, which git
  ignores along with every archive and asset extension.
- **The design** is on the owner's Drive: `IBLIS_MODS_DESIGN_r5.md` §6.2 (the Black Reliquary entry, the campaign,
  the four classes, the hybrid skill model, spellbooks) and `IBLIS_CLASS_SKILLS.md`, plus
  `Darkening and Scions - 2026-11-20.md`. The owner's Desktop "Diablo Mod" folder has more; read it first.

## The owner's answers so far (2026-11-30)

- **Players are full-body sprites,** with no layers: one set per class x armour weight x weapon mix. Recorded in
  PIPELINE.md decision 2.
- **Resolution: decided.** Fixed and adjustable, as in DevilutionX and Iblis Engine (decision 4).
- **Palette:** the owner remembered one palette for the whole game. The files say half: indices 0 and 128-255
  are identical in all 33 level palettes (what sprites, items and the UI use); 1-127 change per tileset. Shown
  to the owner 2026-11-30 with out/palettes.png; what the engine does with it is still decision 3.
- **The Desktop notes** (`Diablo Mod\Project Iblis.txt`, 2026-10-28): Diablo I and Hellfire as their own act,
  reached with a key item the Countess drops; the four classes with their original assets; Diablo II difficulty
  and mechanics; Diablo I spells plus abilities from later Diablo games. The Drive design (r5, Black Reliquary)
  is newer; the Countess's key is how the owner first described the way in.

## The tile grid (decision 1): decided by the owner 2026-11-30, as recommended below

**Give Iblis Engine a Diablo I tile layer for Darkening levels, rather than re-cutting the art into Diablo II
tiles.**

- **The geometry fits cleanly.** A Diablo I floor square is 64x32, exactly 2x2 Diablo II sub-tiles (32x16).
  Positions, collision (SOL) and pathing map one Diablo I square to 2x2 sub-tiles with no rounding. Only the
  drawing differs: Diablo I's pillars and megatiles (MIN/TIL) are drawn by a Diablo I tile layer instead of
  DT1/DS1.
- **The random dungeons need it anyway.** They are generated from megatiles by Diablo I's own generator, which
  gets ported as engine code. Re-cut Diablo II tiles (160x80, 2.5 squares wide) would break the megatiles apart,
  so generated levels couldn't be drawn from them without a huge set of unique tiles.
- **It's faithful.** Walls, pillar transparency and lighting come out as Diablo I draws them, and the converter
  stays simple (decode, no re-cutting).
- **It waits for parity.** It's engine work, so it comes after Iblis Engine reaches 1.14d parity (its
  architecture decision). The asset side runs now.

The owner confirmed it ("do it", 2026-11-30); PIPELINE.md records it as decided.

## Next steps, in order

Steps 1, 2, 4 and 5 below are done (2026-11-30): every kind of graphic decodes (palettes, tilesets, layouts,
sprites with colour variants). Decision 1 is decided; decision 3's facts are settled, the choice is open. Next:
the converters (step 6): sprites to DC6/DCC first (needs the 20 -> 25 ticks retiming), and SOL into collision.

1. **Find the GOG install.** The owner gave the Start-menu folder
   `C:\ProgramData\Microsoft\Windows\Start Menu\Programs\Diablo [GOG.com]`. Its shortcuts point at the install,
   usually `C:\GOG Games\Diablo` or `C:\Program Files (x86)\GOG Galaxy\Games\Diablo`. Look for `DIABDAT.MPQ`
   and, for Hellfire, `hellfire.mpq`, `hfmonk.mpq`, `hfmusic.mpq` and `hfvoice.mpq`. The GOG release may bundle
   DevilutionX or Hellfire differently; list what is there.
2. **Read the Desktop "Diablo Mod" folder** for Darkening notes. Anything that changes PIPELINE.md goes there,
   with the date.
3. **Get a Diablo I listfile** (the archives carry none): a community listfile, or one built from the asset paths
   in DevilutionX's source. Check its licence before committing it; until then keep it in `out/`.
4. **Run step 1:**
   `python tools/inventory.py --listfile <listfile> <install>\DIABDAT.MPQ <install>\hellfire.mpq ...`
   - **If `mpq.py` fails, fix it there.** It's untested on real archives; wave compression (ADPCM, 0x40 and 0x80)
     isn't implemented yet and Hellfire's sound may need it.
   - Report the counts by kind to the owner.
5. **Step 2, decoders to PNG previews** in `out/`:
   - the PAL palettes (and the palette comparison for decision 3);
   - CEL and CL2 sprites (frames, directions, the TRN colour tables);
   - MIN, TIL and SOL tiles;
   - DUN layouts.
   - **First visible goal: Old Tristram rendered from the owner's own files as one picture** (the town's
     `levels\towndata` tiles and its layout).
   - DevilutionX's source is the format reference. Write the decoders from the formats, credit the reference,
     and copy no code without checking its licence.
6. Then the converters, after the owner settles decisions 1 to 3.

## Conventions

- Python tools under `tools/`, no dependencies beyond the standard library where practical (Pillow is fine for PNG
  output).
- Commit messages end with the Claude attribution the session gives. Push to `main` while the repo is new, or
  branch if the owner prefers PRs.
