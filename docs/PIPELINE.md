# The asset pipeline

How the player's Diablo I and Hellfire files become content Iblis Engine can load. Everything here runs on the
player's machine; nothing it produces is committed (DECISIONS.md, "What is in this repository").


**The mod's own tables (owner, 2026-12-03).** The mod is code, tables and text; only art and sound come from the
player's files (tables and text may be committed, art and sound never). The tables this pipeline made were frozen
into `mod/` (`tools/freeze.py`) and are now the source: players build with `tools/build.py` from `mod/` and their
converted art and sound, and the steps below are the maintainers' record of how the tables were first made. A build
from `mod/` was checked against the pipeline's own pack: identical, file for file, but for the four files that now
carry the Hellfire mark. Hellfire switch (owner, 2026-12-03): its quests (8), cut quest (the
Trader), townsfolk (Lester, Celia, the Complete Nut) and places (the Hive and the Crypt, 8 levels; the Uber bosses'
Hellfire arenas, marked in the rules until they have level rows) are marked `hellfire`; off, the game leaves them out
(`game_rules.hellfire`, darkening:hellfire-switch). Its monsters, the Monk, spells, items and shrines stay. A character's Hellfire quest progress is saved with the
character and kept in games with Hellfire off (hidden, never cleared), carrying on when Hellfire is next on. Fleshdoom is
drawn with Hellfire's Flesh Thing, so a player without Hellfire's files cannot draw him. The cut lines' transcribed words are now in `mod/darkening/cut_quest_speech.txt` and the
strings (this replaces keeping them only in the owner's work folder).
## What becomes what

| Diablo I | Iblis Engine (Diablo II formats) | Notes |
|---|---|---|
| CEL / CL2 sprites, with TRN colour tables | DC6 (UI, items, inventory art) and DCC (animated units) | Decoding is direct. Animation timing must be retimed: Diablo I's game runs 20 ticks a second, Iblis Engine's fixed clock 25 (docs/ARCHITECTURE.md in Iblis-Engine). |
| PAL, one palette per dungeon level | D2 palettes | Diablo II has one palette per act; Diablo I changes palette per level (town, Cathedral, Catacombs, Caves, Hell, Hive, Crypt). Decision 3. |
| TIL (megatiles), MIN (pillars), SOL (solidity), AMP (automap) | DT1 floor and wall tiles | Decision 1. |
| DUN fixed layouts | DS1 maps | Old Tristram, the quest rooms (Butcher's room, King Leoric's tomb, Lazarus's lair...), the Hellfire set pieces. |
| Diablo I's level generators (code, not data) | Native code (Iblis Engine's `level.generate` behaviour) | The random Cathedral, Catacombs, Caves, Hell, Hive and Crypt levels are made by code, not files: Devilution's own generators, built unchanged in `native/` under the Sustainable Use License (owner, 2026-12-05; native/README.md), so each level matches Diablo I's for the game's seed. |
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
   - **Sprites Blizzard stored wrongly (2026-12-02, `rules/art_fix.json`).** Every CL2 in DIABDAT.MPQ and
     hellfire.mpq was scanned for frames whose opaque rows alternate with empty ones (a frame read at the wrong
     width). Five are 96 pixels wide while their frame headers claim 128: the Incinerator's attack, the
     warrior's bow attack in light, medium and heavy armour, and missiles\blood4. Read at 128 they came out as
     striped copies. The Incinerator also floated: its hit and death frames sit on a 160-pixel canvas with 32
     empty rows below the feet, and its attack was drawn for a 128-wide canvas, 16 pixels right of its
     standing frames. The converter reads the true width and the shifts from the rules file; after it the feet
     of every animation line up with the standing frames in all eight directions. To redo one sprite, drop
     its entry from out/d2/manifest.json and run the converter with --match.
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
     - **Level: parallel to Diablo II (owner, 2026-11-30).** A player can do some Tristram quests, go back to
       Diablo II when they fall behind, and return. Each dungeon level gets an area level from the Diablo I
       monsters that live there, mapped so the Darkening climbs alongside Diablo II's acts (the full table, with
       the nearest Diablo II areas, is out/d2/tables/darkening_levels.tsv):

       | Darkening | Normal | Nightmare | Hell | Diablo II alongside |
       |---|---|---|---|---|
       | Cathedral 1-4 | 11-14 | 40-44 | 75-77 | Act I's Cathedral and Catacombs |
       | Catacombs 1-4 | 15-19 | 44-48 | 77-80 | Act II |
       | Caves 1-4 | 20-24 | 49-54 | 80-83 | Act III |
       | Hell 1-4 | 25-28 | 55-58 | 83-85 | Act IV (Chaos Sanctuary 28 / 58 / 85) |
       | Hive, Crypt | 24-26 | 54-56 | 83-84 | Hellfire's place: alongside the Caves and Hell |
       | Diablo, Na-Krul | 40 | 62 | 94 | Diablo II's Diablo |

       Each monster sits at its dungeon's level, moved 40 % of the way toward its own Diablo I level, so a
       Black Knight is a little above its neighbours (level 25 in Normal) without jumping an act.
     - **Strength.** Each monster keeps its strength relative to Diablo I monsters of its level: its HP, damage,
       to-hit, armour and experience are divided by Diablo I's typical value at that level (fitted over all of
       Diablo I's monsters) and multiplied by Diablo II's typical base value (the median of Diablo II's regular
       monsters, read from the owner's 1.14d monstats.txt). Diablo II's own level table then scales them like any
       Diablo II monster. A Zombie comes out at Diablo II level 11 with 15-28 HP; a Black Knight at level 25 with
       142 HP (Diablo II's Doom Knight at 24: 123).
     - **Unique monsters** get their own rows, marked boss, 2-3 levels above their base monster, with a higher
       ratio limit (40) so the Butcher stays a wall: 911 HP at level 13 in Normal (Andariel: 1,024 at 12).
     - **Final bosses are anchored.** Diablo I's Diablo is only about three times a level-30 monster, which in
       Diablo II terms would make him weaker than Andariel. Diablo and Na-Krul therefore take Diablo II's Diablo's
       base values and levels (13,818 HP in Normal); their resistances and animations stay Diablo I's. Lazarus, the boss
       before Diablo (Mephisto's place), takes Mephisto's (2026-12-02): by the relative rule he was 415 HP in
       Normal and 11,733 in Hell, under the Skeleton King and a sixth of the Butcher; anchored he is 6,036 /
       74,547 / 70,740 at levels 26 / 59 / 87, between the Butcher and Diablo in every difficulty.
     - **Resistances.** Diablo I's resistant / immune flags per element (magic, fire, lightning, Hellfire's acid)
       become 50 / 100 % in Normal, 60 / 110 % in Nightmare, 75 / 125 % in Hell (Hell reads Diablo I's separate Hell
       flags).
     - **Animation.** Each mode's rate is 256 x 20 / 25 / (Diablo I delay + 1), decision 4.
     Open for layer 3 or the owner: the Butcher in Hell comes out stronger than Hell Andariel (65,778 HP against
     45,023), kept for now and to be judged in balance testing (owner, 2026-11-30), as is Lazarus's longer fight (he still teleports and flees); experience follows Diablo I's spread and is a little under
     Diablo II's at the same level.
   - **Game data, layer 2 (translate), items: done (2026-11-30, `tools/translate_items.py` +
     `rules/items.json`), balanced against Diablo II (owner, 2026-11-30).** The owner's direction: Diablo I items
     on par with Diablo II's, a real choice between the two at the same level, with Diablo II's kind of level and
     stat requirements; high-end items rare and only from high-level areas; items with a Diablo II counterpart
     marked; Diablo I's pictures and item box kept. Out: weapons, armor, misc, magicprefix, magicsuffix,
     uniqueitems and treasure-class rows in out/d2/tables/, inventory pictures in out/d2/darkening/inv/, and
     items_report.txt with every fit and exception. How:
     - **Diablo II is the measuring stick.** For each property the tool reads Diablo II's own magic affixes (for
       weapons, armour, rings and amulets, any class) and finds the lowest level at which Diablo II gives at least
       a value: +81-100 life is a level-50 affix needing level 37, as Diablo II's "of the Whale". A Diablo I affix
       keeps its Diablo I values and gets the level and requirement Diablo II would give its strongest property,
       so it appears when a Diablo II affix of the same power would. King's (+151-175 % damage, +121-150 attack
       rating) is level 41, requirement 33; Godly (+171-200 % defence) 45 / 38, as Diablo II's Godly; Obsidian
       (+31-40 all resistances) 69 / 59; "of the zodiac" (+15-19 all attributes, trimmed from 20 because no
       Diablo II level carries more) 90 / 80, a chase affix. This per-strength level table is also what
       Equilibrium's reforged magic items need, so the Darkening's affixes can join that system.
     - **To-hit becomes attack rating.** Diablo II kept Diablo I's to-hit affix names (Bronze to Strange, Sharp
       to King's) but gives flat attack rating; those affixes take Diablo II's numbers, and the rest (Mithril,
       Champion's...) the fitted conversion (x4).
     - **Bases, three tiers each.** The normal tier is Diablo I's base moved to Diablo II's scale by one factor per
       stat, fitted over the 67 bases both games share (armour x2.30, damage x1.24, price x2.36...). Exceptional
       and elite versions follow the namesake's Diablo II family where there is one (Short Sword: requirement 0,
       18, 42), otherwise the median over Diablo II's 165 families. The name stays Diablo I's; the tier is a line
       in the item box. Full Plate Mail: 138-172 / 291-364 / 445-556 defence, requirement 0 / 25 / 64 (Diablo II's Full Plate
       Mail, Chaos Armor, Shadow Plate: 150-161 / 315-342 / 446-557, 0 / 25 / 64).
     - **Uniques** take the spread of Diablo II's uniques: within weapons, armour and jewellery, Diablo I's uniques
       are ranked by power (their Diablo I price, which Diablo I sets from their powers) and get the requirement
       Diablo II's uniques have at the same rank, then the highest tier of their base whose requirement they meet.
       The Butcher's Cleaver needs level 19 on a normal Cleaver; Windforce 69 on an elite Long War Bow (Diablo
       II's Windforce: 73); The Grandfather 87 on an elite Great Sword (Diablo II's: 81). Item level and rarity
       follow Diablo II's uniques at that requirement, so the strong ones only drop from high-level monsters.
       "Sets damage / armour / durability" becomes the difference from the chosen base.
     - **"Heirloom" on uniques only (owner, 2026-11-30).** The 19 uniques that share a Diablo II unique's name
       (Heirloom Windforce, Heirloom The Grandfather, Heirloom Harlequin Crest...). Normal items keep their usual
       names: a Short Sword is a Short Sword. One setting in rules/items.json.
     - **Diablo I look.** Every item keeps its Diablo I inventory picture (160 cut from objcurs, uniques with their
       own) and carries d1Tooltip = 1: the engine draws Diablo I's item box for it instead of Diablo II's.
       Each item also drops with its Diablo I animation (42, linked through Diablo I's own picture-to-animation
       table, which `tools/exetables.py discover-anims` locates in the player's program), and its name on the
       ground is drawn in Diablo I's small font and colours inside a border made from Diablo I's text-box frame
       (d1Label = 1). All of this works in Diablo II's areas too: the engine draws Darkening graphics with
       Diablo I's palette wherever they are (owner, 2026-11-30).
     - **Hellfire's changed powers** are read per game: of piercing lowers armour by 25 / 50 / 75 % in Hellfire
       (Diablo II's -% target defence), by points in Diablo; Blitzen's lightning arrows, Thunderclap's charged
       bolts on hit and Flambeau's fire arrows map to lightning damage, a level 1 Charged Bolt on every hit and
       explosive arrows. Crystalline (+200-280 % damage, -30-70 % durability), drain life (-5 life regeneration)
       and Diablo I's "+n spell levels" (+n to the Darkening's spellbook tree) map too; unique staves' spells
       become charges of the Darkening's own spells, filled in with the spells pass.
     - **New stats in the mod (owner, 2026-11-30).** The powers Diablo II has no property for become the
       Darkening's own stats, defined in `rules/stats.json` from what the 1.09 and Hellfire code does: Jester's,
       peril, corruption, thieves, devastation, decay, Doppelganger's, zero resistances, life to mana, mana to
       life, armour against demons and undead, one-handed, random arrow speed, multishot (Gnat Sting fires its
       three arrows; Hellfire 1.01 never reads the flag) and staff charges; with the animal damage below, 17 stats.
     - **Familiar but different (owner, 2026-11-30).** Same-named items should feel familiar and play
       differently. Every Diablo I sword and mace carries Diablo I's own weapon rule as a built-in property
       (Diablo II's automatic modifiers): swords +50 % damage to animals and -50 % to undead, maces and clubs the
       reverse, where an animal is any monster that is neither undead nor a demon. items_report.txt sets each
       unique that shares a Diablo II unique's name against it: most share one or two properties and differ in
       the rest, but Windforce, Veil of Steel and Constricting Ring are close to subsets of their Diablo II
       namesakes and are candidates for a Diablo I signature in layer 3.
     - **Treasure classes:** 'Darkening weap/armo/misc N' per 3 levels, every tier included. Which monster uses
       which, and the magic / unique odds, are layer 3.
     For this, `tools/exetables.py` also reads each item's unique-base id and names the unique items' powers
     (labels voted from the paired DevilutionX rows; power 44 is the inventory picture).
   - **Game data, layer 2 (translate), spells: done (2026-11-30, `tools/translate_spells.py` +
     `rules/spells.json`).** All 51 Diablo I and Hellfire spells as Diablo II skill rows (skills.tsv, plus
     skill_levels.tsv and spells_report.txt for checking):
     - **Damage follows a Diablo II model skill.** Each damage spell takes the damage and mana of the Diablo II
       skill closest to it in role (its namesake where there is one: Fire Bolt, Charged Bolt, Lightning, Chain
       Lightning, Fire Ball, Nova, Holy Bolt, Inferno, Fire Wall; otherwise Hydra for Guardian, Meteor for
       Apocalypse, Bone Spear for Blood Star, Nova for Flash, Fire Ball for Elemental and Immolation, Fire Wall
       for Flame Wave, Lightning Wall and Ring of Fire) at every skill level, times its strength against its
       Diablo I twin measured from Diablo I's own formulas at character level 20, spell level 10 (Flash 0.48 of
       Nova, Flame Wave 2.5 of Fire Wall capped at 1.5, Ring of Fire half of Lightning Wall). A first pass that
       converted Diablo I's own curves put Fireball and Nova at four to ten times Diablo II's at level 20
       (Diablo I's +1/8 per spell level compounds), so the curves are Diablo II's.
     - **What stays Diablo I's:** the formulas are recorded for each spell (`formulas`), the requirement follows
       Diablo I's book order (book level 1 to 19 onto Diablo II's tiers 1 to 30: Lightning needs 6, Nova 24,
       Apocalypse 30: the level before skill points can be spent on a class-tree spell, owner 2026-11-30); the
       shared book's spells are raised only by reading tomes (owner, 2026-11-30), gated by Diablo I's Magic
       requirement read as Energy (Firebolt 15, Nova 87, Apocalypse 149), so they carry no level requirement, the missiles and graphics are Diablo I's, and so are the behaviours (Holy Bolt hurts only
       undead, Bone Spirit takes a third of the target's life, Blood Star and Bone Spirit cost life).
     - **Trees, from the design:** the shared book holds 18 (the fire and lightning spells, Blood Star, Bone
       Spirit, Town Portal, the restored Blood Ritual and Invisibility, and Hellfire's Immolation, Lightning
       Wall and Ring of Fire, the last two proposed for the Rogue's trap tree); Sorcerer 10, Monk 6, Warrior 6,
       Rogue 3 (Item Repair and Staff Recharge are the Warrior's and Sorcerer's class skills again, as in
       Diablo I: owner, 2026-11-30); Hellfire's Mana, Magi, Jester and the five runes stay scrolls and
       runes. The design counted 19 book spells with Item Repair and Staff Recharge; without them the book has 18.
     - **Staff charges** on uniques now point at these skills (Gleamsong: Phasing, Thundercall: Lightning, The
       Protector: Healing, Naj's Puzzler: Teleport, Mindcry: Guardian, Rod of Onan: Golem).
     For this, `tools/exetables.py` also reads the missile table (found by its shape: no strings) and the
     missile graphics table (`discover-missiles`, and missile_sprites in `discover`). Not extracted yet: the
     object table (chests, shrines, doors), which keeps its file names in a separate list.
   - **Game data, layer 1, the rest of the programs: done (2026-11-30, `tools/exearrays.py`).** Every table
     the game starts with is now read from the player's own Diablo.exe and hellfire.exe: 313 in Diablo, 488
     in Hellfire, written to out/tables/<game>/arrays/ with an _index.tsv. The tool finds each array by
     matching it as the Devilution source reconstruction declares it (C initialisers read with brace elision,
     enums and macros resolved, Hellfire's differences by its #ifdefs; short arrays looked for next to their
     file's other tables), keeps only offsets, types, field names and enum labels in
     tools/exearrays_layout.json, and reads the values from the program. What that covers:
     - **Classes:** base and maximum stats, block, animation lengths, walk speeds, class names and letters.
     - **Objects:** every object record (AllObjects: graphic, levels, dungeon, theme, quest, animation,
       solid / missile / light flags, breakable, selectable, trap), the graphic lists for the Cathedral,
       Crypt and Hive, the type conversion table, story books.
     - **Shrines:** names, level ranges, single / multiplayer availability.
     - **Quests:** the quest list, who says what about each quest (Qtalklist), set-level names, trigger
       text, quest groups.
     - **Town:** the townspeople's places and animation orders (set up in the code; the pushes beside each
       name are read: 8 of 10 in Diablo, 12 of 13 in Hellfire), the cows, the warps and stairs.
     - **Dungeon building:** the room and set-piece patterns, stairs, tile conversion and shadow tables for
       all four dungeon types (about 320 arrays).
     - **Items and stores:** inventory sizes, drop and inventory sounds, oils (Hellfire), premium store
       levels, the smith's and witch's talk names.
     - **Sounds and music:** the 858 / 1022 sound effects (`exetables.py`, path and flags) and the music lists.
     - **Interface and engine tables:** panel buttons, fonts and kerning, lighting and crawl tables,
       movement offsets, monster speeds.
     Not read, because they are code, not tables: the formulas (life and mana per level, spell damage,
     to-hit), monster AI, how dungeons are built and how stores stock; the ones the mod needs are written
     down from the source in the rules files (spells.json, stats.json). Also not read: arrays declared inside
     functions, Diablo's XDirAdd / YDirAdd (two equal places), and a few Diablo string lists Hellfire has.
   - **Game data, layer 3 (the Darkening's changes), drops: done (2026-11-30, `tools/darkening.py drops` +
     `rules/darkening/drops.json`).** The owner's calls: the Darkening's dungeons drop Diablo I items only (and
     gold and spellbooks); Diablo I items can roll rare; Diablo II's acts drop Diablo II items plus spellbooks;
     Diablo I's drop rates, with Diablo II's chances for rares and uniques. Written to out/d2/mod/:
     - **Normal monsters** (Diablo I, items.cpp): 60 % nothing, 30 % gold, 10 % an item, the base chosen evenly
       among those the monster's level allows. Treasure classes per difficulty in bands of three levels
       ("Darkening 24", "Darkening (N) 54", "Darkening (H) 81"); every monster row points at its band.
     - **Magic** follows Diablo I: 10 % plus the Diablo I item level in percent, where the item level is the
       monster's Diablo I level (+15 in Nightmare, +30 in Hell, as Diablo I does). Each class's Magic modifier is
       set so Diablo II's roll gives that chance: about 14 % at the Cathedral's top, 31 % in Hell 1 (Normal),
       up to 69 % deep in Hell difficulty, where Diablo II alone gives 3-6 %. Staves, rings and amulets stay
       always magic (a base flag, as in layer 2).
     - **Rare and unique** use Diablo II's own roll (itemratio.txt), so a Diablo I unique is as rare as a
       Diablo II unique of its level: about 0.25 % of item drops from normal monsters; rares about 1-1.4 %. All
       Diablo I affixes except the cursed ones can make rares. No set roll (Diablo I has no sets).
     - **Unique monsters** always drop an item, never gold, at least magic, with Diablo II's unique-monster
       modifiers (read from "Act 1 Uitem A"): rare about 5-6 %, unique about 1.1 %.
     - **Fixed drops:** the Butcher drops the Butcher's Cleaver and the Skeleton King the Undead Crown, as in
       Diablo I (engine: a treasure-class entry naming a unique, `unique:<index>`). The bats (Fiend, Blink,
       Gloom, Familiar) never drop.
     - **Spellbooks in Diablo II's acts:** each "Act n Equip" class gets a "Darkening books n" entry, as common
       as one armour base of that level (treasureclass_d2_patch.tsv, 44 classes).
     - **Density and experience** (owner, 2026-11-30): Diablo I's multiplayer density (one and a half times the
       single-player count) always, d1Density in monstats; experience per kill stays as translated, with
       experience_scale in the rules as the dial for balance testing (experience per hour against Diablo II
       areas of the same level).
     drops_report.txt lists the chances per band and difficulty.
   - **Game data, layer 3, class trees: done (2026-11-30, `tools/darkening.py trees` +
     `rules/darkening/classes.json`).** The four classes' two trees each, from IBLIS_CLASS_SKILLS.md §8 and the
     2026-11-20 drafts, laid out on Diablo II's skill pages (six rows at levels 1, 6, 12, 18, 24, 30; three
     columns). A skill's required level is its row's (a Diablo I spell's own tier is kept as d1ReqLevel); the
     arrows between skills and the columns are this file's proposal. Item Repair is the Warrior's (Bulwark,
     row 1, leading to Veteran) and Staff Recharge the Sorcerer's (Lore, row 2, leading to Jester's Gambit);
     Bulwark and Lore have eleven skills, the rest ten. The Hellfire runes are Rogue Traps skills: as Hellfire's items they cost no mana and had no damage model, so each now follows the spell it sets off (Rune of Fire and Rune of Immolation Fireball, Rune of Light Lightning, Rune of Nova Nova, on the same Diablo II models) and costs that spell's mana (Rune of Stone: Stone Curse's). The design's
     proposed moves are decided (owner, 2026-12-01): Etherealize is the Warrior's, Lightning Wall and Ring of
     Fire the Rogue's, Mana and the Magi the Monk's. On-demand healing and physical immunity in the shared book
     would let every class skip Diablo II's potions and stack defences (Etherealize with Mana Shield); in a
     class tree they are gated by level and points and balanced for that class. The shared book is its own page of 17 spells, raised only by tomes,
     with Blood Boil using Rage's numbers. Diablo I spells carry their layer 2 numbers; the 48 designed skills
     are rows with what they do, their source and what the engine must add for them (stances, beams, passive
     slots, transformations, reviving), marked toBalance. Also written: classes.tsv (ids darkening:warrior and
     so on, codes dwr, drg, dsr, dmk) and torch.tsv, the Darkening's Hellfire Torch line: +3 to one Darkening
     class's two trees (not the book). trees_report.txt draws each tree.
   - **Game data, layer 3, Heirloom signatures: done (2026-11-30, `tools/darkening.py uniques` +
     `rules/darkening/uniques.json`).** The three Heirlooms that layer 2 left as near-copies of their Diablo II
     namesakes each get one property the namesake lacks: Windforce's arrows pierce (100 %), so its knockback
     bow sweeps lines of monsters; Veil of Steel keeps Diablo I's -30 mana and gains Diablo I's "damage from
     enemies -10"; Constricting Ring turns a fifth of base life into mana (the Darkening's life-to-mana stat), a
     caster's ring beside Diablo II's magic-find one. First values, for balance testing.
   - **Game data, layer 3, spellbooks: done (2026-11-30, `tools/darkening.py books` +
     `rules/darkening/books.json`).** A book carries one of the 17 book spells (class-tree spells are raised
     with skill points, so no book holds them), chosen at the drop evenly among those whose Diablo I book level
     the drop's Diablo I item level reaches, as Diablo I does; books.tsv gives the first Diablo II level for each
     spell per difficulty (Firebolt from 11 / 36 / 68, Apocalypse from 23 / 42 / 71). Prices follow D2R's
     Warlock grimoires, read from the player's D2R extract (armor.txt, type grim): Diablo I's cheapest book
     (1,000) becomes the Old Book's 128, its dearest (Apocalypse, 30,000) the Blasphemous Grimoire's 86,238,
     with Diablo I's ratios kept on a log scale between (Fireball 6,863, Nova 43,559). The restored tomes take
     the price of Diablo I's books at their level.
   - **Game data, layer 2 (translate), classes: done (2026-11-30, `tools/translate_classes.py` +
     `rules/classes.json`).** The four classes as Diablo II charstats.txt rows in out/d2/tables/charstats.tsv.
     Starting attributes are Diablo I's own (Magic as Energy; both games start a class near 85 points). Life
     and mana come from Diablo I's code (written down in the rules from devilution's player.cpp) and keep each
     class's standing against Diablo I's four, put on Diablo II's scale by Diablo II's seven-class means, as the
     monsters are: the Warrior starts with 74 life and gains 4.25 per Vitality (Barbarian 55 and 4); the
     Sorcerer 32 life, 1 a level, 2.75 mana per Energy (Sorceress 40, 1, 2); the Rogue and Monk 47 life and
     2.25 per Vitality. Block and to-hit follow the same rule (Warrior and Rogue +20, as in Diablo I; Sorcerer
     and Monk -9). Diablo I has no stamina or run, so those come from the closest Diablo II class (Barbarian,
     Amazon, Sorceress, Assassin). Diablo I's per-class attribute caps are kept for reference only. Each class
     starts with Diablo I's kit (Warrior: Short Sword, Buckler, Club; Rogue: Short Bow; Sorcerer: Short Staff of
     Mana; Monk: Short Staff; two healing potions and 100 gold) plus Diablo II's Town Portal and Identify scrolls
     as Diablo I items; the Sorcerer knows Firebolt at level 2. Class skills are row-1 tree skills, so none is
     free.
     classes_report.txt sets each against Diablo II's classes.
   - **Game data, layer 2 (translate), objects: done (2026-12-01, `tools/translate_objects.py` +
     `rules/objects.json`).** Diablo I's 91 object types (AllObjects; the table's unused placeholders left out)
     as Diablo II objects.txt rows in out/d2/tables/objects.tsv. Diablo I keeps object behaviour in code, so each
     follows a Diablo II object of the same role, which gives the functions, modes and flags: doors the
     Cathedral doors, chests a general chest, barrels Diablo II's barrels (exploding ones too), sarcophagi the
     tomb coffin, bookcases and tomes the bookshelf, armour stands and weapon racks their namesakes, the
     decapitated body a corpse, shrines a shrine, fountains a well, braziers, torches, candles and fires
     Diablo II's lights, the rest scenery. Diablo I gives the look and placement: its art per tileset (the Crypt
     swaps doors, levers, candles, sarcophagi, urns and story books; the Hive its pods), frames, animation speed
     retimed to 25 ticks, opening and breaking animations as the operating mode, collision (2x2 sub-tiles per
     solid square), missiles passing, full-bright drawing, selectability, traps, levels, theme, quest and the
     hover name. Where Diablo II has no function for what Diablo I does, the row names the Darkening's own for
     the engine (25: chests with 1-3 items, sarcophagi that may hold a skeleton, the crucified skeletons that
     open a sealed area, levers, wall and flame traps, Diablo I's shrines and fountains, story books and the
     quest objects). objects_report.txt lists every object, its model and function.
   - **Game data, layer 3, shrines: done (2026-12-01, `tools/darkening.py shrines` +
     `rules/darkening/shrines.json`).** Diablo I's 34 shrines with their levels and single / multiplayer
     availability from the player's program. Diablo II remakes levels every game, so a shrine that changes a
     character for good could be farmed; owner, 2026-12-01: a permanent shrine works once per character (the
     setting counts per difficulty, as recommended; one value makes it once in all), then still works as the
     nearest timed Diablo II shrine (stats and damage: Combat; armour and durability: Armor; spell levels:
     Skill; Magic: Mana; Vitality: Health; Sparkling: Experience; Oily: Resist Fire). 17 are permanent (the
     attribute, item and spell-level shrines, Glowing, Sparkling, Solar, Tainted) and the Fountain of Tears too;
     the other 17 act in the moment (spells, repairs, refills, maps, identifying, potions) and work every time.
     The spell shrines teach their spell when the player lacks it and raise it by 2, as in Diablo I, all with
     shared book spells: Fascinating Firebolt, Sacred Charged Bolt, and Diablo I's Ornate, whose Holy Bolt is the
     Monk's now, becomes the Ashen Shrine with Bone Spirit (owner, 2026-12-01: a new name and a shared spell),
     found from dungeon level 9, where Bone Spirit's book can first drop.
     Characters of other classes (Diablo II's, the Scions, the Warlock) get ordinary Diablo II shrine effects
     from these shrines (owner, 2026-12-01): each shrine names the Diablo II shrine nearest its effect (the
     permanent ones their 'then' shrine; Magical and Religious Armor, Stone Recharge, Cryptic and Shimmering
     Mana, Holy Warping, Secluded and Mendicant's Experience, Glimmering Skill, Murphy's the Exploding Shrine,
     the rest Refill).
   - **Game data, layer 2 (translate), townspeople and shops: done (2026-12-01, `tools/translate_towners.py` +
     `rules/towners.json`).** Old Tristram's twelve townspeople (Hellfire's farmer, Complete Nut and Celia
     included) with their places (Diablo I squares doubled into Diablo II sub-tiles), animation order, greeting
     and gossip rows of Diablo I's text and their store menus, in Diablo I's own words (towners.tsv). The shops
     are Diablo I's, written down from its code and kept as Diablo I's text-menu stores (decision 6):
     - **Griswold:** 10-24 basic items, any weapon or armour base the shop level allows (Diablo I's double-chance
       bases twice); 15 premium magic items at the character's level plus each slot's offset (premiumlvladd,
       read from the program), affixes from half that level, moving on as the character levels.
     - **Adria:** mana potions and a Town Portal scroll always, up to three spellbooks (shared-book spells only),
       then misc items and staves; staves always magic. She recharges staves.
     - **Pepin:** healing potions always, then healing scrolls, rejuvenation potions and elixirs; healing is
       free.
     - **Wirt:** one magic item at the character's level (affixes up to twice it), 50 gold to look, priced as
       Hellfire (three quarters of its value). **Cain** identifies for 100 gold.
     - **Shop level** is Diablo I's (deepest Darkening level visited + 2, between 6 and 16), turned into a
       Diablo II item level by each difficulty's level map, so Nightmare and Hell shops stock exceptional and
       elite bases (shop_levels.tsv: 14-20 in Normal, 43-50 in Nightmare, 77-80 in Hell). Basic stock is new on
       every visit to town, as in Diablo I.
     - **Prices:** items cost their Diablo II price (layer 2); shops buy at a quarter, repairs and recharges
       follow Diablo I's formulas, and Diablo I's value caps are turned into Diablo II gold (x 2.36, the median
       of layer 2's normal-tier costs over Diablo I's values).
     - **Elixirs** are sold to every character, as in Diablo I's single player; what they do is below.
     shops.tsv holds each shop's rules and shop_items.tsv every base a shop may stock with its levels.
   - **Game data, layer 3, elixirs: done (2026-12-01, `tools/darkening.py elixirs` +
     `rules/darkening/elixirs.json`).** Owner, 2026-12-01: an allowance per difficulty, the same for every class.
     Each elixir gives Diablo I's permanent +1 until that attribute has gained +5 from elixirs in the current
     difficulty (+15 over Normal, Nightmare and Hell, 60 attribute points in all, about 12 levels' worth; Diablo
     II's own Lam Esen's Tome gives 15); after that it gives +5 for 96 seconds, like a Diablo II shrine, so
     elixirs stay worth finding and selling. Each difficulty a mod adds (Uber Iblis's harder ones) opens another
     allowance, as it opens another round of permanent shrines. Diablo I's per-class caps play no part.
   - **Game data, layer 2 (translate), quests: done (2026-12-01, `tools/translate_quests.py` +
     `rules/quests.json`).** Owner, 2026-12-01: the quest menu, every trigger and every reward 1:1 with Diablo I.
     All 24 of Diablo I's and Hellfire's quests, each written down from Diablo I's code (what starts it, its
     steps, what ends it, its reward, the ids of the texts, objects and monsters involved, with the code that
     does it), with the table read from the player's program (levels, multiplayer levels, set levels, single or
     any game, the log text) and the 111 lines the townspeople say about them (Qtalklist, as text rows) in
     quests.tsv and quest_talk.tsv. The rewards are the Darkening's translations of Diablo I's (the Empyrean Band,
     Heirloom Veil of Steel, Griswold's Edge, the Spectral Elixir's +3 to every attribute, outside the elixir
     allowance, and so on). Diablo I's rules for which quests a game has are kept: in single player one of the King
     and the Poisoned Water, and one of each quest group, chosen once per character and difficulty; in
     multiplayer the multiplayer set. Diablo I's quest log ('Quest Log', the spinning pentagram, the replayed text,
     'Close Quest Log') shows the Darkening's quests; Diablo II's stay in Diablo II's log. Hellfire's unfinished
     Little Girl and its unused Wandering Trader and Cornerstone are kept as Hellfire left them. Quest voice lines
     (owner, 2026-12-01): the Darkening classes speak Diablo I's; other classes use their own Diablo II voice
     lines, the nearest in meaning, and stay silent where none fits. The Chamber of Bone's tome teaches Bone Spirit
     instead of Guardian (owner, 2026-12-01: a different spell; Guardian is the Warrior's tree skill here), for
     the Darkening classes: the Chamber's own theme, at Guardian's Diablo I book level. Quest rewards are items any
     class can use, except spells (only the Darkening classes have the Diablo I spellbook): other classes get a
     skill point from the Chamber of Bone instead, Diablo II's own quest reward of that kind; Zhar's spellbook
     drops for everyone and sells at its grimoire price (owner, 2026-12-01).
   - **Game data, layer 2 (translate), areas: done (2026-12-01, `tools/translate_levels.py` +
     `rules/levels.json`).** The Darkening's 29 areas as Diablo II levels (levels.tsv: Old Tristram, the 16
     dungeon levels, Hellfire's Hive and Crypt, and the four quest areas with their names from the program), each
     with its area level per difficulty, tileset, music (from the program's track list) and Diablo I's monster
     rules: the level's pool (every monster whose dungeon range holds it, less those Diablo I never places), how
     many types Diablo I picks on a visit (simulated from its 24-type and graphics-budget limits: about six on
     the first levels, two or three deep down), the uniques of that level, the fixed additions (Diablo's level
     holds only Advocates, Blood Knights and Diablo; Hellfire's Hork Spawn, Hork Demon, Defiler, Arch Liches and
     Na-Krul) and Diablo I's density. Travel is Diablo I's (owner, 2026-12-01: no waypoints): stairs both ways,
     Town Portal, the town's shortcuts to the Catacombs, Caves and Hell (opened by visiting them, or in Hellfire
     at character level 10, 15 and 20; always open in multiplayer), the Hive's and Crypt's town entrances opened
     by their quests, and the quest areas' entrances (level_travel.tsv).
   - **Game data, layer 2 (translate), missiles: done (2026-12-01, `tools/translate_missiles.py` +
     `rules/missiles.json`).** Diablo I's 108 missiles (Hellfire's included) as Diablo II missiles.txt rows.
     Diablo I moves its missiles in code, so each row names the Darkening's function for it (darkening:<name>),
     which runs Diablo I's behaviour (Firebolt speeding up with level, Charged Bolt's wandering sparks, Lightning
     hitting along its line, Bone Spirit taking a third of life, Apocalypse hitting all in sight...); a Diablo II
     missile of the same role gives collision, client functions and flags (fire bolt, fire ball, Hydra for the
     Guardian, fire wall, lightning, chain lightning, nova, charged bolt, holy bolt, bone spirit, inferno, the
     Acid Beasts' goo, the Assassin's ground trap for the runes, explosions; spells with no missile of their own
     on a plain effect). Diablo I gives the look and sound: its art (74 drawn, one file per direction or phase,
     all converted), frames, animation speed retimed to 25 ticks, element, and its cast and hit sounds (49).
     Diablo I's town portal is a missile that makes the portal; in Diablo II the portal is an object, which the
     Darkening's function makes.
   - **Game data, layer 2 (translate), sounds: done (2026-12-01, `tools/translate_sounds.py` +
     `rules/sounds.json`).** Diablo I's sound table as Diablo II sounds.txt rows (1,300: its 1,016 sounds and
     284 monster takes), each named by Diablo I's path and keeping its flags (streamed speech stays streamed).
     Monsters: Diablo I's attack, hit, death and special sounds, two takes each, as 51 monsounds.txt sets given
     to all 238 monstats rows (uniques and bosses take the family they are built on, as in Diablo I). Items:
     the drop and inventory sounds Diablo I picks by drop animation (329 items). Speech: every text line's
     sound (text_sounds.tsv; 334 of 338). Missiles: their cast and hit sounds as TravelSound and HitSound. The
     Darkening classes speak Diablo I's lines for Diablo II's voice events where Diablo I has one (can't use yet,
     no room, not in town, no mana, hurt, dying; class_sounds.tsv); the rest stay silent, as do other classes
     where nothing fits (owner). Six sounds Hellfire's table names were never shipped in any of its archives;
     their four text lines are silent in Hellfire and stay silent here.
   - **Game data, layer 2 (translate), text: done (2026-12-01, `tools/translate_strings.py` + `rules/strings.json`,
     `tools/tbl.py`).** Every name and line the Darkening shows, as Diablo II string tables, built from the
     player's files when the tool runs (nothing committed): 1,653 strings. Names of monsters, items and their
     base types, prefixes and suffixes (Diablo I's "of <suffix>" kept), uniques, areas, objects, quests,
     townspeople, shrines, elixirs, classes and skill tabs; the store windows' lines, one key a line; the skills'
     names and descriptions (skilldesc's str name, short and long; the Darkening trees' descriptions are their
     working text, to be polished; Diablo I's spells show none, as in Diablo I); and Diablo I's own text arrays:
     all 338 speech and book lines, the 54 messages over the play area (shrines, quests), the panel buttons, the
     story books, class names and Hellfire's oils. A name stays its own key where Diablo II has no such key or
     the same text; where Diablo II's key says something else it becomes darkening:<name> (7: e.g. the suffixes
     "fire" and "flame", the store's "Identify"). Uniques keep their name as key because it is their identity.
     Output: strings.tsv, darkening.tbl (the Darkening's strings alone) and Diablo II's patchstring.tbl with
     them added (1,179 -> 2,759 of its 10,000). `tools/tbl.py` rebuilds Blizzard's three English tables byte for
     byte but the CRC word, which it writes as 0 (to confirm in the engine that 1.14d does not check it).
     Still in Diablo I's code, not its tables: the character panel's labels, the stairs' and portals' names,
     the stores' prompts and item lines, gathered with the engine's Diablo I windows.
   - **The content pack: done (2026-12-01, `tools/assemble.py` + `rules/pack.json`, `tools/d2fields.py` +
     `tools/d2_fields.json`).** Everything above as one Iblis Engine content pack (`out/pack/darkening/`, never
     committed): for each of 18 Diablo II tables, the Darkening's rows in Diablo II's own columns (2,816 rows:
     the four classes, their stats, monsters, monster sounds, sounds, items, affixes, uniques, treasure classes,
     areas, objects, missiles, skills and their descriptions), the columns Diablo II does not read beside them
     for the engine's Darkening functions, the 44 spellbook additions to Diablo II's act treasure classes as
     edits, the Darkening's own 21 tables (quests, towners, shops, shrines, travel, classic inventory...), the
     string tables and a manifest. The pack only adds rows, so Diablo II's keep their numbers. Every cell is
     checked against how Diablo II 1.14d reads its column, taken from Iblis Codex's table code (`d2fields.py`
     reads each table's field list and Fog's reader: numbers, text sizes, four-character codes, and that a name
     or code it refers to exists in Diablo II or in the pack). The first check found 742 problems, fixed at
     their source: sound names over Diablo II's 31 characters (now darkening:<file>), Diablo I's affix powers in
     the number column group (now a group per power, from 1000), fractional mana per level (now whole numbers
     under a finer manashift), the areas' Diablo I monster-type count (whole now; the exact value kept as
     d1NumMon), Diablo II skill names the Darkening's spells share (the pack names skills by their
     darkening:<skill> id), and Diablo I's Familiar, which Diablo II also has (darkening:Familiar in the pack;
     excel/renames.txt). Now: 0 problems. The report lists what the engine must provide: the missiles', objects'
     and monster AI's Darkening functions, the Darkening act, new item properties (life to mana, the jesters'
     random effect...), the object art tokens, and more than Diablo II's seven classes.
   - **Diablo I's unused content, restored (owner, 2026-12-01).** 60 of Diablo I's and Hellfire's 228 inventory
     pictures are used by no item and no code; `rules/unused_art.json` lists them (index, look, Hellfire's source
     name, what the Darkening gives them) and `tools/unused_art.py` finds them again in the player's files and
     draws the sheet. What uses them now:
     - **The Black Reliquary: done (`rules/darkening/keys.json`, `darkening.py keys`).** Picture 46 (owner's
       pick), the key of the routing spec (Drive: BLACK_RELIQUARY_OLD_TRISTRAM_ROUTING_SPEC.md), as a misc row.
     - **Hellfire's 25 cut items: done (`rules/darkening/cut_items.json`).** Pictures and source names survive
       (ITEM_MANARING, the Decay and Devastation families...); each is designed in Diablo I's terms (base,
       powers, price) and balanced by `translate_items.py` exactly as Diablo I's uniques: the rank its price
       earns among them (without moving theirs) sets Diablo II's requirement and level.
     - **The Sorcerer's Sentinel and Mind Mace: done (`rules/darkening/classes.json`, kind "restored").**
       Diablo I's two cut spells whose graphics survive (sentup/sentfr/sentout, mindmace); Arcana rows 3 and 1,
       with the other designed tree skills to balance.
     - **Diablo I's cut quests: designed and checked (`rules/darkening/cut_quests.json`,
       `darkening.py cutquests`).** The Strange Map (its countdown frames and doom.smk), the Butcher's old
       chamber (rnd5.dun, fbutch3.smk), the worm lair (lair.dun, the never-placed Wyrms), Wirt's treasure map,
       Shadowfang with the cut priest Tremain (his eight recordings), Tremain's Lightforge beside Lazarus's
       quest, the Island of the Sunless Sea, Izual and Azurewrath, Andariel's lair beyond the woods, Horazon's sanctum
       (through the Hall of Heroes, hero1/2.dun) and the townspeople's errands (the Maze). Their six bosses
       are made by `translate_monsters.py` at the area level of where they stand; their three uniques and six
       items go through the same balancing; 148 of 150 recorded lines are in the player's files (Izual's and
       an unknown speaker's are not). Decided (owner, 2026-12-01): the owner transcribes the cut lines himself (they
       were never written into the text table; the transcripts stay out of the repo); Tremain uses Diablo I's
       own cut sprite of him (towners\priest\priest8.cel, in DIABDAT.MPQ); Izual is built on the Balrog.
     - **Grounded in the evidence (owner, 2026-12-01):** no puzzle the evidence does not describe. Bosses are
       Diablo I's own unused uniques where it has them (Warmaggot the Mad in the worm cellar, Grimspike and
       Doomlock as Horazon's two lieutenants). Each quest now works as its lines say: Town Portal cast in the
       Butcher's room opens his old chamber (Wirt's backwards lines; Diablo I's Butcher quest untouched); the
       worm cellar is the house across from Pepin's; a trinity of rocks hides the way to the Sunless Sea; a
       barrel is the key to Izual's prison; in Horazon's sanctum Grimspike is summoned at a circle of binding by his scroll and Blacktongue,
       bound in a pit, is let out by the journal's switch (the unused lever), both from the player's own lines; the missing men are
       found beyond the ash groves (a crack in the ground beyond the ash groves, a passage out to the woods,
       and a red portal from the woods into her lair in Hell). The Strange Map's
       +25 % for a missed hour is ours, and agreed. The Uber Butcher is a Pandemonium-style event: its way in
       is farmed, keys and pieces from three enemies, designed with the event. Horazon's quest stays as the
       evidence has it, with no boss of ours. The Hall of
       Heroes returns as an earlier Catacombs entrance; the Maze and the levers stay unused, as nothing says
       what they did. The errand items are named once their lines are transcribed.
     - **Cut monsters back in the game (owner, 2026-12-01):** Diablo I's 16 cut families (the Invisible Lord, the
       Wyrms, the Bone Demon, the Red Death line, the Incinerator line, the Hollow One line) return to the pools on
       the levels their own table gives (Hellfire's, owner 2026-12-01), and the unique monsters built on them come with them. The 15 uniques
       whose family never reaches their own level bring it with them (d1UniquesOwnType). Only Doomlock still
       cannot appear: his level, 28, does not exist. The cut quests' bosses (Warmaggot; Grimspike, Belial's lieutenant as
       the players' unused scroll line names him; Blacktongue, in Doomlock's place, as Azmodan's) stand in their quests only.
     - **More restored (2026-12-01):** Hellfire's cut Wandering Trader, the pedlar with the pack (his walking
       and standing art survive; his one line was never shipped), as a repeatable trade: a plain helm,
       shield or sword for a magic one of the same kind at the deepest level reached. The townspeople's eight
       unused lines about Tremain, found by elimination (one per speaker, spoken by no text line, quest or
       gossip). Wirt's Treasure Map is not a quest of its own: Hellfire's Grave Matters is its finished form
       and already speaks most of its lines; its four unspoken lines join Grave Matters as gossip. 10 of the
       cut lines have words in Diablo I's own text table; 139 are for the owner to transcribe. The cut
       quests' check now refuses a line the game already speaks.
     - **The Fallen Angel, walked through with the owner (2026-12-02),** against its lines as the owner transcribed
       them (kept in his work folder, not here): the key is not in a barrel, the barrel is the key, so breaking every
       barrel in a store on dungeon level 15 opens a red portal, as Lazarus's does; it leads to the Black Pit, our own
       level from Cain's legend, where Izual waits. Azurewrath, Cinadide's holy blade, is first a weapon against demons,
       with fire, not lightning, and no light radius. An area without a map (`"dun": ""`) is ours and is not looked up.
       Shadowfang, likewise (2026-12-02): priest05 starts it, priest06 follows Fleshdoom's death, priest07 is Tremain's
       spoken death at the handover; the blade goes into the Hellforge where it was forged. From the lines (owner, yes to
       all): Shadowfang gains life after each kill (`HEALKILL`, the Darkening's own power, Diablo II's heal-kill), no shop
       buys it (`d1NoSell` = darkening:refuse_sale in uniqueitems.darkening.txt, for the engine), and Fleshdoom has
       Diablo II's Extra Fast (`d1UMods` = fast in monstats.darkening.txt: MonUMod names the engine applies).
       A change to the rules needs the whole run order again, layer 3 included: the pack reads out/d2/mod/ first.
       Transcription (2026-12-02): the owner's hand transcription gave way to `tools/transcribe.py` (faster-whisper
       small.en on the CPU, Diablo's names as a prompt): all 139 cut townspeople's lines have words now, the owner's 31 and
       108 by machine, marked so in his sheet (his work folder, not here). Wirt's two Butcher's-chamber lines are spoken with
       the words in reverse order, not reversed sound. The same run over the player's 118 warrior recordings found every
       quest line TCRF lists, under one number for all three classes (player_lines in cut_quests.json).
       The Butcher's Old Chamber (2026-12-02): Wirt's riddle (his words in reverse order) and Adria's warning lead to
       Town Portal cast in the Butcher's room; the red portal opens the old chamber, a short fight, then a door locked by
       three farmed keys into the Uber Butcher's own level (Hell difficulty only; the owner's event).
       Quest progress and bosses (owner, 2026-12-02; pack.json game_rules): quests stay done per character
       and difficulty from game to game, as in Diablo II; bosses respawn in every game, quest done or not, and drop
       again, but a finished quest's reward is given once. Lachdanan and Tremain, who die at peace, do not come back.
       The Uber bosses (owner, 2026-12-02; Q_UBERS), just like Diablo II's: Hell difficulty only, no journey to a
       place. Minor keys, the gold sphere, box and pyramid, drop from Gharbad, Zhar and the Warlord of Blood (bosses
       respawn every game while quests stay done). A whole set transmuted in the Horadric Cube in Tristram opens a red
       portal to one of three lesser Übers at random, never the same one twice in a game (nine keys for all three):
       Uber Red Vex and Uber Black Jade together, Uber Lachdanan, Uber Lazarus. They drop the major keys, the jewelled
       orb, cube and pyramid; the three cubed in Tristram open Burning Tristram, Diablo I's town on fire, where
       Infernal Diablo, Uber Butcher and Uber Leoric wait; not the Hellfire Torch (owner); Infernal Diablo drops the Soulstone Shard, a fighter's unique charm (Apocalypse
       when struck, life stolen, crushing blow, thorns, less light), and Uber Na-Krul the Cornerstone Fragment, its
       caster's and ranged counterpart (elemental skill damage, enemy resistances down, Immolation on striking, mana
       stolen, piercing, knockback); both carried one per character, added by darkening.py uniques. The Shard, a small charm,
       shows Diablo II's own unused picture of Diablo's Soulstone (invdss, named, not copied); the Fragment, also a
       small charm, Diablo II's unused glowing stone (invsol, with its unused drop animation flpsol). An Über does not
       replace its boss: Red Vex and Black Jade still stand by Lazarus, and the Übers are fought only in their own
       arenas (Diablo I's unused blood-floored rnd6.dun, copies of the Skeleton King's and Lazarus's lairs). Key sets
       cross over with Diablo II's (Terror, Hate, Destruction in Tristram; the gold keys in Harrogath), whole sets
       only. An alternate track, the Hellfire one, takes the same keys cubed in the Sunken Temple, a new
       underground temple (Crypt tiles, no monsters) unearthed in Tristram's graveyard once the character has killed
       both Na-Krul and Diablo on Hell difficulty (darkening:unearth): Uber Horazon (in Diablo I's unused hall with a stone circle,
       rnd1.dun), Uber Fleshdoom or Uber Defiler, whose major keys (pictures 2, 3 and 49: the Crimson Scroll,
       the Azure Scroll, the Scrap of Hide) open the alternate fight in the Burning Prison (Na-Krul's
       prison from the Crypt, larger and on fire): Uber Izual, Uber Andariel and Uber Na-Krul; Uber Na-Krul drops the
       Cornerstone Fragment. The Übers keep Diablo I's art and ways of fighting and take Diablo II's
       Ubers' values (a cut-quest monster's "anchor"), all level 110, 660,000 HP in Hell. The names are ours. The cube
       recipes are engine hooks (darkening:uber-portals, darkening:cube-gold-keys). The Butcher's old chamber is now
       the cut quest alone, fully restored in every difficulty: the red portal and a short fight (Night Clan goat men
       and archers with Black Death zombies); what it gives is still open. The Butcher is also a nemesis (pack.json
       game_rules): very rarely, 1 in 400 dungeon levels once his quest is done, he turns up unannounced at the
       level's strength (darkening:nemesis).
       The errands (2026-12-02), from the transcribed lines: eighteen, each with a start, a reminder and a closing line;
       where a line leaves the thing unnamed ('the right weapon'), the quest log names one at the player's depth (ours).
       Griswold steps weapons and armour up a tier and maxes an enchantment; Pepin's Clearwater gives an elixir; Wirt's
       tome needs the Crystal Eyepiece (his own line names it); Ogden's traveller's axe wakes on a Balrog's blood; Adria
       turns scrolls into their book and binds a device's crystal into a staff. New quest items take Diablo I's unused
       pictures (rules/unused_art.json). Gillian's bmaid28 joins Grave Matters, which her bmaid27 already starts.
       The words reach the game (2026-12-02): `darkening.py cutquests --transcripts <sheet>` reads the owner's sheet
       (file, words, source; kept in his work folder) into cut_quest_speech.tsv's text column, and translate_strings.py
       makes each a string keyed by the line's sound name (darkening:<file>), so the text box shows it. The repo never
       holds the words. The Strange Map was checked against Cain's own text-table lines (the two stars, the race against
       time); Farnham's map line (drunk21) is Hellfire's, spoken in Grave Matters, so it stays there. The Wandering
       Trader has no recorded line to check.
       Unused extras (2026-12-02): Cain's unused storyt03 (Lazarus acting strangely before Leoric's madness) is his topic
       in Tremain's Charge; a monster killed while turned to stone shatters (Diablo I's cut shatter1 graphic and
       shatter.wav; darkening:stone-shatter on Stone Curse); Cain's unused storyt00, a short Diablo reveal, is his
       Diablo topic when Lazarus is dead and the Strange Map was never picked up; on Hell difficulty the wounded townsman
       speaks his unused deadguy2, leading into the Uber Butcher event. bldboil.wav stays unused. No 'Catacombs circle
       room' turned up in the evidence; dropped.
       Graphics and sounds in the pack (2026-12-02): tools/pack_assets.py copies the converted files into
       out/pack/darkening (item pictures and drop animations under data/global/items/darkening, sounds under
       data/global/sfx/darkening, Diablo I's own art and media under data/global/darkening, all lower case), writes
       darkening/art.json and media.json (Diablo I's path -> the file in the pack) and checks every file the tables name:
       443 item pictures, 427 drop animations, 1300 sounds, 241 monster arts, 140 colour tables, 29 music tracks, 54 spell
       icons, all found. Resumable: it copies only what changed and stops at --limit seconds.
       Interface text from the code (2026-12-02): tools/exestrings.py finds each string the code shows (stores, panels,
       item descriptions, object and shrine names, game menu, help) in the player's own Diablo.exe and hellfire.exe,
       using the Devilution source only to label it by where it is used (file.function.n); the layout keeps labels and
       addresses, no text. 717 located (the rest are debug and shareware text); Hellfire's 703 become strings keyed
       darkening:ui:<label>. Izual's own line and the bound demon's (wlock01) were found in sfx\monsters with the named
       bosses' lines and are now spoken.
       Horazon's Sanctum, likewise (2026-12-02), from the player's own recordings: the warning tome by five pillars,
       Grimspike's scroll read at a circle of binding, a sealed door to Horazon's haven, his journal of the demon in the
       pit and the switch to the tunnels; both lieutenants dead, the enchantment is gone and the haven opens. The book
       that freed both (wlock01, not in the retail archives) is gone from the design.
       The sanctum is laid out like Diablo II's Arcane Sanctuary, walkways into the dark, but in Diablo I's own assets
       (Hellfire's Crypt tiles), not Diablo II's.
       Lights in the Wood, likewise (2026-12-02): Gillian's crimson shimmer is a glowing crack in the ground beyond the
       ash groves (Hellfire's own crack, as at the Hive); its passage, a short Caves level with succubi, comes out of a cave mouth in our woods (Tristram's
       tiles, our forest palette), and deep in the woods a red portal leads into Andariel's Lair, her corner of Hell as
       Cain tells it, built from Hell's tiles. The missing men are already dead.
     - **Checked against The Cutting Room Floor (2026-12-01: Cut Quests, Cut Monsters, Cut Audio, Cut Graphics,
       Hellfire):** every cut quest, family, unique monster and unused inventory picture there is covered. Corrected
       to its evidence: Grimspike is Belial's lieutenant (the players' scroll line), so Blacktongue is Azmodan's; the
       errands follow the page's summary of each line set (the stolen chest is Ogden's, the eyepiece is Wirt's tome's).
       Added: the players' unused lines tied to the worm cellar, Andariel, Izual, Shadowfang, the Sunless Sea and
       Horazon's sanctum (player_lines, numbers matched at transcription), and 23 unused graphics files (item drop
       animations, objects, quotes.cel; `rules/unused_art.json` files). Not yet used, for later: Cain's storyt00 and
       storyt03, the wounded townsman's earlier recording (deadguy2), the item breakage and other coded-but-silent
       sounds. The Prerelease Demo page could not be read (the site refuses automated reading).
     - **Spell icons (owner, 2026-12-01):** Diablo I's unused icons go to restored skills: the flaming eye to
       Sentinel, the four unused red ones (drawn for spells paid in life) to Blood Ritual, the book's Blood
       Boil, Horned Charge and Butcher's Reckoning; Diablo I's spells keep their own (d1Icon).
     - **Monster art:** every monster row names its Diablo I art (d1Art, d1Trn). The 13 never-placed
       families all have graphics and sounds in the player's files except Diablo I's cut Wyrms, whose
       graphics were never shipped; they take Hellfire's worm art (Monsters\AntWorm\Worm).
     - **Level pools: fixed.** Where Diablo I has two families under one name (the spear and sword Fallen
       Ones, two Skeletons, Horrors...), the pools named only the first; each family's own row now spawns.
     - **Inventory sizes: fixed.** Diablo I's items had no invwidth/invheight; they now take Diablo I's own
       (InvItemWidth / InvItemHeight).
   - **Attribute caps (owner agreed, 2026-12-01):** Diablo I's per-class caps stay unenforced; Diablo II's items
     and requirements assume uncapped attributes. Diablo I's permanent gains are bounded per difficulty instead
     (elixirs, shrines, the Fountain of Tears).
5. **In the engine** (after Iblis Engine reaches 1.14d parity, per its architecture decision that registries come
   after parity): a Diablo I item box for items marked d1Tooltip, Diablo I ground labels for d1Label, Diablo I
   palettes for Darkening graphics in every area, the new item stats in `rules/stats.json`, Old Tristram loaded as a real level behind the Black Reliquary portal
   (`BLACK_RELIQUARY_OLD_TRISTRAM_ROUTING_SPEC.md`), then the fixed quest levels, then the generators.

## Decisions for the owner

1. **The tile grid: decided (owner, 2026-11-30).** Iblis Engine gets a Diablo I tile layer for Darkening levels;
   the art is not re-cut into Diablo II tiles. A Diablo I floor square (64x32) is exactly 2x2 Diablo II sub-tiles
   (32x16), so positions, collision (SOL) and pathing map with no rounding; only the drawing differs (Diablo I's
   pillars, up to 256 pixels tall, drawn bottom to top, instead of DT1/DS1). Re-cutting into 160x80 tiles
   (2.5 squares wide) would break the megatiles the random-dungeon generator builds with. It is engine work, so
   it comes after Iblis Engine's 1.14d parity; the converter keeps Diablo I's CEL/MIN/TIL/SOL as they are.
   **Built (2026-12-05, Iblis-Engine framework step D4):** `tools/d1_levels.py` cuts each tileset's pillars into
   two cel files (the floor row and the rest) and writes each level's square grid and SOL; the engine draws the
   floors first and the pillars in depth order with the units, and takes collision from SOL. Old Tristram is the
   first level on it. The pillars keep Diablo I's palette indices; each level carries its palette (a `.d1pal`) and the
   ranges it cycles, and the engine draws them in Diablo I's colours (decision 3; Iblis-Engine D4b), or in their
   nearest Diablo II colours without SDL. The Anvil of Fury is the first Caves level, for the lava.
2. **Player graphics: decided (owner, 2026-12-01): whole sprites.** Diablo I has no layers: each class is drawn as
   full-body sprites, one set per armour weight (light, medium, heavy) and weapon mix, for every animation and
   direction. Iblis Engine gets a whole-sprite player mode that picks the sprite set from the worn gear (Diablo
   I's rule: the armour's weight and the weapon and shield class), instead of cutting Diablo I's sprites into
   Diablo II's layers.
3. **Palettes.** Settled from the files (2026-11-30, `tools/palettes.py` on the owner's GOG copy): **half of the
   palette is one palette for the whole game, half is per tileset.** All 33 level palettes (town, Cathedral,
   Catacombs, Caves, Hell, Hive, Crypt and their variants l1_1..l1_5, l3pwater, l6base1..5 ...) have the same
   colours at index 0 and 128-255: the shared half players, monsters, items, spells and the interface are drawn in.
   Only 1-127 change with the tileset (the walls and floors; Caves and Hell cycle part of it for lava and water).
   The cutscene and loading-screen palettes (gendata\cut*.pal, quotes.pal, items\swrdflip.pal) are separate
   full palettes for full-screen pictures, and the grey `*palg.pal` variants replace almost everything.
   **Decided (owner, 2026-12-01): Diablo I's per-dungeon colouring.** The engine keeps each tileset's lower half
   (and the Caves' and Hell's colour cycling, and the quest palettes such as the poisoned water), as Diablo I does;
   the sprites need nothing, since they only use the shared half.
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
6. **The interface: Diablo I's, everywhere in the Darkening (owner, 2026-12-01).** "Literally everything" matches
   Diablo I: the townspeople's talk boxes (Diablo I's scrolling text box with the speech), the shops (Diablo I's
   text-menu store screens and item lists, not Diablo II's trade grid), Cain's identify screen, item boxes
   (d1Tooltip), ground labels (d1Label) and the rest of Diablo I's panels. **The classic inventory** (owner,
   2026-12-01) is a per-character option with two switches, any combination: in the Darkening's areas and in
   Diablo II's. (Superseded 2026-12-07 by DECISIONS.md's "The interface by place": no switches, the place and the
   class decide.) Defaults: the Darkening classes have it everywhere; other classes in Old Tristram and its
   dungeons. Diablo I's panel lacks Diablo II's gloves, belt and boots and holds 2 x 3 in the hands where Diablo
   II needs 2 x 4, so `tools/classic_inventory.py` (layout in `rules/inventory.json`) rearranges the slots inside
   Diablo I's own panel, at its own size and on its own stone: head, amulet and body stay put; the hands, grown
   to 2 x 4, move up to the top corners; gloves and boots take the hands' old place below them; the belt sits
   under the body with a ring on each side. The new frames are cut from Diablo I's own (every pixel Diablo
   I's), for the default panel and Hellfire's Rogue and Sorcerer panels; it writes the panels
   (out/d2/data/inv/classic/) and the layout in Diablo II's inventory.txt columns (inventory_classic.tsv).
   (A first try lengthened the panel with mirrored stone; the owner found it bad, 2026-12-01.) Each class sees
   one of Diablo I's three panels (owner, 2026-12-01): the Rogue's for the female classes (Amazon, Sorceress,
   Assassin), the Sorcerer's for the Monk and the magic-based classes (Necromancer, Druid, Warlock), the
   Warrior's for the fighters (Barbarian, Paladin); the Scions by the same rule, proposed (Huntress the Rogue's,
   Magus the Sorcerer's, Dervish and Berserker the Warrior's). The rest, settled from a mock-up (`tools/preview_classic_ui.py`;
   owner, 2026-12-01): weapon swap has no button, only Diablo II's existing hotkey; the gold count is Diablo I's GOLD box on the character panel, and dropping gold opens Diablo I's
   gold-drop box; no close button, as in Diablo I (the INV button or key); Diablo I's eight belt slots in the
   control panel are the belt's first two rows, and a belt's third and fourth rows open above them as another
   strip of Diablo I's slots; Diablo II's item pictures sit centred in Diablo I's cells (they fit within a
   pixel). The data marks what is Diablo I's (ui = diablo1 on townspeople and shops);
   the screens themselves are engine work, drawn from the converted interface art (`tools/convert_ui.py`).
5. **Resolution: decided (owner, 2026-11-30).** Fixed and adjustable, as in DevilutionX and Iblis Engine: the
   player picks the resolution, as for the rest of the game.
7. **Not a new act (owner, 2026-12-05).** "diablo 1 won't be a new act if the code doesn't need it to be. it can
   have its own quest trackers and menu and such. maybe a separate quest tab for darkening quests." The
   Darkening's places are reached by a way in from Diablo II and sit outside the act chain, with their own quests,
   menus and quest-log tab. The engine framework for it, in build order: Iblis-Engine `docs/DARKENING.md`.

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
