# Audit: version 1.0 against Diablo 1.09 and Hellfire 1.01 (2026-12-07)

The owner asked (2026-12-07) for a sweep of Diablo and Hellfire, compared with what the Darkening has, to list what is
left to do and what has to change for 1.0 ("Diablo I and Hellfire as they were, played in Diablo II", README).

**The sources:**
- Devilution's reconstruction of Diablo 1.09 and Hellfire 1.01 (`spelldat.cpp`, `monster.cpp`, `missiles.cpp`,
  `objects.cpp`, `items.cpp`, `quests.cpp`, `towners.cpp`, `stores.cpp`).
- DevilutionX.
- Jarulf's Guide to Diablo and Hellfire v1.62, the community reference for its formulas.

**What was compared:**
- this repo's `mod/` tables and `rules/`;
- the pack as installed (`Mods/iblis-darkening/patches/base`);
- `native/`;
- the in-game checks in docs/PLAYTHROUGH.md.

Where a line says "not checked", no one has looked yet, which isn't the same as it being wrong.

## 1. Already as Diablo

- **Levels:**
  - Diablo's 16 dungeon levels and Hellfire's 8 are made by Devilution's own generators for the game's seed, in
    Diablo's own tiles and colours.
  - The Caves' lava cycles.
  - Each level gets Diablo's monster types (`GetLevelMTypes`) and Diablo's unique monsters (`PlaceUniques`), and
    Diablo's AI routines drive them.
  - The quest set pieces are placed, and single player's quests are drawn from the seed (`InitQuests`).
- **Classes:**
  - The four classes are drawn from Diablo's own figures, by armour weight and weapon.
  - They start with Diablo's base attributes and Diablo's starting items.
- **Spells:**
  - Spells are learned and raised from books, to level 15, with Diablo's Magic requirement.
  - Runes and the 16 spell scrolls work.
  - Each class has its own skill with Diablo's formulas: Repair, Trap Disarm, Recharge and Search.
  - All 32 spells the pack ships cast and hit (Iblis-Engine docs/DARKENING.md, the D7 sweep).
- **Menus:** Diablo's spellbook (T) and character sheet (C).
- **Data that is complete:**
  - the quest table, with each quest's level, reward and speech (16 of Diablo's, 8 of Hellfire's);
  - the 12 townsfolk with their shops' stock rules;
  - Diablo's 26 shrines and Hellfire's 8;
  - every monster, item and missile row.

## 2. What is left to build

Ordered by how much of a playthrough each blocks.

### 2.1 Nothing in the dungeons but monsters (the biggest gap)

`native/src/devilution_stubs.cpp` stands in for `AddObject` and Diablo's item code with functions that do nothing.
So a Darkening level has no objects and no items on the floor. That leaves out:

- **The objects:**
  - chests;
  - barrels, and the Hive's and Crypt's pods and urns;
  - sarcophagi;
  - bookcases;
  - decapitated bodies;
  - weapon and armour racks;
  - candles and torches;
  - Diablo's 34 shrines;
  - the theme rooms' objects: the library, the blood and purifying fountains, the cauldron, the murky pool, the goat
    shrine, the tortured bodies and the skeleton tome;
  - levers;
  - the quest objects: Leoric's lever, the Blind's and the Blood's books, the Warlord's tome, the Anvil, the Pedestal
    of Blood, Lazarus's staff altar and the Vile Betrayer's magic circles;
  - doors that open and close;
  - traps, on chests, doors, sarcophagi and walls (Trap Disarm has nothing to disarm).
- **The items Diablo leaves on the floor:** `InitItems`.

**The work:**
- Port `objects.cpp`'s placement (`InitObjects`, the theme rooms' `AddObject` calls) as a native behaviour.
- Port the operating code for each kind: open, break, read, pull, take the shrine.
  - Diablo II objects where one does the same (a chest, a barrel, a door, a well).
  - Native code where none does (Diablo's shrines, the trapped chests, the quest objects).
- `rules/objects.json` already maps the 91 object rows to Diablo II models, but the pack doesn't install them:
  there is no `objects.patch.txt`.

**The steps (2026-12-07):**
1. Done: a populate behaviour can place objects (Iblis-Engine 0099: an entry `"object:<objects.txt Name>"`). Seen
   with Diablo II's barrel in Cathedral 1.
2. Done: the pack installs the Darkening's object rows (`tools/object_pack.py`): rows 583 to 673 after the nine
   spawner places, 81 art tokens with Diablo's sprites one direction each (idle, used and opened frames as Diablo's
   object code steps them), the whole `objtype.txt`, no automap marks (the Diablo levels lie too far out for the
   automap's 16 bits, an assert). The 25 objects whose use is a native behaviour (chests, shrines, levers, the
   quest objects...) do nothing when used until step 4 (`deferred.txt`). Seen in Cathedral 1 (placed by a
   temporary line): the sarcophagus and the left shrine in Diablo's art, clicking the sarcophagus labels it and
   does nothing. Known: the cathedral's light (`L1Braz`) draws as a speckled glow, its colours to check against
   Diablo.
3. Done: the native code runs Diablo's own `objects.cpp` (copied unchanged) in Diablo's order (`InitObjectGFX` with
   the level's graphics, `InitMonsters`, a seed drawn, `InitObjects`, then `CreateThemeRooms`) and writes each object
   into the populate plan as `object:<its row>`. Cathedral 1 for one seed: 124 objects, every kind with a row; the
   barrels, chests and lights seen in place. Two differences from Diablo until later steps: the theme rooms come
   before Diablo's `InitItems` (step 5) has drawn its random numbers, so their contents and the monsters they add
   (Cathedral 1: 44 more) are not Diablo's for that seed; and the skeletons Diablo hides in sarcophagi and theme
   rooms (`PreSpawnSkeleton`, 18 on Cathedral 1) are left out until opening them comes (step 4).
4. Operating each kind. Decision (Claude, 2026-12-07): every Darkening object is used by Diablo's own code, not
   Diablo II's operate functions (Diablo II's barrel, corpse, racks and bookshelf drop Diablo II's treasure, not
   Diablo's), through Iblis-Engine's `object.operate` behaviour (0103).
   - Done: barrels, chests and sarcophagi. The level's objects are made again once per level and game, each with the
     seed and contents Diablo rolled for it, and the one at the square used runs `BreakBarrel`, `OperateChest` or
     `OperateSarc` from its own seed: Diablo's items (`CreateRndItem`, `CreateRndUseful`), and the skeleton
     `PreSpawnSkeleton` kept in it now comes out. Objects on `diablo:` levels go to `darkening_diablo.dll`, as their
     levels do. Seen on Cathedral 1: a barrel broke and released its skeleton, a chest opened and dropped Rags, a
     sarcophagus opened and dropped 10 gold (objects placed by `-testobject`, matched to the level's own by a
     test-only stand-in, since removed).
   - Done: the opened frames show. The rows kept Diablo II's `StartN` (its barrel's opened mode starts at frame 9),
     past the end of the Darkening's one-frame opened art, so a broken barrel drew nothing; every `StartN` is 0 now
     (32 values in 17 rows). Seen: a broken barrel's staves stay on the floor.
   - Done: books, bookcases, the decapitated body and the racks: `OperateSkelBook` (the skeleton book and the book
     stand: a scroll four times in five, else a book), `OperateBookCase` (a book; Zhar's words when his is taken
     wait on the quests), `OperateDecap` (any item), `OperateArmorStand` (armor by depth) and `OperateWeaponRack` (a
     sword, axe, bow or mace), with `items.cpp`'s `CreateTypeItem`. Each object's drop is in `-modlog`. Seen on
     Cathedral 1: a Book of Charged Bolt, a Book of Healing, a magic Cape (of Vitality), a magic Short Bow (of
     Readiness), 10 gold. Fixed on the way: `darkening_diablo.dll` (the `diablo:` levels) counts Diablo 1.09's item
     list, `item_rows.txt` Hellfire's, so its objects dropped the wrong base (a book shown as "Scroll of Nova"); it now
     asks `darkening.dll` for Hellfire's index of the same base (by name, type and occurrence). Known: books drop
     unidentified, as every magic item the engine makes (Diablo always shows a book's spell).
   - Done: doors (cathedral, catacombs, caves). Diablo's own `OperateL1LDoor` ... `OperateL3RDoor` run on the level's
     squares as its doors left them; each square they change goes to the engine (Iblis-Engine 0107 `ObjectSetSquare`),
     so its walls and collision follow; a door doesn't close on a player, monster or corpse. As Diablo II's doors, a
     door's own square blocks by the door object's collision (2 x 2, closed only), not its SOL, which its walk-to-door
     needs; the art shows Diablo's open frame (two on). Seen on Cathedral 1: a click on the door at 43,30 opened it,
     and the player walked through it; closed, it blocked the same walk. Not yet: the crypt's doors (Hellfire), a door
     closed again.
   - Shrines (plan, Claude, 2026-12-07): Diablo's `OperateShrine` on the player who used the shrine, through
     Iblis-Engine 0112's User commands (his stats, spells, life and mana, and his items' base stats), in steps:
     1. Done: Mysterious, Eerie, Abandoned, Creepy, Quiet (stats; Magic is energy), Fascinating, Sacred, Ornate,
        Enchanted (spells, a tenth of base mana for the first three), Divine (two potions, full life and mana),
        Religious, Stone, Hidden, Gloomy, Weird (durability, staff charges, defense, most damage). The kind is the one
        Diablo's `AddShrine` rolled. Seen on Cathedral 1 (each kind forced by a test-only stand-in): Mysterious,
        Eerie, Fascinating, Divine, Gloomy, Weird as Diablo's. Differences: a spell Diablo takes to level 0
        (Enchanted) stays at 1, a Diablo II skill can't be at 0; Hidden's last -20 picks among the worn items rather
        than rolling Diablo's body places; a weapon's most damage changes as a +max damage bonus. Not yet seen: worn
        items (the test character wore none), Enchanted with two spells known.
     2. Done (Iblis-Engine 0114): Magical (Mana Shield cast on the player at twice the level type's number), Cryptic
        (Nova, full mana), Holy (phased to a random square not solid and free of objects and monsters, Diablo's
        rolls), Spiritual (gold for each empty cell of Diablo's 10 x 4 inventory, Diablo's rolls, to the player's
        gold up to his limit, not as piles in the cells), Glimmering (every magic item identified). Seen: Spiritual's
        333 gold, Holy's move; Magical's and Cryptic's casts ran, not seen on screen; Glimmering not tried (nothing to
        identify).
     3. Done (Iblis-Engine 0116): Thaumaturgic: every plain chest of the level that was opened gets a new seed and is
        closed and usable again (the engine resets those whose room is filled). Seen: a Large Chest opened by a
        click, refilled by the shrine (closed on screen), opened again with new gold.
     4. Next: the map (Secluded), the potions turned to Rejuvenation (Eldritch), and Hellfire's (Oily, Glowing, Mendicant, Sparkling, Town, Shimmering, Solar, Murphy's); each needs an engine
        command it doesn't have yet.
     5. Diablo's message for each shrine ("You feel more agile"...), its sound.
   - Still to do: the exploding barrel's fire and the trapped chests' missiles; levers and the quest objects. Not
     yet checked: a real placed object used by a click; an object's state after its room is unloaded.
5. Done: `InitItems`, the items Diablo leaves on the floor: three to five healing or mana potions on free squares, in
   Diablo's order of random numbers (a seed drawn and unused, then `AddInitItems`, each potion from its own seed), so
   the theme rooms that follow now draw what Diablo's do (Cathedral 1 for one seed: 127 objects and 156 monster slots
   after its 7 theme rooms, 124 and 160 before). Each goes to the engine as `item:<code>:<level>` (Iblis-Engine 0109)
   and to `-modlog`. Seen: two Potions of Mana on Cathedral 1's floor. Wait on the quests: the Magic Rock and the
   Anvil of Fury (`SpawnRock`, `SpawnQuestItem`), and Hellfire's crypt notes. Not checked yet: the levels against
   DevilutionX for the same seed.
   Traps (decision, Claude, 2026-12-07): Diablo's trap arrows and fire bolts deal damage by the dungeon level, so they
   wait for a way to fire the Darkening's own missiles from an object, not Diablo II's trap monsters. Levers wait on
   the quests: Diablo's are set pieces that swap in a quest's map (`ObjChangeMap`) and add objects.

### 2.2 Quests, talk and shops (engine D8, D9)

Already tracked in Iblis-Engine docs/QUESTS.md (Q2 to Q6) and in HANDOFF.md. Without them none of these happen:
- none of the 24 quests can be given, done or rewarded;
- no townsperson stands in Old Tristram (the town is the only place with no `populate`);
- nothing is bought, sold, repaired, recharged or identified in town;
- the stairs 15→16 don't open (Lazarus) and the stairs up to town on 5, 9 and 13 don't exist;
- Leoric's tomb, the Chamber of Bone, the Poisoned Water's cave and Lazarus's lair aren't places yet.

D2 objects (2.1) come before most quests, which depend on the objects above.

### 2.3 The spells 1.0 can't learn

`mod/darkening/books.txt` holds 18 book spells. They come from the 2.0 split, in which the other Diablo spells sit
in each class's two skill trees. 1.0 gives the four no skill points, so those spells can't be had at all.

**Diablo's books that are missing in 1.0** (book level from `spelldat.cpp`):

| Spell | Book level | Hellfire only |
|---|---|---|
| Healing | 1 | |
| Heal Other | 1 | |
| Holy Bolt | 1 | |
| Telekinesis | 2 | |
| Lightning Wall | 3 | yes |
| Warp | 3 | yes |
| Reflect | 3 | yes |
| Berserk | 3 | yes |
| Flash | 5 | |
| Ring of Fire | 5 | yes |
| Stone Curse | 6 | |
| Mana Shield | 6 | |
| Phasing | 7 | |
| Elemental | 8 | |
| Guardian | 9 | |
| Golem | 11 | |
| Teleport | 14 | |

Each is 1 book level in the table.

**The book list has three spells Diablo never gave books:** Blood Boil, Blood Ritual and Invisibility. Diablo's
`spelldat.cpp` has them with no book (`sBookLvl` -1). They are 2.0's restored spells and shouldn't drop in 1.0.

**Not in Diablo as books, and left out correctly:**
- Infravision, Resurrect and Etherealize: scroll or staff only.
- Identify and Town Portal: Diablo II's scrolls, which the README keeps.
- Diablo's two rules in `GetBookSpell` (single player gets no Resurrect or Heal Other books) need checking once the
  list is right.

**Done (2026-12-07):** `tools/d1_book_list.py` rewrites `books.txt` from Hellfire's `spelldata`: the 32 book spells
exactly (the 17 above added; Blood Boil, Blood Ritual and Invisibility gone), each at Diablo's book level and cost,
dropping from monster level 2 x its book level. The native drop gives a dropped book its spell as Diablo's
`GetBookSpell` picks it (single player: no Resurrect or Heal Other book, as in Diablo). Still to check in game:
Warp, Reflect and Berserk (2.2), and the new books' suffixes once the pack is rebuilt.

**The work:**
- A 1.0 book list in `books.txt`: Diablo's and Hellfire's book spells exactly, at Diablo's book levels.
- The missing rows' models already cast (the D7 sweep cast Healing, Heal Other, Holy Bolt, Flash, Stone Curse,
  Phasing, Mana Shield, Elemental, Guardian, Teleport, Lightning Wall and Ring of Fire).
- Golem, Telekinesis, Warp, Reflect and Berserk need checking or building:
  - Golem's model is `par1 darkening:Golem` in deferred.txt.
  - Warp, Reflect and Berserk have rows but weren't in the sweep.

### 2.4 Staves of spells and their charges

In Diablo, a magic staff gets a spell with charges in place of a suffix ("Staff of Fireball", `GetStaffSpell`):
- the spell is picked by its staff level;
- Plentiful and Bountiful raise the charges;
- the Sorcerer's Recharge refills them.

The Darkening's item tables have no such staves. Only the unique items carry charges, and Plentiful, Bountiful and
nine more affixes wait on engine code (deferred.txt). Recharge works on charges but only finds them on uniques.

**Dropped staves (2026-12-07):** the native drop gives every staff a spell with charges as Hellfire does
(`GetStaffSpell`: the spell by the staff's level, charges between its staff minimum and maximum; `GetStaffPower`: a
prefix now and then), as Diablo II's own charged skill (Iblis-Engine 0090), the Darkening's `darkening:<spell>` at
level 1 (Diablo casts it at the player's own level in the spell; Diablo II's charges need a level). Still to do: the
staff's name ("Short Staff of Firebolt": Diablo II names it by its affixes only), its Magic requirement (sMinInt),
the charges' price, Plentiful and Bountiful.

### 2.5 Item powers waiting on the engine

`deferred.txt` lists the rows whose Diablo power has no Diablo II property yet:
- **39 unique items**, among them the Rift Bow, Gnat Sting, Gotterdamerung, Naj's Puzzler, Thundercall and the
  Heirloom rings;
- **11 affixes:** Angel's, Arch-Angel's, Plentiful, Bountiful, Jester's, Doppelganger's, and "of corruption",
  "thieves", "devastation", "decay" and "peril";
- **the swords' and maces' bonus against animals and undead.**

Each needs its stat in the mod's native code (rules/stats.json says what each must do).

### 2.6 The rest of the Diablo look on the levels

| What | State |
|---|---|
| Diablo's light radius in the dungeons | Not checked: units outside the light should be hidden, and the light radius changes with items |
| See-through walls | Not built (DARKENING.md: "still to come on the layer") |
| Diablo's automap | Not built |
| Each area's music (`d1Music` in levels.darkening.txt) | Not wired into the pack |
| The cinematics: Diablo's intro and ending, Hellfire's intro and ending | Diablo's ending wired (2026-12-09): Diablo's death plays the class's DiabVic movie and Diabend through Iblis-Engine 0169, then the menu; Smacker plays since Iblis-64 #81. The main menu's Cinematics screen has a Diablo tab with both intros and the three victories (Iblis-Engine 0171). Not wired: the intros at start, Hellfire's ending |
| Diablo's and Lazarus's own spells, the acid puddles | Not built (the D7 remainder) |
| The quest log page, the spell list (S), and Diablo's talk, shop, gold and item boxes | Planned: QUESTS.md Q4, docs/SPELL_LIST.md, D9 |

### 2.7 Hellfire's Tristram and the switch

| What | Diablo / Hellfire | The Darkening |
|---|---|---|
| The Hive and the Crypt | Entered from Hellfire's own town: the Hive in the farm's field, which the Farmer's rune bomb opens; the Crypt by the church, which the Cathedral map opens | Entered by two red portals that are always open |
| The Hellfire switch (D10) | — | Not built |

### 2.8 The interface by place (owner, 2026-12-07; README, "The interface by place")

**Built so far:**
- The spellbook (T) for the four classes, everywhere.
- **The switch** (Iblis-Engine 0075, 2026-12-07), with the character sheet (C) on it. In Old Tristram and its
  dungeons every class sees Diablo's sheet, Diablo II's Barbarian included. In the acts the four see Diablo II's
  panel.

The rest is to build.

**The engine work:**
- **The switch:** each place in the manifest carries `"ui": "diablo"`. The engine asks one question: "Diablo's
  screen for this panel, here, for this class?" That uses the place, whether the class is a Diablo class, and
  whether Diablo has the screen. The spellbook and the character sheet (0063/0064/0068) move onto it first.
- **The HUD:** Diablo's control panel (`panel8.cel` and its buttons), the orbs, the eight belt slots, the text area
  and the "Level up" button.
  Done (Iblis-Engine, 2026-12-07): the panel and its flasks (0079); the eight belt slots, drawn, clicked and used
  (0080); the keys 5 to 8, and the Diablo classes' eight slots with no belt worn (0082, `"belt": 1`). The six buttons,
  CHAR / QUESTS / MAP / MENU / INV / SPELLS, opening Diablo II's screens for now (0083, `"controlButtons"`). "Level up"
  (0084). The spell button, with Diablo II's skill list for the right hand for now (0085). The text area, naming
  what the cursor is over or holds (0086). The control panel is complete; still Diablo II's behind it: the quest log,
  automap, game menu and spell list (QUESTS, MAP, MENU, the spell button), and Diablo's monster lines in the text
  area (kills, the type's history).
  The inventory (2026-12-07, Iblis-Engine 0087): in Tristram's places every class's inventory is its classic panel
  (the Warrior's, Rogue's or Sorcerer's, by the 2026-12-01 mapping), with Diablo's layout. No close button, the gold
  on the panel's stone (0088). Seen in Old Tristram: the Darkening Warrior (an item equipped and moved), a Diablo II
  Barbarian on the Warrior's panel with his shield and axe in the classic hand slots, the Darkening Monk on the
  Sorcerer's panel. Still to see: the Rogue's panel. The Monk's empty life flask (seen 2026-12-07) is right: his
  save has 0 of 47 life (the sheet shows the 0 in red) though he stands; the save, not the flask.
  Found on the way: Diablo drinks a potion at full life (the potion is spent); Diablo II's healing spell declines
  it. To settle with the items (3.3).
- **The screens:**
  - the inventory panel, already cut by `tools/classic_inventory.py`;
  - the spell list (docs/SPELL_LIST.md);
  - the quest log (QUESTS.md Q4);
  - the automap;
  - the game menu;
  - talk and shops (D9);
  - item boxes, ground labels and the gold box.

**Order:**
1. the switch, with the sheet and book moved onto it;
2. the HUD;
3. the inventory;
4. the spell list;
5. item boxes and labels;
6. the rest, with D8 and D9 as they come.

## 3. What has to change: numbers that aren't Diablo's

These come from the design layer written before the 1.0 ruling (2026-11-30). Diablo's numbers were put on Diablo II's
scale then, because the Darkening was to run beside Diablo II and be entered from the Countess. 1.0 is entered from
the Rogue Encampment at level 1 and is to play as Diablo. **Decided (owner, 2026-12-07): Diablo's own numbers.** Each item below is therefore to be changed to Diablo's rule.
The exceptions are what the README keeps on purpose:
- the shrine and elixir limits;
- Diablo II's controls (running).

### 3.1 Monsters are on Diablo II's scale (the largest change; data done 2026-12-07)

`rules/monsters.json` places Cathedral 1 at Diablo II level 11, 40 and 75 for the three difficulties, then sets each
stat from its ratio to Diablo II's typical monster. In the installed pack:

| Monster | Diablo, Normal | The Darkening, Normal |
|---|---|---|
| Zombie | level 1, 4 to 7 life, 2 to 5 damage | level 11, 42 to 104 damage (Diablo II's percentages at its level) |
| The Butcher | level 1, 320 life | level 11, 555 life |
| The Skeleton King | 140 life | 468 life |

Lazarus, Diablo and Na-Krul are tied to Mephisto and Diablo II's Diablo.

That is why a new level-1 Warrior died on Cathedral 1 within 30 seconds (PLAYTHROUGH.md). For 1.0:
- Monsters take Diablo's level, life, damage, to-hit, armour and experience as they are.
- Nightmare and Hell use Diablo's rules (`monster.cpp`), not Diablo II's tables:

  | | Level | Life | Damage | Experience |
  |---|---|---|---|---|
  | Nightmare | +15 | x3 + 50, or + 100 in multiplayer (Hellfire) | x2 + 4 | 2 x (exp + 1000) |
  | Hell | +30 | x4 + 100 or 200 | x4 + 6 | 4 x (exp + 1000) |

  To-hit and armour rise as well.

**How (2026-12-07).** Diablo II scales a row's life, armour, experience, to-hit and damage by monlvl.txt for the
monster's level (D2Common `DATATBLS_CalculateMonsterStatsByLevel`). In Nightmare and Hell it also replaces the row's
level with the area's (D2Game's monster init). A row marked **noRatio**, a column Diablo II already has, is taken as
written for each difficulty and keeps its own level. So no engine change is needed, only the data:
`tools/d1_monster_numbers.py` rewrites `mod/excel/monstats.txt` from Devilution's tables (`monstdat.cpp`, built
as Hellfire) with Hellfire's code (`InitMonster`, `PlaceUniqueMonst`).

- Monsters get Diablo's level, life, damage, to-hit, armour and experience.
- Life is single player's, which Diablo halves. Diablo II's bonus for more players is added on top.
- Nightmare and Hell follow Hellfire's steps, including the byte and 16-bit wraps Diablo has.
- A unique monster takes its base monster's numbers, then its own.
- Resistant is 75 % and immune 100 %, with Hell reading the second set of flags.
- Rows Diablo doesn't have (the cut quests' and the Ubers', 2.0) are left as they are.

**Still Diablo II's after this:**
- **The formulas that use these numbers:** whether a hit lands, blocking, and how armour counts.
  - Diablo: a monster's to-hit is a percentage, 30 + to-hit + 2 x (monster level - player level) - the player's
    armour.
  - Diablo II: attack rating against defence, weighted by the two levels.
  - The to-hit values are written as Diablo's. Matching Diablo's chance needs a combat option (3.4).
- **Diablo II's experience table:** replaced by Diablo's for the four classes (3.4, 2026-12-07).

### 3.2 Monster resistances (done 2026-12-07 with 3.1)

| | Diablo | The Darkening |
|---|---|---|
| A resistant monster takes | a quarter of the damage (`missiles.cpp`: `dam >> 2`): 75 % in every difficulty | 50 % in Normal, 60 % in Nightmare, 75 % in Hell |
| An immune monster takes | nothing: 100 % | 100 %, 110 % and 125 % |
| For 1.0 | | 75 % and 100 %, by Diablo's flags (Hell's own flags in Hell) |

### 3.3 Items on Diablo II's levels and tiers (steps 1 to 3 done 2026-12-07)

`rules/items.json`:
- puts the item levels on the same Diablo II level map;
- gives every Diablo base Diablo II's three tiers (normal, exceptional, elite);
- re-levels the affixes by Diablo II's affix levels.

The README keeps "every item change the Darkening made" for 1.0. But the item levels follow the monster levels, so
3.1 and 3.3 go together. If the monsters go back to Diablo's levels, the drops need Diablo's item levels:
- the monster's level, with + 15 and + 30 in Nightmare and Hell;
- Diablo's affix and unique levels.

Otherwise a level-1 Zombie drops nothing. The exceptional and elite tiers have no Diablo counterpart. The owner
decides whether 1.0 keeps them.

**Plan and progress (2026-12-07).**

- **Step 1, the bases (done):** `tools/d1_item_numbers.py` puts Diablo's numbers on the Diablo bases (codes `d..`),
  from Devilution's `AllItemsList` (Hellfire):
  - level, Strength and Dexterity requirements, damage, armour, durability and price;
  - **no level requirement,** because Diablo has none;
  - the exceptional and elite versions don't spawn and are out of the treasure classes.

  Diablo's Magic requirements on the Short Staff of Mana, the spell scrolls and the runes are listed by the tool,
  for the engine's `item.requirement`.
- **Step 2, the affixes and uniques (done 2026-12-07):** `tools/d1_affix_numbers.py` gives each affix Diablo's
  level (`PL_Prefix`/`PL_Suffix` `PLMinLvl`) and each unique Diablo's (`UIMinLvl`), with no level requirements, from
  the `d1Level` column of the side tables (checked against Devilution: every level Diablo has agrees). The
  Darkening's own uniques and renamed suffixes keep the level the Darkening gave them; two uniques without one are
  left as they were. Diablo's lower bound (an affix rolls between half the item's level and the level) is the drop's
  own rule, step 3.
- **Step 3, the drop itself:** native code, because Diablo's rules don't fit Diablo II's treasure classes.

  | Diablo's rule | Where in Diablo's code |
  |---|---|
  | 59 % nothing, 30 % gold, 11 % an item | `RndItem` |
  | Any base up to the monster's level (difficulty included), drop rate 1 or 2 | `RndItem` |
  | The item's level is the monster's base level, without the difficulty step | `SpawnItem` |
  | Magic when a d100 is at most 10 or at most the level | `SetupAllItems` |
  | Affixes between half the level and the level | `GetItemBonus` |
  | A unique on a d100 of 1 or less (15 for a unique monster) | `CheckUnique` |

  The plan is a `monster.drop` behaviour in the engine, the way `monster.ai` works: the mod's native code ports
  those functions and names the base, quality, affixes or unique, and the engine makes the item.

  **Design (2026-12-07), from reading Iblis-Engine and its D2Game:**
  - *Binding:* a place's `"drop"` names a `monster.drop` behaviour; every monster killed in that level drops by it
    instead of its treasure class. The acts and places without `"drop"` keep Diablo II's drop.
  - *The hook:* D2Game `MonsterMode.cpp`, at the end of the death drop, just before `ITEMS_DropTreasureClassById`
    (after the treasure class is chosen, quest drops included).
  - *The request (`IblisMonsterDrop`, plain C like the others):* the monster (monstats Id), its level (difficulty
    included) and its base level, the difficulty, whether it is unique (or a superunique), the level id, and a seed
    from the monster's own (so a game replays the same drops). The behaviour writes: gold (an amount, 0 for none), and
    at most one item: a base code, the item level, a quality (normal, magic, unique), a prefix and a suffix by
    magicprefix/magicsuffix Name, or a unique by uniqueitems index. It returns 1 when that is the drop (nothing
    included), 0 to leave the monster to its treasure class.
  - *Making it:* the engine builds Diablo II's own `D2ItemDropStrc` (`ITEMS_CreateDropAtUnit`'s fields) with the
    base's row, the item level and quality, the affix ids in `nPrefix[0]`/`nSuffix[0]` (names resolved to the
    combined affix table's ids) or `bForce` with the unique's row in `nItemIndex`, and calls `D2GAME_CreateItemEx`;
    gold is the `gld` item with its gold stat set. Gold find and the drop's place follow Diablo II's.
  - *Steps:* (a) Iblis-Engine: the API, the place key and the hook, with a test behaviour in the engine's test mods;
    (b) the Darkening's native code: `RndItem`, `SpawnItem`, `SetupAllItems`, `GetItemBonus` and `CheckUnique` ported
    from `native/devilution`, naming Diablo's rows.

  **Done (2026-12-07):** (a) Iblis-Engine 0089; (b) `darkening.drop` in `native/src/darkening_native.cpp` (the port is
  listed in native/CHANGES.md), bound to every Diablo dungeon by `tools/engine_pack.py` (`"drop"`), with
  `data/darkening/item_rows.txt` (Diablo's item index to the Darkening's base code) written by the pack. Seen over
  300 drops of a Ghoul in Cathedral 1: 61 % nothing, 29 % gold (5 to 14, dungeon level 1's range), 10 % an item, two
  of them magic with Diablo's affixes. Staves get their spell (2.4). Not yet: the unique-once flags, the quest drops Diablo's monsters make (Diablo's own code places those).
  Also seen (2026-12-07): the Butcher (his Darkening row, `-testdummy 785` in Cathedral 1) drops The Butcher's
  Cleaver every time, as Diablo's special-drop monsters do; the engine gave his level as 1: that was his type's
  row (Diablo's MT_CLEAVER, level 1); Diablo's unique Butcher is level 6 (PlaceUniqueMonst: a unique without its own
  level takes its type's + 5), the Darkening's "The Butcher (2)", which also drops the Cleaver every time. Fixed
  2026-12-07: a unique monster placed by the native code takes the last row of its name, its own (also the Skeleton
  King, the Hork Demon and Na-Krul). In the dungeon the ground labels' dark boxes came out speckled green: Diablo's level
  palette (Iblis-Engine 0017) reached the label background. Fixed 2026-12-07 (Iblis-Engine 0098: the level's pixels
  under a see-through box take their Diablo II colour first), seen plain in Cathedral 1. The staff's spell: 2.4.

  Found on the way: the Darkening's present treasure classes list up to 38 bases a band, but the pack carries
  only Items 1 to 10 (`treasureclassex.darkening.txt` holds the rest). Step 3 replaces them.

### 3.4 The characters

| | Diablo | The Darkening |
|---|---|---|
| Life and mana | Diablo's formulas, per class (`player.cpp`). For example a Warrior has 2 x Vitality + 2 x level + 18 life | Diablo's own since 2026-12-07: hpadd and the gains per level and per point in `mod/excel/charstats.txt`, the starting mana above Energy as each class's `manaAdd` (Iblis-Engine 0091). Diablo's single-player extra 1/64 a level is left out |
| Attribute caps | Diablo caps each attribute per class (a Warrior's Magic stops at 50) | Not enforced (owner, 2026-12-01), only kept as `d1Max` |
| Experience | Diablo's table, to level 50, and its rule that kills of much lower monsters give less | Diablo's table, to level 50, since 2026-12-07 (`mod/excel/experience.darkening.txt`, each class's `experience`; Iblis-Engine 0092). A kill's experience follows Diablo's rule too (the monster's experience x (1 + (its level - the player's) / 10), none below 0; each class's `"experienceRule": "diablo"`, Iblis-Engine 0093). Diablo's multiplayer-only caps are not ported |
| Combat | Diablo's formulas for to-hit, blocking and armour (Jarulf ch. 4–5) | Diablo II's, kept for 1.0 (decided 2026-12-07 by Claude for the owner, to be confirmed): the ruling on Diablo's numbers names the monsters, items and the characters' life, mana and experience, not the formulas, and the monsters' and items' own to-hit, armour and block values are already Diablo's. Changing the formulas touches every hit in every place, for Diablo II's classes too |
| Player resistances | No difficulty penalty | None in Diablo's places since 2026-12-07 (each place's `"resistPenalty": false`, Iblis-Engine 0096); Diablo II's -40 and -100 stay in its acts |
| Movement | No stamina and no running | Diablo II's run and stamina (the README keeps Diablo II's controls) |
| Potions | Heal at once | At once, by Diablo's rolls, since 2026-12-07 (`native/src/darkening_spells.cpp` DrinkPotion, Iblis-Engine 0095): their rows had no healing at all before, so they did nothing |
| Kept on purpose for 1.0 (README) | — | A shrine's permanent gain once per character, and elixirs capped per difficulty |

## 4. Smaller fixes already known

- Catacombs 1 to 4: flat blue-grey bands outside the walled rooms, where Diablo has solid rock.
- Catacombs 3's grid differs when it is entered directly and when it is made beside Catacombs 4.
- ~~The Hive and Crypt portal labels end in a stray "-n".~~ Fixed 2026-12-07: the 24 dungeon level names had no string, so Diablo II showed each key with its "not translated" mark; the pack now gives each its string.
- Search costs 5 mana where Hellfire's costs 15. That follows the base layer's mana conversion, which section 3
  revisits.

## 5. Suggested order

1. **Section 3, Diablo's own numbers** (decided 2026-12-07), starting with the monsters (3.1, 3.2) and the drops' item
   levels with them (3.3).
2. **The 1.0 book list** (2.3). It is small and makes every Diablo spell learnable.
3. **Objects and floor items** (2.1). The levels look and play like Diablo only with them, and most quests need them.
4. **D8 and D9:** quests, talk and shops (2.2), in docs/QUESTS.md's order.
5. **Staves of spells** (2.4) and the waiting item powers (2.5).
6. **Hellfire's town ways in, then the switch** (2.7).
7. **The look:** light, see-through walls, automap, music, cinematics (2.6).
8. **A full playthrough,** recorded level by level and quest by quest in docs/PLAYTHROUGH.md.
