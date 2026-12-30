# What the Darkening took from Devilution, and what it changed

The Sustainable Use License (LICENSE.md) asks that modified copies say so. This folder's code is built on
Devilution (github.com/diasurgical/devilution, commit 3b861c2cb0e7dc0ec5dc789ec33e075aa0aeabd1, the source
reconstruction of Diablo 1.09 and Hellfire 1.01), Copyright its authors, under that licence.

## Copied unchanged

- `devilution/defs.h`, `enums.h`, `structs.h`, `LICENSE.md`
- `devilution/Source/drlg_l1.cpp`, `drlg_l2.cpp`, `drlg_l3.cpp`, `drlg_l4.cpp`, `gendung.cpp`, `monster.cpp`,
  `monstdat.cpp`, `themes.cpp`, `path.cpp`, `itemdat.cpp` (2026-12-07, SHA-256 2ef5ef8f…; read by
  `tools/d1_item_numbers.py`, and built since the drop below uses its tables), `spelldat.cpp` (2026-12-07, SHA-256
  e0fad1ef…, for the staves' spells), `objects.cpp` and `objdat.cpp` (2026-12-07, SHA-256 69f39d8a… and 81af3044…, placing
  the levels' objects), and every header of Devilution's `Source/` but `all.h` (declarations
  only). `devilution/Source/items.cpp` and `asm_trans_rect.inc` (2026-12-09, SHA-256 2b52295a… and 632d6bdb…, built
  for the stores' stock). The `.cpp` files are byte for byte Devilution's (SHA-256 checked when they were taken).

## Cut from a Devilution file

- `devilution/Source/quests_levels.cpp`: from `Source/quests.cpp`, the quest table, `InitQuests`, `QuestStatus`, the
  quest set pieces (`DrawButcher` ... `DrawBlood`) and `DRLG_CheckQuests`, as they are, with one change (below).
- `devilution/Source/lighting_vision.cpp`: from `Source/lighting.cpp`, `vCrawlTable`, `RadiusAdj`, `DoUnVision` and
  `DoVision`, as they are (placing monsters avoids what is seen from the stairs).
- `devilution/Source/effects_sfx.cpp`: from `Source/effects.cpp`, the sound table `sgSFX`, as it is (2026-12-09), with its
  count added at the end; `src/devilution_stubs.cpp`'s `PlaySfxLoc` names an object's sound by its file.
- `devilution/Source/control_text.cpp`: from `Source/control.cpp`, `fontframe`, `fontkern`, `gbFontTransTbl`,
  `control_WriteStringToBuffer` and `get_pieces_str`, as they are (2026-12-09, the stores' text widths).
- `devilution/Source/player_stats.cpp`: from `Source/player.cpp`, `MaxStats` and `get_max_strength` ... `get_max_dexterity`,
  as they are (2026-12-09, read by `items.cpp`).
- `devilution/Source/trigs_levels.cpp`: from `Source/trigs.cpp`, the piece lists, the trigger table and
  `InitL1Triggers` to `InitL4Triggers`, as they are.

## Changed

- `drlg_l1.cpp`, `drlg_l1_crypt_rndset` (2026-12-16): tests `L5dflags`, not `dflags`, as Devilution itself does since its commit
  0892561 (2026-12-10). Hellfire 1.01's function (hellfire.exe, 0x40DD3E) reads the array `L5ClearFlags` clears, and never
  `dflags`; what the older source noted as Hellfire's bug was the reconstruction's. The rest of the file is as it was taken.
- `objects.cpp`, `InitObjectGFX` (2026-12-11): Crypt 1 (level 21) loads Candle2 for the candles AddCryptStoryBook lays
  beside its story book. Hellfire's own InitObjectGFX doesn't load it there, and its SetupObject then finds the file only
  in what ObjFileList kept from an earlier level; the Darkening, making Crypt 1 with none kept, ran off the list.
- `quests_levels.cpp`, `InitQuests` (2026-12-11): single player's leaving-out of one quest of each group (Poisoned
  Water or Leoric, and one of QuestGroup1 to 4) is skipped: every quest is in every game (the owner, 2026-12-02). The
  draws it made were from glSeedTbl[15]'s own seed, which nothing after it reads.
- `quests_levels.cpp`, `InitQuests`: for the one game seed whose level-15 seed is 988045466, Diablo indexes
  `QuestGroup1[-2]` and writes to read-only memory; the Darkening marks nothing there (as DevilutionX does), drawing
  the same random number.

## Written for the Darkening (on Devilution's code)

- `src/all.h`: stands in for Devilution's `all.h`: its headers, without the operating system's and the game's others.
- `devilution/3rdParty/Storm/Source/storm.h`: stands in for Storm's header (the two names `monster.cpp` uses).
- `src/devilution_stubs.cpp`: the rest of Diablo's game as far as the monster code reaches it: `GetDirection`
  (engine.cpp), `SolidLoc` and `PosOkPlayer` (player.cpp) copied unchanged; graphics, sound, network, items,
  missiles and lights stand in, doing nothing (none draws a random number while monsters are placed); so do what
  `objects.cpp` reaches beyond placing objects (operating them: the player, items, sound, the interface), none of which
  draws a random number while objects are placed.
- `src/darkening_native.cpp`: what Diablo's game does around the generators for one level (multi.cpp's seeds,
  diablo.cpp's `LoadLvlGFX`, `CreateLevel` and `LoadGameLevel`'s monster steps, engine.cpp's random numbers and `InitLevelType`, copied where they are
  Devilution's), the files read from the Darkening's converted ones, and the Iblis Engine behaviour.
  The level's transparency regions (`dTransVal`) go to the engine with its grid (2026-12-09, Iblis-Engine 0173); for
  the lair, `setmaps.cpp`'s `DRLG_SetMapTrans` is copied unchanged as `SetMapTrans` and called as `LoadSetMap` does.
  Its `darkening.drop` (2026-12-07) is `Source/items.cpp`'s drop, rewritten to answer the engine's request instead
  of making Diablo's item: `RndItem` and `RndUItem` (the base, or nothing, or gold), `SetupAllItems`'s magic and
  unique rolls, `CheckUnique` (its bug kept: the last unique of the base is chosen), `GetItemPower`'s affix choice
  (the names only; the item's powers are the Darkening's rows) and `GetItemAttrs`'s gold, with Hellfire's
  `items_get_currlevel`, and `GetStaffSpell` and `GetStaffPower` for staves (the spell as the Darkening's skill at
  level 1, with Diablo's charges). Changed: the RNG's seed is the engine's for the drop; the single-player
  unique-once flags (`UniqueItemFlag`) are not kept.
  Its `darkening.automap` (2026-12-10, `automap.draw`, Iblis-Engine 0309) is `Source/automap.cpp` (Devilution's
  master, fetched 2026-12-10): `DrawAutomapTile`, `DrawAutomapPlr`, `GetAutomapType`, `SetAutomapView` and the
  AMP loading of `InitAutomap`, their logic unchanged, drawing through the engine's line and pixel calls; and
  `lighting_vision.cpp`'s `DoVision`, only its automap part, on the level as the engine keeps it; and since
  2026-12-16 (Iblis-Engine 0397) its `BFLAG_LIT` part again (`LitVision`), the same crawl from each player at the
  local player's light radius, for the engine to draw monsters only on lit squares (`DrawMonsterHelper`). Changed: the
  drawing loop places each megatile from the player's exact position instead of `DrawAutomap`'s cell walk with
  `ScrollInfo`; the map isn't scrolled, zoomed or shifted by open panels (scale 50, Diablo's default); a neighbour
  `SetAutomapView` marks past the map's edge is skipped; each level's explored squares are kept between games in the
  character's own file (2026-12-15, `AutomapSave`), as Diablo keeps them with the saved level.
  `Dungeon` gives the engine the level's megatiles (`dungeon`) for it.
  Old Tristram's map (2026-12-15, owner: "the auto map in Tristram needs to be d1 auto map"; `AutomapTown`) is
  DevilutionX's (github.com/diasurgical/devilutionX, commit 080011e, the same licence): its town map grid and tile
  shapes (`assets/levels/towndata/automap.dun` and `automap.amp`, as numbers in `src/town_automap.h`, written by
  `tools/town_automap.py`), the town's corner tiles of `InitAutomap`, the grid changes of `DrlgTPass3`,
  `TownCloseHive`, `TownOpenHive` and `TownOpenGrave`, the town's offset of `DrawAutomap` (its first tile at square
  8, 8), and the river, bridge and corner shapes of `DrawBridge`, `DrawRiver...`, `DrawCaveLeftCorner` and
  `DrawCaveRightCorner` (`AmTownShape`). Changed: the other shapes are drawn as Diablo's dungeons' (above), not with
  DevilutionX's wall joins; each warp, the Hive and the Crypt are known open by one square of its open look.
  Its objects' use (2026-12-07, `object.operate`): `objects.cpp`'s `BreakBarrel` (broken at the first blow),
  `OperateChest` (not a set level) and `OperateSarc`, with `items.cpp`'s `CreateRndItem` (`RndAllItems`, `RndUItem`,
  `SetupAllItems` at twice Hellfire's `items_get_currlevel`) and `CreateRndUseful` (`SetupAllUseful`), rewritten to
  answer the engine; the item from its base is the drop's code, shared. Changed: the sounds, animation flags, network
  messages and missiles (the traps, the exploding barrel) are left out; the skeleton is the monstats row of the one
  `PreSpawnSkeleton` made. Added the same way: `OperateSkelBook`, `OperateBookCase` (Zhar's talk left out), `OperateDecap`,
  `OperateArmorStand`, `OperateWeaponRack` and `CreateTypeItem` (`RndTypeItems`). In `darkening_diablo.dll` an item's
  index is turned into Hellfire's (darkening.dll's `DarkeningHellfireItem`) before `item_rows.txt` is read. Doors: `OperateL1LDoor` ... `OperateL3RDoor` are called unchanged on the level's kept `dPiece`, with a blank
  `pLevelPieces` (the micros `ObjSetMicro` copies for drawing) and empty `dMonster`, `dItem`, `dDead` (the engine is
  asked instead); each changed square goes to the engine. The same blank `pLevelPieces` is set before `InitObjects`
  when a level is made, as `AddL2Door` and `AddL3Door` call `ObjSetMicro` there (2026-12-08). Changed: a door square's SOL loses its walking bit
  (`IsDoorPiece`, by `AddL1Objs`, `AddL2Objs`, `AddL3Objs`' pieces): the door object blocks it in Diablo II.
  `DarkeningInitItems` is `items.cpp`'s `InitItems` and `AddInitItems` (with its `ItemPlace`) as far as their random
  numbers and squares: the potions go to the engine by their code; the quest items and Hellfire's notes left out.
  `UseShrine` is `OperateShrine`'s Mysterious, Hidden, Gloomy, Weird, Stone, Religious, Enchanted, Fascinating, Eerie,
  Divine, Sacred, Abandoned, Creepy, Quiet and Ornate, rewritten on the engine's User commands (the player's stats,
  skills, life and mana, his items' base stats); `DarkeningItemType` gives a base code's Diablo type (darkening.dll's,
  asked by darkening_diablo.dll). Changed: no message or sound; a spell Enchanted would take to 0 stays at 1; Hidden's
  last cut picks among the worn items. Then Magical, Cryptic, Holy, Spiritual and Glimmering the same way (casts, a teleport, gold, identifying);
  Spiritual's gold goes to the player's gold, not as piles in his inventory. Thaumaturgic too: its chests reopen through the engine,
  where their rooms are filled.
- `devilution/types.h`: stands in for Devilution's `types.h` (it includes `src/all.h`), for `items.cpp`.
- `src/items_names.h` (2026-12-09): included before `items.cpp` alone; it renames the functions of `items.cpp` that
  `darkening.dll` already has as its own rewrites (`CreateItem`, `SpawnUnique`, `item`, `golditem` and the like get a
  `dki_` name), so both are built and neither is changed.
- `src/items_glue.cpp` (2026-12-09): the store arrays `items.cpp` fills (`smithitem`, `premiumitem`, `witchitem`,
  `healitem`, `boyitem` ...), and stand-ins for what it reaches outside the stores' stock (drawing, the inventory's
  placing, Storm's registry), doing nothing.
- `src/darkening_stores.cpp` (2026-12-09): Diablo's stores, from `Source/stores.cpp`, on Iblis-Engine's store box
  (0154, its lists 0180) and `QuestGiveItem` (0181). Each player has his own stores. The stock is made by `items.cpp`'s
  own `SpawnStoreGold`, `SpawnSmith`, `SpawnPremium`, `SpawnWitch`, `SpawnHealer` and `SpawnBoy`, as `SetupTownStores`
  calls them when the player comes into town, from the player's class, level and base stats (the engine's) and the
  deepest level he has visited. Griswold's basic items: `S_StartSBuy`, `S_ScrollSBuy`, `PrintStoreItem`,
  `S_StartConfirm`, `S_StartNoMoney` and `SmithBuyItem` rewritten on the engine's store box: the bought item is given
  by its Diablo II code, identified, and the gold taken from the player's. Changed: an item is red by the player's base
  stats, not his stats with items; "no room" shows after Yes, not before the confirmation (the engine places the item,
  Diablo II's way, in the first free space); not yet Adria, Wirt, selling, repairing, recharging or identifying.
  Griswold's premium items (2026-12-09): `S_StartSPBuy`, `S_ScrollSPBuy` (the list skips the empty places) and
  `SmithBuyPItem` (the place made again by `SpawnPremium`) the same way, the stores starting as `InitStores` leaves them
  (no premium items, their level 1, no item for Wirt). A magic item is given with its affixes' rows and the numbers
  `SaveItemPower` drew for them, read back from the item's fields (`PowerRoll`); the engine scales each from Diablo's
  range to the row's (Iblis-Engine 0181), and makes it whole (0187). Changed: where Diablo draws two numbers for one
  power (TOHIT_DAMP's to-hit beside its damage), the row's to-hit follows the damage's draw; a power whose row the tables
  don't hold yet (deferred.txt) is left out, and an item left with no power is given plain.
  `DarkeningAffixKey` (2026-12-09): an affix as its row's key, by `data/darkening/affix_keys.txt` (tools/engine_pack.py),
  for the stores and the drop: a prefix whose name Diablo II's prefixes use has a "darkening:" key ("darkening:Garnet",
  Diablo's two "Fine" "darkening:Fine" and "darkening:Fine#2"), and the drop had named such a prefix by Diablo's name,
  which found Diablo II's row of that name; a deferred row's affix is left out (it had given a random one).
  Adria's items (2026-12-09): `S_StartWBuy`, `S_ScrollWBuy` and `WitchBuyItem` the same way (the first three, the mana
  potions and the scroll of town portal, stay). A staff's spell (`GetStaffSpell`) is given as the Darkening's skill in
  charges, at level 1, with Diablo's charges (as the drop's staves; shown since Iblis-Engine 0191), and a book as the
  Darkening's book of its spell (its suffix). Changed: a book whose spell 1.0's tables have no book of (Telekinesis,
  whose skill waits on the engine) isn't listed, as Diablo II would make it a book of another spell; a potion goes
  where Diablo II puts a bought item, not first in the belt (`SpecialAutoPlace`). The books' suffixes are in
  `affix_keys.txt` too (`DarkeningAffixByName`), and the drop gives a plain book where it had asked for one of these.
  Selling to Griswold and Adria (2026-12-09): `S_StartSSell`, `S_StartWSell`, `SmithSellOk`, `WitchSellOk`,
  `S_SSellEnter`, `S_WSellEnter` and `StoreSellItem` rewritten on the store box. Each of the player's items (the
  inventory's, then the belt's) is made again as Diablo's ItemStruct from what Iblis-Engine 0198 tells of it: its base
  by its code (`GetItemAttrs`), a book's spell by its suffix, a staff's spell and charges by its charged skill
  (`GetStaffSpell`'s value), a unique by its name (`UniqueItemList`'s value), and a magic item's affixes with the number
  Diablo drew worked back from the row's value (`SaveItemPower` given that number, `PLVal`, `CalcItemValue`, the short
  name when the name is too wide); so its name, lines and price (its value / 4) are Diablo's. Changed: whether the gold
  fits is Diablo II's limit for the player's level (Diablo counts the inventory's free squares); an item with no Diablo
  base (Diablo II's own) isn't listed; a power whose row the tables don't hold yet (deferred.txt) adds nothing to the
  price; the armour shown is the item's own, which Diablo II rolled when it was made (a bought item's too).
  Repairing, recharging and identifying (2026-12-09): `S_StartSRepair` with `AddStoreHoldRepair` and `SmithRepairOk`,
  `S_StartWRecharge` with `AddStoreHoldRecharge` and `WitchRechargeOk`, `S_StartSIdentify` with `AddStoreHoldId` and
  `IdItemOk`, `S_StartIdShow`, and `SmithRepairItem`, `WitchRechargeItem`, `StoryIdItem`, on the store box and the same
  remade items: what he wears first (Diablo's InvBody places as Diablo II's body locations: the head, the chest, the
  weapon's hand, the other hand, the rings and the amulet), then his inventory. The item is repaired through its
  durability stat, recharged through Iblis-Engine 0301 (Diablo II's own recharge) and identified through the engine's
  identify. Changed: Diablo II's charged items are recharged whole (every charged skill), as Diablo's staves have one.
  Pepin's and Wirt's (2026-12-09): Hellfire's `S_StartHBuy`, `S_ScrollHBuy`, `S_HBuyEnter` and `HealerBuyItem` (the
  first two, the healing potions, stay; "Back" chooses the menu's row 16, as Hellfire's code does), and `S_StartBoy`'s
  two menus (with and without `boyitem`), `S_BoyEnter` (50 gold to look), `S_StartBBoy`, `S_BBuyEnter` and
  `BoyBuyItem` (Hellfire's price, a quarter less than the item's value; 1.09's, half more, in darkening_diablo.dll).
  Changed: a potion goes where Diablo II puts a bought item, not first in the belt.
- Lair of the Worms (2026-12-29, The Darkening 2's): `CreateSetLevel` also loads the unused `Lair.DUN`, with `MonstConvTbl`'s 93 and 94 read as the
  Wyrm and the Cave Slug while it does, and places Warmaggot the Mad and a chest (docs/CUT_QUESTS.md). The table itself is unchanged.
- The Butcher's Old Chamber (2026-12-29, The Darkening 2's): `CreateSetLevel` also makes Belzebub's cellar, read from the player's install, with its
  monsters and bodies placed here; level 2 has a closed exit in the Butcher's room (docs/CUT_QUESTS.md). The Butcher there thinks
  with `MAI_Cleaver` as it is; what it decides is done at a run, or with a quicker blow, by `ButcherBlow`.
- Horazon's Sanctum (2026-12-29, The Darkening 2's): `CreateSetLevel` also makes Belzebub's walkways, Pit and great hall, read from the player's install,
  with their books, lever, chest and monsters placed here (`CreateHorazons`); a square with no piece is solid. Level 8 has a marked floor and
  a closed exit on it, laid after the level is made and only where the quest's levels are in the pack (`SanctumFloor`; docs/CUT_QUESTS.md).
- Lights in the Wood (2026-12-29, The Darkening 2's): `CreateSetLevel` also makes Belzebub's passage and forest, read from the player's install; at 48 by 48
  megatiles they don't fit `dungeon[]`, so `CreateWoods` lays the squares itself (docs/CUT_QUESTS.md).
- objects.cpp `SetupObject` (2026-12-29): the search for the object's picture stops at the list's end. It ran past it for an object whose file isn't loaded for
  the level, which the cut quests' levels have; Diablo's own levels never do.
- The Island of the Sunless Sea (2026-12-30, The Darkening 2's): drlg_l3.cpp sets Belzebub's chamber in dungeon level 12 (`DRLG_L3Chamber`), only in a
  pack with the quest: without it the caves are made as before, draw for draw. The chamber is 10 by 10 since the owner found its cave mouth standing alone (2026-12-30). The island is laid by `CreateWoods` (docs/CUT_QUESTS.md).
- Shadowfang (2026-12-30, The Darkening 2's): `MAXDUNX` and `MAXDUNY` are the level's size (`gnDunSize`), 112 on every level but the River of Flame's 176, and the
  level arrays are `DUN_MOST` (176) each way; drlg_l4.cpp sets the room of the lever in dungeon level 14's first room, only in a pack with the quest.
- `CreateWoods` (2026-12-30) clears the object list and the squares' marks first, as `LoadL3Dungeon` does: in a game whose first level made was Forest's Edge its dead
  men all lay on one square.
- The Fallen Angel (2026-12-30, The Darkening 2's): level 15 has eight barrels and a closed exit in their midst, laid after the level is made (`BarrelStore`), only
  in a pack with the quest; Diablo's own objects keep off the quests' squares on levels 12, 14 and 15. The Temple of the Damned is Belzebub's, read from the player's
  install. drlg_l4.cpp's `L4BTYPES` is seen from outside for it; the table is unchanged.
- Lazarus's lair (2026-12-30, both versions): objects.cpp `OperateBook` and `Obj_Circle` and monster.cpp `MAI_Lazurus` for the lair are run by `LairEvent`
  (darkening_quests.cpp) and `OpenLair` with `ObjChangeMapResync` as it is; the monsters' copy of the level opens with it.
- Ogden's bounty (2026-12-30, The Darkening 2's): monster.cpp `GetLevelMTypes` adds the type of a game's bounty to its level (`DarkeningBountyType`), as it
  adds Diablo's quests' own; without a bounty the levels are made as before, draw for draw.
- `test/`: the check against DevilutionX's level fixtures (README.md).
