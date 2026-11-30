# The asset pipeline

How the player's Diablo I and Hellfire files become content Iblis Engine can load. Everything here runs on the
player's machine; nothing it produces is committed (README, "No game files").

## What becomes what

| Diablo I | Iblis Engine (Diablo II formats) | Notes |
|---|---|---|
| CEL / CL2 sprites, with TRN colour tables | DC6 (UI, items, inventory art) and DCC (animated units) | Decoding is direct. Animation timing must be retimed: Diablo I's game runs 20 ticks a second, Iblis Engine's fixed clock 25 (docs/ARCHITECTURE.md in Iblis-Engine). |
| PAL, one palette per dungeon level | D2 palettes | Diablo II has one palette per act; Diablo I changes palette per level (town, Cathedral, Catacombs, Caves, Hell, Hive, Crypt). Decision 3. |
| TIL (megatiles), MIN (pillars), SOL (solidity), AMP (automap) | DT1 floor and wall tiles | Decision 1. |
| DUN fixed layouts | DS1 maps | Old Tristram, the quest rooms (Butcher's room, King Leoric's tomb, Lazarus's lair...), the Hellfire set pieces. |
| Diablo I's level generators (code, not data) | Engine code (a level-type generator) | The random Cathedral, Catacombs, Caves and Hell dungeons are made by code, not files. They are ported as an Iblis Engine level generator, with DevilutionX as the reference for the algorithm. |
| Player sprites: one whole sprite per class x armour weight x weapon mix | Player animations | Decision 2. |
| WAV sounds and speech, SMK cinematics | WAV, SMK | Mostly direct (Iblis Engine keeps the Smacker player). |
| Fonts, UI art, text | DC6 fonts, string tables | Text is the player's own, read at conversion time. |
| Monster, item, spell and quest data (in Diablo I's code) | Diablo II .txt tables under the `darkening:` namespace | A design job as much as a conversion: the hybrid skill model (§6.2), spellbooks, pre-balanced classes. |

## Order of work

1. **Inventory** (`tools/inventory.py`): what the player's archives hold, by kind.
2. **Decoders to previews**: sprites, tiles and levels to PNG in `out/`, to prove the decoding before any
   conversion. First target: **Old Tristram rendered from the player's files to one picture** (done 2026-11-30:
   `tools/render_town.py`, with `tools/d1gfx.py` for PAL, level CEL, MIN, TIL and DUN). Also done: every
   tileset (Cathedral, Catacombs, Caves, Hell, Crypt, Hive) and the quest layouts (`tools/render_dun.py`), and
   CEL/CL2 sprites with their TRN colour variants (`tools/d1sprite.py`, `tools/preview_sprites.py`).
3. **Decisions 1 to 5** below, made by the owner.
4. **Converters**: to DC6/DCC, DT1, DS1 and the palettes.
   - **Sprites to DC6: done (2026-11-30, `tools/convert_sprites.py`, `tools/dc6.py`).** 2,000 of the 2,001
     sprites in the owner's archives convert, each read back pixel for pixel: 1,056 player animations, 330
     monster, 380 missile, 85 item, 79 object, 21 towner files and the interface art (296 MB in out/d2/). The
     one failure, monsters\darkmage\dmagew.cl2, is a truncated file in the archive itself (the Dark Mage is
     unused in the game). Directions are put in Diablo II's order, frames cropped with their offsets kept,
     colour variants written as palshift.dat per folder, the level palettes as pal.dat.
   - **Which palette each kind needs** (measured on the converted files): players, monsters, missiles, items,
     towners and the interface use only the shared half (0, 128-255), so one palette draws them anywhere. The
     tileset-specific objects (the doors of each tileset, the Crypt's books, ...: 10 of 79) and the full-screen
     cutscene pictures use the per-level half or their own palette, so they need their level's palette.
   - **DC6, not DCC, for units for now.** Diablo II draws units from DCC through COF layers; Darkening units are
     whole sprites, which the engine's whole-sprite mode (decision 2) reads from DC6 losslessly. A DCC encoder is
     only needed if the engine ends up wanting DCC for them.
   - **Levels: done (2026-11-30, `tools/convert_levels.py`).** Per tileset (town, Cathedral, Catacombs, Caves,
     Hell, Crypt, Hive) the tile files unchanged (decision 1) and a `tileset.json` (megatiles, pillar height, each
     pillar's SOL properties named: block walk, block sight, block missile, see-through wall, trap). Per fixed
     layout (44 DUNs: Leoric's tomb, the Chamber of Bone, Lazarus's lair, the Warlord, Diablo's lair...) and Old
     Tristram as the game assembles it, a level JSON: the megatile and square grids, the collision flags per
     square, and the placed monsters, objects, items and see-through regions as the game's type numbers (names
     come with the data tables). The Crypt and Hive have no fixed layouts; they are generated.
     There is no engine level format yet (engine work after parity); the JSON carries everything the files hold,
     ready to be turned into it.
   - **Sounds and video: done (`tools/extract_media.py`).** 1,408 WAVs and 11 Smacker videos (402 MB), all plain
     PCM (mostly 22 kHz mono 8-bit) and SMK2, which Diablo II plays as they are: extracted, not converted. Where
     Diablo I and Hellfire have a sound of the same name, Diablo I's is taken.
   - **Menu art: done (`tools/convert_ui.py`).** The 89 front-end pictures (title, main menus of Diablo and
     Hellfire, hero select and creation, multiplayer screens, buttons, scroll bars, logos, cursor, the menu fonts)
     to DC6 in out/d2/ui_art/, each with its own palette, and the four font width tables. The in-game art was
     already in the sprite conversion: the control panel, spell icons (ctrlpan\spelicon, data\spelicon,
     spelli2), spellbook, inventory, character and quest panels, the in-game fonts, item graphics, and all spell
     effects (380 missile files). Not converted: 13 GIFs in levels\l4data, which are developer leftovers the
     game never loads.
   - **Game data, layer 1 of 3 (extract): done (2026-11-30, `tools/exetables.py`).** Diablo I keeps its game data
     in the program. The tool reads it from the player's own Diablo.exe (1.09) and hellfire.exe (1.01) into TSV
     files in out/tables/, unchanged: monsters (112 / 138 with Hellfire), unique monsters (97 / 100), item bases
     (156 / 166), prefixes (83 / 86), suffixes (95 / 98), unique items (90 / 110), spells (36 / 51), quests
     (17 / 25), all dialogue and book text (259 / 338) and the experience table. Where each table sits and how its
     records are laid out is in `tools/exetables_layout.json` (offsets and widths only, no game data; checked by
     each program's SHA-256). The layout was found by lining DevilutionX's tables up against the programs
     (`exetables.py discover`; used as a reference only, nothing taken from it but the column names and enum
     labels), with the fields where DevilutionX deliberately differs from 1.09 set by reading the records
     directly. Not extracted yet: missiles and objects (their tables have no name strings to find them by) and
     the towners, whose data is in code rather than a table.
     The plan for the data is three layers (owner, 2026-11-30): **1 extract** (above; never committed),
     **2 translate** (written rules that turn Diablo I's numbers into Diablo II tables at Diablo II's scales and
     three difficulties; committed), **3 the Darkening's changes** (the design decisions applied on top as their
     own files; committed). Each layer can be re-run and checked on its own.
   - **Game data, layer 2 (translate), monsters: done (2026-11-30, `tools/translate_monsters.py` +
     `rules/monsters.json`).** Every Diablo I and Hellfire monster and unique monster becomes a row in Diablo II's
     monstats.txt columns, with Normal, Nightmare and Hell values, in out/d2/tables/ (monstats.tsv, plus
     monsters_effective.tsv: what the player meets after Diablo II's monlvl.txt scaling, for checking). The rules,
     all in the JSON file and changed there:
     - **Level.** Diablo I's monster level maps linearly to a Diablo II level per difficulty: Normal 11-38 (starts
       at the Countess, where the Black Reliquary drops), Nightmare 40-64, Hell 70-86.
     - **Strength.** Each monster keeps its strength relative to Diablo I monsters of its level: its HP, damage,
       to-hit, armour and experience are divided by Diablo I's typical value at that level (fitted over all of
       Diablo I's monsters) and multiplied by Diablo II's typical base value (the median of Diablo II's regular
       monsters, read from the owner's 1.14d monstats.txt). Diablo II's own level table then scales them like any
       Diablo II monster. A Zombie comes out at Diablo II level 11 with 15-28 HP; a Black Knight at level 27 with
       160 HP (Diablo II's Doom Knight at 24: 123).
     - **Unique monsters** get their own rows, marked boss, 2-3 levels above their base monster, with a higher
       ratio limit (40) so the Butcher stays a wall: 911 HP at level 13 in Normal (Andariel: 1,024 at 12).
     - **Final bosses are anchored.** Diablo I's Diablo is only about three times a level-30 monster, which in
       Diablo II terms would make him weaker than Andariel. Diablo and Na-Krul therefore take Diablo II's Diablo's
       base values and levels (13,818 HP in Normal); their resistances and animations stay Diablo I's.
     - **Resistances.** Diablo I's resistant / immune flags per element (magic, fire, lightning, Hellfire's acid)
       become 50 / 100 % in Normal, 60 / 110 % in Nightmare, 75 / 125 % in Hell (Hell reads Diablo I's separate Hell
       flags).
     - **Animation.** Each mode's rate is 256 x 20 / 25 / (Diablo I delay + 1), decision 4.
     Open for layer 3 or the owner: the Butcher in Hell comes out stronger than Hell Andariel (58,748 HP against
     45,023); whether Lazarus should be anchored too; experience follows Diablo I's spread and is a little under
     Diablo II's at the same level.
   - **Game data, layer 2 (translate), items: done (2026-11-30, `tools/translate_items.py` +
     `rules/items.json`).** Diablo I's item bases, prefixes, suffixes and unique items as rows in Diablo II's
     weapons, armor, misc, magicprefix, magicsuffix and uniqueitems columns, plus treasure classes, in
     out/d2/tables/ (Hellfire: 47 weapons, 35 armours, 84 misc, 86 prefixes, 98 suffixes, 110 uniques). The rules:
     - **Levels** use the monsters' Normal level map, so a monster still drops what it dropped in Diablo I; affixes
       above Diablo I's Normal range (Godly, King's...) need Nightmare or Hell monsters, as they did in Diablo I.
     - **Bases** move to Diablo II's scale by one factor per stat, fitted over the 62 bases that both games have
       (Short Sword, Full Plate Mail, Long War Bow...): armour x2.35, damage x1.25, strength x1.17, dexterity x0.81,
       durability x0.80, price x2.29. Every Diablo I base keeps its own numbers relative to the others; the
       Diablo II namesake is noted (d2Match) but its stats aren't used. Full Plate Mail: 141-176 defence
       (Diablo II's: 150-161).
     - **Prefixes and suffixes** keep their Diablo I values as Diablo II properties (King's: +151-175 % damage,
       +76-100 % attack rating; Obsidian: +31-40 all resistances; of haste: +40 attack speed). Diablo I's to-hit
       is a percentage, so it becomes Diablo II's percentage attack rating, which keeps its weight in Nightmare
       and Hell. Cursed affixes (Tin, Dull...) stay, negative, as in Diablo I. No level requirements, as in
       Diablo I.
     - **Uniques** keep their powers; "sets damage / armour / durability" becomes the difference from the base.
     - **23 Diablo I powers have no Diablo II property** (piercing, the Hellfire oddities like Jester's and
       Doppelganger's, The Grandfather's one-handed grip, staff spells on uniques...). They are kept as d1_ codes
       and listed with every item that uses them in out/d2/tables/items_unmapped.txt: work for the engine or
       layer 3.
     - **Treasure classes:** 'Darkening weap/armo/misc N' per 3 levels hold every base Diablo I would allow at
       that level, weighted by Diablo I's drop rate. Which monster uses which, and the magic / unique odds, are
       layer 3.
     For this, `tools/exetables.py` now also reads each item's unique-base id and names the unique items'
     powers (labels voted from the paired DevilutionX rows; power 44 is the inventory graphic).
   - Next: layer 2 for spells, then layer 3 from the design docs.
5. **In the engine** (after Iblis Engine reaches 1.14d parity, per its architecture decision that registries come
   after parity): Old Tristram loaded as a real level behind the Black Reliquary portal
   (`BLACK_RELIQUARY_OLD_TRISTRAM_ROUTING_SPEC.md`), then the fixed quest levels, then the generators.

## Decisions for the owner

1. **The tile grid: decided (owner, 2026-11-30).** Iblis Engine gets a Diablo I tile layer for Darkening levels;
   the art is not re-cut into Diablo II tiles. A Diablo I floor square (64x32) is exactly 2x2 Diablo II sub-tiles
   (32x16), so positions, collision (SOL) and pathing map with no rounding; only the drawing differs (Diablo I's
   pillars, up to 256 pixels tall, drawn bottom to top, instead of DT1/DS1). Re-cutting into 160x80 tiles
   (2.5 squares wide) would break the megatiles the random-dungeon generator builds with. It is engine work, so
   it comes after Iblis Engine's 1.14d parity; the converter keeps Diablo I's CEL/MIN/TIL/SOL as they are.
2. **Player graphics.** Diablo I has no layers: each class is drawn as full-body sprites, one set per armour weight
   (light, medium, heavy) and weapon mix, for every animation and direction. Diablo II layers head, torso, arms,
   legs and weapons. Either (a) a "whole-sprite player" mode in the engine that picks
   the sprite set from the worn gear, or (b) split Diablo I's sprites into layers at conversion time (hard,
   lossy).
3. **Palettes.** Settled from the files (2026-11-30, `tools/palettes.py` on the owner's GOG copy): **half of the
   palette is one palette for the whole game, half is per tileset.** All 33 level palettes (town, Cathedral,
   Catacombs, Caves, Hell, Hive, Crypt and their variants l1_1..l1_5, l3pwater, l6base1..5 ...) have the same
   colours at index 0 and 128-255: the shared half players, monsters, items, spells and the interface are drawn in.
   Only 1-127 change with the tileset (the walls and floors; Caves and Hell cycle part of it for lava and water).
   The cutscene and loading-screen palettes (gendata\cut*.pal, quotes.pal, items\swrdflip.pal) are separate
   full palettes for full-screen pictures, and the grey `*palg.pal` variants replace almost everything.
   Still to decide: keep the per-tileset lower half in the engine (faithful; the sprites need nothing, since they
   only use the shared half), or bake each level's tiles to one palette per Darkening "act".
4. **Animation timing: decided (owner, 2026-11-30): Diablo I's look, the engine's clock.** Diablo I's game ran at
   20 ticks a second and Iblis Engine's runs at 25. The animations keep Diablo I's speed on screen while
   everything they do runs on 25 ticks:
   - A Diablo I frame held d ticks lasts d x 50 ms. Each animation gets Diablo II's own fractional frame rate
     (frames advance by a fraction of a frame per tick, in 256ths): 256 x 20/25 / d = 204.8 / d, so a 10-frame
     swing that took 500 ms still takes 500 ms. The extra frames are not invented and none are dropped.
   - What an action does (the hit, the spell's release, the end of a step) is keyed to the frame it happens on,
     as in both games, so it happens at the same moment as in Diablo I, to within one engine tick (40 ms).
   - On a 25-per-second clock a 50 ms frame shows for one or two ticks in turn (40, 40, 40, 80 ms in a 200 ms
     cycle). The renderer can remove even that by choosing the frame from real elapsed time between ticks;
     that is engine work for the whole-sprite mode (decision 2), and the data is the same either way.
   - Movement speed is per second, not per tick, so walking covers the same ground per second as in Diablo I.
5. **Resolution: decided (owner, 2026-11-30).** Fixed and adjustable, as in DevilutionX and Iblis Engine: the
   player picks the resolution, as for the rest of the game.

## What the owner's files hold (step 1, 2026-11-30)

GOG install, `C:\Program Files (x86)\GOG Galaxy\Games\Diablo` (archives in the root and in `hellfire\`). Every
file is named by the listfile, and every file is PKWARE-imploded or stored: no wave compression, so `mpq.py`
needs nothing more.

| Archive | Files | Mostly |
|---|---|---|
| DIABDAT.MPQ | 2,910 | 1,146 sounds, 1,121 CL2 and 281 CEL sprites, 10 videos, 48 DUN layouts, 41 palettes, 146 TRN tables, 5 tilesets |
| hellfire.mpq | 584 | 284 CL2 and 39 CEL sprites, 202 sounds, 3 tilesets (Hive, Crypt, Hellfire's town), 9 palettes |
| hfmonk.mpq | 336 | the Monk: 291 CL2, 45 sounds |
| hfmusic.mpq, hfvoice.mpq | 2, 90 | music, speech |

No hfbard.mpq / hfbarb.mpq (the design leaves them out anyway). Players: each class (Warrior, Rogue, Sorcerer, and
the Monk in hfmonk.mpq) has 27 full-body sprite sets, 3 armour weights x 9 weapon mixes, each with its own
animations (stand, walk, attack, hit, block, cast, death...): no layers, as decision 2 says.

## Open questions

- The listfile: the one used (`listfile_diablo.txt` + `listfile_hellfire.txt` from the owner's earlier extraction
  work) names every file; its origin and licence are unknown, so it stays out of the repo.
