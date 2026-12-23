# Audit: version 1.0 against Diablo 1.09 and Hellfire 1.01 (2026-12-10)

The owner asked (2026-12-10) for an audit of the Darkening against Diablo, Devilution and DevilutionX, to find every
discrepancy. This replaces the audit of 2026-12-07 (in this file's history), which was mostly a plan of what was left
to build; most of that plan is built now (HANDOFF.md). References elsewhere to its sections ("AUDIT 2.1", "docs/AUDIT.md 3.3") point
to that version, commit 6e9a53a.

**The sources:**
- Devilution (github.com/diasurgical/devilution), the reconstruction of Diablo 1.09 and Hellfire 1.01: `monster.cpp`,
  `player.cpp`, `missiles.cpp`, `spells.cpp`, `spelldat.cpp`, `monstdat.cpp`, `itemdat.cpp`, `effects.cpp`. This is
  the reference: where DevilutionX differs, Devilution wins.
- DevilutionX (github.com/diasurgical/devilutionX): its `assets/txtdata` tables hold the same data as tab-separated
  files. DevilutionX changed a few things, for example the starting items and Diablo's own row. Devilution has the
  pack's values for both.

**What was compared:**
- The installed pack (`Mods/iblis-darkening`): its patches, data and manifest.
- `native/`.
- HANDOFF.md and PLAYTHROUGH.md for what has been seen in game.

**How:** the numbers are compared by `tools/audit_numbers.py DEVILUTIONX MOD`, which prints every difference. The
rules (formulas, behaviour) were read in Devilution's code and set against the pack and the engine. "Not compared"
means no one has looked yet, not that it is wrong.

## 1. Checked and as Diablo (2026-12-10)

| What | Result |
|---|---|
| Monster types (112) | Level, life (single player's half), armour, experience, to-hit and damage in Normal and Nightmare all as Diablo, the byte wraps included (Diablo's Nightmare to-hit 220 + 85 wraps to 49). Diablo himself is Hellfire's (level 45, 3333 life, halved), as the pack is built as Hellfire |
| Resistances | All 112 types and every unique monster, in all three difficulties: 75 % resistant, 100 % immune, Hell's own flags for types, the unique's own in every difficulty (as `PlaceUniqueMonst`) |
| Unique monsters' levels | As Diablo, its quirk included: a unique without its own level takes its type's level + 5 after the difficulty's step and gets the step again, so the Skeleton King is level 44 in Nightmare |
| Item bases (167) | Level, price, Strength and Dexterity, damage, armour and durability as Devilution's, by Diablo's item index (codes `d00` on) |
| Affixes | Every prefix and suffix at Diablo's level, Diablo's two "Fine" and two "Crimson" kept apart (`affix_keys.txt`) |
| Unique items | On 2026-12-10, 71 of Diablo's 90 in the pack at Diablo's level; all 111 of Diablo's and Hellfire's since 2026-12-15 (3.3). Lightforge is level 15, a Darkening change (DECISIONS.md: the cut items restored) |
| Experience | Diablo's table to level 50, exact |
| Characters' life, mana, experience rule | Diablo's (the 2026-12-07 audit, 3.4) |
| Drops | Diablo's `RndItem`, `SetupAllItems`, `GetItemPower`, `CheckUnique`, gold by level (native `darkening.drop`) |
| Levels | Devilution's own generators for the game's seed; Diablo's monsters by `GetLevelMTypes` and `PlaceUniques`; objects by `InitObjects` and the themes; floor items by `InitItems` |
| Sound (2026-12-10) | Diablo's sounds play (16-bit), monsters' sets, Diablo's music by place with no Diablo II ambience, the classes' lines and footsteps; speech (Pepin's greeting) heard |

## 2. Discrepancies found in this audit

### 2.1 Fifteen unique monsters miss their own to-hit or armour (fixed 2026-12-10)

Diablo's `PlaceUniqueMonst` gives a unique its own to-hit (`mUnqAttr & 4`) or armour (`& 8`), `mUnqVar1`, in every
difficulty. `tools/d1_monster_numbers.py` doesn't read `mUnqAttr`, so these keep their type's:

| Unique | Diablo | Pack |
|---|---|---|
| Bonehead Keenaxe | to-hit 100 | 25 |
| Blightstone the Weak | to-hit 70 | 90 |
| Gorestone | to-hit 70 | 50 |
| Bladeskin the Slasher, Rotcarnage | armour 45 | 10 |
| Madeye the Dead | armour 30 | 5 |
| Pulsecrawler | armour 45 | 25 |
| Bloodskin Darkbow | armour 55 | 35 |
| Shadowdrinker | armour 45 | 30 |
| Deathshade Fleshmaul | armour 65 | 40 |
| Baron Sludge | armour 75 | 60 |
| Blighthorn Steelmace | armour 45 | 50 |
| Goldblight of the Flame | armour 80 | 50 |
| Blackstorm, Bluehorn | armour 90 | 55, 50 |

Fixed 2026-12-10: `tools/d1_monster_numbers.py` sets them last, as `PlaceUniqueMonst` does (45 values);
`tools/audit_numbers.py` finds no unique monster differing.

### 2.2 The spells' mana and damage aren't Diablo's

The 2026-12-07 ruling put Diablo's numbers on the monsters, items and characters. The spells kept the design layer's
conversion:
- **Mana.** Diablo's since 2026-12-10 (Iblis-Engine 0312; tools/d1_spell_mana.py): each spell's sManaCost less
  sManaAdj a spell level past the first, at least sMinMana; Fire Bolt's fall halved in whole points (6, 6, 5, 5...);
  Healing and Heal Other 2 more a character level; Resurrect an eighth of its cost less a level; then the class's
  share (Sorcerer half, Rogue and Monk three quarters, Hellfire 1.01) before the floor. Before, every book spell cost
  about a third of Diablo's and rose with its level (Firebolt 2, Fireball 5, Apocalypse 17 at level 1).
  `tools/audit_numbers.py` now compares each spell's cost at spell levels 1 to 20 (0 differences). Not compared: a
  Sorcerer, Rogue or Monk in play (the class share was tried on the Warrior).
- **Damage.** Diablo's for most of the spells since 2026-12-10 (Iblis-Engine 0313's `skill.damage`;
  `SpellDamage` in native/src/darkening_spells.cpp, from devilution missiles.cpp): each hit's range from the caster's
  character level, Magic (Energy) and the spell level, for Firebolt, Fireball, Elemental, Immolation, Holy Bolt,
  Charged Bolt, Lightning, Chain Lightning (each bolt), Nova (each ball), Flash and Blood Star, and their scrolls.
  Since Iblis-Engine 0314 each missile or hit rolls Diablo's dice with Diablo's generator (`SpellRoll`), Nova and
  Flash once a cast for all their missiles, as Diablo does. Fire Wall, Ring of Fire and Lightning Wall too since
  2026-12-10: Diablo's damage a tick (20 a second) made Diablo II's a frame (25 a second); Fire Wall's and Ring of
  Fire's as Hellfire 1.01 has them, the dice lost to AddFirewall's missing parenthesis, character level x 8 / 64 a
  tick (the owner kept the bug, 2026-12-10). Their walls still last Diablo II's model's time. Inferno and Flame Wave
  since 2026-12-10 are Diablo's own, native casts (`InfernoCast`, `FlameWaveCast`) instead of Diablo II's channelled
  Inferno and standing Fire Wall: Inferno's three still flames on the squares ahead, burning 20, 25 and 30 ticks at
  Diablo's per-tick damage, each its own roll; Flame Wave's line of (spell level / 2 + 2) flames each side of the
  middle one, rolling on at Diablo's speed until a wall, each burning every monster on its square every tick
  (`FlameWaveFlame`, rolled within Diablo's range each frame where Diablo rolls once a flame). Not as Diablo: a flame
  laid in a wall ends there rather than stopping its side; Inferno's jet is laid at once, not flown. Still the
  converted rows: the runes (their own native code). Bone Spirit is Diablo's (a third of the monster's life, its native
  behaviour). Since 2026-12-10 Guardian and Apocalypse are Diablo's too (Iblis-Engine 0322 gives their missiles the
  caster's level): the Guardian stands (spell level + character level / 2) x 16 ticks, at most 480, at least 30, on
  the square next to the monster cast at, and fires Fire Bolt's bolts every 16 ticks, at monsters only, each with Fire
  Bolt's damage (MI_Firebolt; Diablo takes the caster's Fire Bolt level, here the Guardian's). Apocalypse rolls
  character level x 1d6 once a cast and bursts on the monsters within 8 squares one at a time in Diablo's order, each
  taking it whole, with no resistance (MIS_BOOM); Hellfire's clear-line check isn't made.

Healing, Stone Curse, Phasing, Teleport, Blood Boil and the runes are native code with Diablo's rules
(`native/src/darkening_spells.cpp`); their mana is Diablo's too since 2026-12-10. Decided (owner, 2026-12-10): Diablo's mana
and damage for 1.0's spells, as for the monsters.

### 2.3 Combat uses Diablo II's formulas

Decided by the owner on 2026-12-10: Diablo's rules for the four Diablo classes in Diablo's places, Diablo II's for
Diablo II's classes. Diablo's rules (Devilution), and where each stands:

| Rule | Diablo | The Darkening |
|---|---|---|
| A player's melee hit | 50 + Dexterity / 2 + level - the monster's armour + the items' to-hit, + 20 for the Warrior, held to 5 to 95 % (`PlrHitMonst`) | Diablo's for the four Diablo classes since 2026-12-10 (Iblis-Engine 0316; `HitChance` in native/src/darkening_spells.cpp), arrows too (`MonsterMHit`); Diablo II's for Diablo II's classes |
| A monster's hit | 30 + its to-hit + 2 x (its level - the player's) - the player's armour - Dexterity / 5, at least 15 % (20, 25, 30 % on levels 14 to 16) (`M_TryH2HHit`) | Diablo's on the four Diablo classes since 2026-12-10, arrows too (`PlayerMHit`, at least 10 %); Diablo II's on Diablo II's classes. A monster's spell missiles don't roll (Diablo II's) |
| Blocking | Only standing or attacking, with a shield: Dexterity + the class's bonus (Warrior 30, Rogue 20, Sorcerer 10, Monk 25) + 2 x (the player's level - the monster's) | Diablo's for the four Diablo classes since 2026-12-10 (Iblis-Engine 0317, `BlockChance`), the Monk also with a staff, one one-handed weapon alone or bare hands; Diablo's monsters don't block them; Diablo II's for Diablo II's classes |
| The Warrior's double damage | His level in % of hits deal double (the Barbarian too in Hellfire) | Diablo's for the Warrior's melee blows since 2026-12-10 (Iblis-Engine 0318, `BlowDamage` in native/src/darkening_spells.cpp, drawn with Diablo's generator from the blow's own number), on top of Diablo's base damage (below) |
| Weapon kinds | Swords half damage against undead and +50 % against animals; maces the reverse (Hellfire: a mace's undead bonus and a sword's animal bonus are each "else") | Diablo's for the four Diablo classes' melee blows since 2026-12-10 (Iblis-Engine 0318, `BlowDamage`): a sword or dagger in either hand, a mace or club taking precedence, by the monster's Diablo kind (devilution's monsterdata, uniques by their base); Diablo II's +50 % for blunt weapons (staves too) against undead dropped for them; Diablo II's for Diablo II's classes |
| A melee blow's base damage | The weapons' damage rolled, + the items' percent of it, + their flat damage, + the class's bonus: level x Strength / 100 (Warrior, Sorcerer), level x (Strength + Dexterity) / 200 (Rogue), / 150 (Monk with a staff or bare hands; / 300 with another weapon); no weapon 1 (to 3 with a shield; the Monk level / 2 to level) (`CalcPlrItemVals`, `PlrHitMonst`) | Diablo's for the four Diablo classes since 2026-12-11 (owner: pure Diablo gameplay; Iblis-Engine 0323, `BlowDamage` phase 2), in place of Diablo II's roll, Strength and enhanced-damage bonuses and critical strikes; the items' flat damage is Diablo II's min and max stats, taken as the middle of the two. Arrows too since 2026-12-11 (Iblis-Engine 0324, `MonsterMHit`): the same, with the class bonus whole for the Rogue and half for the others, no Warrior double damage, no weapon kinds. Diablo II's for Diablo II's classes |
| Bows | Shoot with no arrows; none to buy (`PlrDoRangeAttack`) | The same for the four Diablo classes since 2026-12-11 (Iblis-Engine 0324, `"bowsNeedNoArrows"`): before, their bows could not shoot at all (no quiver) and the bases' damage was in the one-hand columns, which Diablo II's two-handed bows don't read ("Two-Hand Damage: 0 to 1"). The arrow is Diablo II's missile and art, not yet Diablo's. Diablo II's classes still need arrows |
| Items' to-hit | A chance in %, added to the formula | Diablo's percent since 2026-12-10 (att%, tools/d1_tohit.py): a chance for the Diablo classes; for Diablo II's classes a percent more attack rating |
| Hit recovery (monsters) | A monster is hit back when the damage is at least its level + 3 (the Hidden, Stalker, Unseen and Illusion Weaver always) (`M_StartHit`) | Diablo's when a Diablo class hits it since 2026-12-10 (Iblis-Engine 0319, `HitRecovery` in native/src/darkening_spells.cpp), by its Diablo II level (champions and uniques have Diablo II's extra levels); Diablo II's (a share of its life) when a Diablo II class does. Diablo II's exceptions stay: frozen, poison alone, a monster with no hit animation |
| Hit recovery (players) | When the damage is at least the player's level (`StartPlrHit`) | Diablo's for the four Diablo classes since 2026-12-10 (Iblis-Engine 0319); Diablo II's for Diablo II's classes |

### 2.4 Monster abilities and AI

- **Black Death:** takes one point of the player's maximum life for good with every hit (`MT_YZOMBIE`,
  `M_TryH2HHit`). Built 2026-12-10: Iblis-Engine 0311's monstats column `HitMaxLifeDrain`, 1 on Black Death's row
  (tools/d1_monster_numbers.py). Seen working in a test on other monsters' rows; Black Death itself not yet met in
  play.
- **Packs:** since 2026-12-10 the level Diablo's routines think in is made again as the populate made it, monsters
  and all (`LoadAiLevel`), and each unit takes the slot of the monster it was placed as (`AiSlot`, the nearest of its
  kind within 4 squares), with that monster's pack (leader, packsize) and its square in `dMonster`, where the routines
  look for the others; a monster's square is the one it had when it last thought. A death (the engine's quest event
  KILL) clears its slot, its pack loses it (`M_UpdateLeader`) and the Fallen near it flee (`M_FallenFear`, Diablo's
  bug included: the direction is taken from another monster of the table); `GroupUnity` runs as each monster thinks.
  Seen in a test: a Fallen One retreating 7 steps after a death beside it (test-only). Not seen yet: the Fallen's
  rally, a unique's pack keeping together, the gargoyles' leaders waking them. The goat clans have no pack rule in
  Diablo (MAI_Round): their circling is their own.
- **Waking and hunting** (owner, 2026-12-14: "enemies are not very aggressive compared to diablo 1"; compared with
  devilution's ProcessMonsters, M_StartStand and MAI_Zombie):
  - What the player sees is marked as Diablo marks it (DoVision from his square, radius 10, `BFLAG_VISIBLE`), made
    again when he moves. Before, no square was ever visible: the zombies (MAI_Zombie) never walked, and the talking
    uniques (MAI_Garbud, MAI_Zhar, MAI_SnotSpil, MAI_Lachdanan, MAI_Lazurus, MAI_Lazhelp, MAI_Warlord) never saw him.
  - A monster wakes (`_msquelch` 255) only on a square the player sees, as ProcessMonsters, where before any target
    the engine gave woke it (Diablo II's 35 sub-tiles, about 17 squares). Out of sight `_msquelch` falls by one a
    tick (50 ms), timed between thinks.
  - Awake, a monster hunts the player while `_msquelch` lasts, toward his real square, seen or not, as Diablo's M_Enemy
    (2026-12-15, owner: "fix 3"; Iblis-Engine 0383 gives the nearest player on the level). Different: M_Enemy also
    prefers a player in the monster's own room and counts golems; the engine gives the nearest player. Before, it
    headed for the square it last saw him on, and before that it stopped.
  - Each think ends as M_StartStand ends a mode: `_mVar1` keeps the mode just done. MAI_SkelSd, MAI_Scav and the rest
    attack straight after a delay (`_mVar1 == MM_DELAY`); without it a skeleton beside the player chose a delay four
    times in five.
  - A standing monster thinks again next frame (40 ms; Diablo's AI runs each 50 ms tick), not 5 frames later: many
    of Diablo's AIs act on a chance each tick.
  - Seen 2026-12-14 in Cathedral 1, standing 45 seconds: monster thinks within 3 squares of the player, 81 with 15
    attacks and 62 delays before; 318 with 100 attacks and 115 delays after (test-only log, removed).
- **The Hidden, the mages and the fire demons fade** (owner, 2026-12-17: "hidden demons are not using their ai"):
  - MAI_Sneak stands still on a square without light, and the Cathedral made again for the AI had none lit: they never did
    a thing there. The player's light (11 squares) is now marked; torches' isn't, so one by a torch far from him waits.
  - A fade was a moment's standing and never ended: once seen and then out of reach, they stood fading for good. Now the
    special animation plays (backwards for a fade out, `tools/monster_fades.py`), and they are unseen and not under the
    cursor while hidden (Iblis-Engine 0429).
  - A hit since the last think is told to the routine (MM_GOTHIT): MAI_Sneak retreats after it.
  - `_mVar2` counts the ticks stood, as M_DoStand does; it never did, so the bats, the skeleton archers, the fat demons, the
    goat clans and others never set out walking by "stood longer than 20".
  - Not done: an Illusion Weaver can't be hit while it retreats in Diablo; here it can. Infravision doesn't show the hidden.
- **A monster's attack** is Diablo II's hit, once Diablo's routine starts it (2.3).
- **Monsters' fire, lightning and magic damage** did nothing until 2026-12-15: every Darkening monster row is
  NoRatio, and 1.14d drops a NoRatio monster's elemental damage (it lands in a field nobody reads). Fixed in
  Iblis-Engine 0391: a Lava Lord's magma ball hit a Warrior for 0 before, and for 12, 14 and 23 fire after, his fire
  resistance applied. The other rows with an element (the mages, the Storm demons, the Succubi and the rest) take the
  same path; not each checked.

### 2.5 Smaller

- **Crypt 1 and 4's decoration** (2026-12-16): `drlg_l1_crypt_rndset` tested the wrong flags, so decorations could land on the
  Cornerstone's and Na-Krul's rooms, and every random number after differed. Now as Hellfire 1.01 (read in hellfire.exe;
  native/CHANGES.md). Every seed's Crypt 1 and 4 changes, existing characters' too; Crypt 2 and 3 don't. DevilutionX
  differs from Hellfire here.
- **The Warrior's death sound:** Diablo plays `Sfx\Misc\Dead.wav` (`PS_DEAD`; Devilution marks it a bug); the pack
  played warior71.wav. Since 2026-12-10 it plays Dead.wav (rules/sounds.json `override`).
- **Footsteps:** Diablo 1.09's Walk1.wav as a player walks; Hellfire plays none. The pack follows Diablo (best
  judgement, 2026-12-10); the owner may prefer Hellfire's.
- **Monster hit sounds:** set up as Diablo's, but not heard in a test yet (every monster died in one blow).

## 3. Already known and still open

From HANDOFF.md and PLAYTHROUGH.md, checked against the code on 2026-12-10.

### 3.1 Quests (D8)

- **Built:**
  - the Butcher, whole;
  - Lazarus: the staff to Cain, the lair, his kill;
  - Diablo: level 15's way down, the skull levers, the ending;
  - the Magic Rock (2026-12-11): the rock on dungeon level 5's stand (SpawnRock), Griswold asking for it once level 4
    has been seen (TEXT_INFRA5, the quest in the log), taking it in a later talk and leaving the Empyrean Band
    (TEXT_INFRA7), the pickup making the quest active with the player's line once he has been asked.
  - the Anvil of Fury (2026-12-11): the anvil on dungeon level 10's set piece (SpawnQuestItem at 2 * setpc + 27),
    Griswold asking for it once level 9 has been seen and the rock's quest asked or done (TEXT_ANVIL5), taking it in a
    later talk and leaving Griswold's Edge (TEXT_ANVIL7), the pickup as the rock's (PS_WARR89).
  - the Halls of the Blind (2026-12-11): the Book of the Blind on dungeon level 7 opens the halls (OperateBookLever's
    ObjChangeMap), makes the quest active and in the log with the class's TEXT_BLINDING, scrolled at each read, and
    leaves the Optic Amulet in the halls (at the read, since 2026-12-13: Iblis-Engine 0342 keeps a drop out of play
    until its room fills); picking it up ends the quest. In a later game the halls are open as the player comes into the level (2026-12-15).
    Difference: the halls' lighting (DRLG_MRectTrans) isn't changed.
  - Valor (2026-12-11): the Book of Blood on dungeon level 5 makes the quest active and in the log with the class's
    TEXT_BLOODY and leaves the three blood stones; the pedestal takes one each use, its parts opening (OperatePedistal's
    ObjChangeMap), and with the third Arkaine's Valor lies in the opened room; picking it up ends the quest (PS_WARR91).
    The stones and the armour are made when Diablo makes them (Iblis-Engine 0342, as the Optic Amulet). Differences:
    the stones aren't shown on the pedestal and Blood2.DUN's objects aren't added; the laid stones are kept per
    character, so a later game's pedestal opens again at the first use.
  - the Chamber of Bone (2026-12-11): level 6's Mythical Book opens the way (OperateSChambBk's ObjChangeMapResync),
    makes the quest active and in the log with the class's TEXT_BONER; the stairs at the quest's square lead to the
    set level SL_BONECHAMB ("Darkening - Chamber of Bone", Bonecha2 then Bonecha1 on the Catacombs' tiles, L2_2.pal,
    its skeletons and its two levers), its way back at 70,39; the Ancient Tome there gives Guardian a level ("Arcane
    knowledge gained!") once a character and ends the quest. Differences: the Guardian the tome casts and its frame
    aren't done. In a later game the way is open as the player comes into level 6 (2026-12-15).
  - the Poisoned Water Supply (2026-12-11): Pepin tells of it once level 1 or 5 has been seen (Hellfire's rule;
    TEXT_POISON3, the quest active and in the log); level 2's PWATERIN stairs ("To A Dark Passage") lead to the set level
    SL_POISONWATER ("Darkening - Poisoned Water Supply", Foulwatr.DUN on the Caves' tiles, L3pfoul.pal), its way back
    at 30,83; coming in makes the quest active, and once every monster Diablo placed there is dead it is done
    (IS_QUESTDN); Pepin then gives the Ring of Truth (TEXT_POISON5). Differences: the water doesn't turn clean
    (L3pwater.pal's fade) and the town's well isn't changed (T_FillTile); the monsters are counted by the kills in the
    level, so one more brought there counts as one of them.
  - King Leoric (2026-12-11): Ogden tells of him once level 2 or 4 has been seen (TEXT_KING2, the quest in the log);
    level 3's SKngDO stairs ("To King Leoric's Tomb") lead to the set level SL_SKELKING ("Darkening - King Leoric's
    Tomb", SklKng1 then SklKng2 on the Cathedral's tiles, L1_2.pal, King Leoric at 35,47, the levers' ranges), its way
    back at 82,42; coming in makes the quest active, with Leoric's USFX_SKING1 while it is; his death ends it (the
    player's PS_WARR82); Ogden's next talk is TEXT_KING4. Not checked here: Leoric's own AI (his skeletons).
  - Every quest is in every game (the owner, 2026-12-02): `InitQuests` no longer leaves out single player's random
    quests (native/CHANGES.md).
  - Gharbad the Weak (2026-12-11): the monsters that talk first have a "(talking)" row of their own (monstats: npc,
    interact, not killable; tools/monster_pack.py; their five rows pass D2's 64 NPC records, so they need Iblis-Engine
    0334's 128), placed while Diablo has them MGOAL_INQUIRING; a click on one is his
    M_DoTalk: TEXT_GARBUD1 to 4 in turn, one a talk, each putting the quest in the log (GARBUD1 makes it active),
    GARBUD2 leaving his gift beside him (his own drop, once a character), and after GARBUD4 his row is swapped for the
    fighting one where he stands. His death ends the quest (the player's PS_WARR61). Snotspill has his row but not yet
    his talk. Not checked here: a real click on Gharbad on dungeon level 4 (the
    talk was checked through a stand-in, and a click on a "(talking)" dummy in town).
  - Zhar the Mad (2026-12-12): he waits to talk in his library on dungeon level 8; TEXT_ZHAR1 makes his quest active and
    in the log and leaves a book of dungeon level 8 beside him (CreateTypeItem, once a character), TEXT_ZHAR2 at the next
    talk, then he fights; his death ends the quest (PS_WARR62). Differences: taking a book from his library's bookcase
    doesn't yet make him speak TEXT_ZHAR2 and attack (OperateBookCase); he moves on to TEXT_ZHAR2 at the next click, where
    Diablo waits for the player to look away first (MAI_Zhar).
  - The Warlord of Blood (2026-12-12): the Steel Tome on dungeon level 13 makes the quest active and in the log with the
    class's TEXT_BLOODWAR and opens his hall (OperateBookLever's ObjChangeMap); he waits in it to talk, says TEXT_WARLRD9
    (var1 2) and fights; his death ends the quest (PS_WARR94). Difference: Diablo's MAI_Warlord speaks as soon as he is
    seen; here at the player's first click on him. In a later game the hall is open as he comes into level 13 (2026-12-15).
  - Lachdanan (2026-12-12): he waits to talk on dungeon level 14; TEXT_VEIL9 makes his quest active and in the log, then
    TEXT_VEIL10 while the player has no elixir. Coming into dungeon level 15 with the quest active lays the Golden Elixir
    in a free 5 x 5 place (ResyncQuests' SpawnQuestItem; the pickup is the player's PS_WARR88). Carrying it, the player's
    next talk gives it to him (TalktoMonster), TEXT_VEIL11, the Veil of Steel beside him (once a character), the quest
    done, and he dies with no killer, his treasure dropped (MAI_Lachdanan's M_StartKill(i, -1), Iblis-Engine 0335's
    QuestMonsterKill). The elixir's place is Diablo's own draw (since 2026-12-13: the level as LoadGameLevel leaves it,
    first visit or later, then SpawnQuestItem's squares; DarkeningQuestItemSpotDiablo), made on arrival (kept until its
    room fills, Iblis-Engine 0342). Differences: it is made once a game while he has none (Diablo's lies in the saved
    level); the player's own square isn't counted in the draw; in a later game, with the quest done, a click on him lays him to rest again with no text and
    nothing dropped (Diablo keeps him dead).
  - Written 2026-12-13, **not yet run in a game** (the owner, 2026-12-13: build the rest of the mod first, then test it
    all; each is checked against devilution in its code's comments, native/src/darkening_quests.cpp):
    - the Farmer's Orchard: Lester's talk (Hellfire's TOWN_FARMER, by the deepest level seen), the Rune Bomb beside him,
      the bomb dropped at the Hive's mound used up (Iblis-Engine 0337's QuestItemRemove) and the Hive opened (its town
      squares and exit 4, closed until then), the Auric Amulet after. The bomb counts by the square clicked, as
      Hellfire's cursor square (Iblis-Engine 0339). Since 2026-12-13 four explosions are made on the Hive's
      squares (MIS_HIVEEXP as the pack's row d1_hive_exp, allowed in town; Iblis-Engine 0346) with LS_NESTXPLD once.
      Seen in game 2026-12-13: the bomb is used up, the Hive's way opens, the server makes the four and the client
      receives and creates them, but none is drawn (open: Diablo II's client side of a server-sent still missile).
    - the Defiler and Grave Matters: his quest in the log on the first visit to Hive 1 (Hellfire's sighting sounds there
      and on Hive 3, DEFILER1 and DEFILER3, never shipped and stay silent; until 2026-12-13 text 286 and 288 were shown
      there instead, which Hellfire doesn't), his sighting line, the Cathedral Map from his death; Gillian's TEXT_GRAVE8 while it is carried; the map dropped at the Crypt's
      entrance used up and the Crypt opened (also once level 21 has been seen; closed until then), by the square clicked.
      IS_SARC plays unplaced, as Hellfire's PlaySFX (to the player who dropped the map; Hellfire to every player in
      town). Since 2026-12-13 the map used shows MapZtown.CEL over the view until a click or key
      (doom_init; Iblis-Engine 0347, manifest "uiArt" "pictureDoom").
    - Ogden's Sign: Ogden's TEXT_BANNER2 once level 3 is seen and the Harlequin Crest for the sign (Hellfire's rule: the
      sign taken whether or not he has asked); Snotspill's talk (TEXT_BANNER10, 11, 12), his half of the piece opening,
      the whole of it once he has the sign, then he fights; the sign chest shut (the player's line 24) until he has
      spoken; level 4's pieces follow the quest on each entry (DarkeningQuestMapChange); since 2026-12-13 the doors
      and lights ObjChangeMap adds as each stage opens (AddL1Objs; Iblis-Engine 0348's QuestObjectAdd), once a game for
      the stages reached. Differences: the opened part's see-through region (ObjL1Special, DRLG_MRectTrans) isn't set;
      Diablo's second, unseen door on squares that already had one isn't added.
    - the Black Mushroom: the Fungal Tome laid on level 9 on arrival, on Diablo's own square (as the Golden Elixir), Adria's five texts, the mushroom
      patch (shut, the player's line 13, until she has the tome), the Brain in place of the next roll of a monster that
      isn't unique (Iblis-Engine 0338 names the killer), Pepin's Spectral Elixir, the quest log's text and the
      townsfolk's lines following the quest, and the Spectral Elixir (+3 to every attribute, usable once Adria has
      seen it; Iblis-Engine 0341; it did nothing before). Differences: the patch is in every game's level 9; Hellfire's
      usable flag lasts into a later game, here it is the character's quest.
    - Na-Krul: the story books read (their text each read; Diablo's lore books too, unread until now), the Crypt's
      putting the quest in the log; level 24's three tomes in order, or the lever, opening his door (and on later
      visits); his death's great sword, war staff, long war bow and Apocalypse book; the torn notes on levels 21 to 23
      making the Reconstructed Note (text 322); his sighting line; the tomes weaken him (armour less 50, half his
      life, no resistances; Iblis-Engine 0340) with his death cry; the books shown open once read.
    - Diablo's first-visit lines (PlayDungMsgs, 2026-12-13): the player's line 40 ticks after first coming into levels
      1, 5, 9 and 13 (97, 96, 98, 99; the Warrior's files Wario96b, Wario97, Wario98), Lvl16int on level 16 only when
      level 15 is unseen (Diablo's own bug kept), line 92 30 ticks after Crypt 1. Diablo's delays (sfxdelay) on the quest
      pickup and kill lines too (10, 20 or 30 ticks, as devilution's inv.cpp and quests.cpp), through Iblis-Engine 0344's
      QuestSoundLater; until then they played at once. Differences: Diablo plays one held line at a time (a later one
      replaces it); here each is held and plays.
    - the Cornerstone of the World: an item put on it (the stone clicked) shows text 296 and ends the quest; since
      2026-12-13 the item is kept for every character's later games and laid on the stone the first time a game comes
      into Crypt 1 (Hellfire's registry; Iblis-Engine 0345). Differences: kept when it changes, not when the game is
      saved; an item already lying on the stone's square isn't taken away first.
- **Old Tristram's people by the quests** (2026-12-13, Iblis-Engine 0343's QuestMonsterRemove): as the player comes into
  town or joins the game, the Wounded Townsman is left out once the Butcher's quest is done and Lester once he has given
  the Auric Amulet, as InitTowners does when town loads. Before, both stayed. For the game: with several players, the
  first one's quests decide.
- **SpawnLoot's own drops** (2026-12-13, `Drop` in native/src/darkening_native.cpp): Gharbad drops a good mace in place
  of his roll, the Hork Demon a magic or unique amulet of level 13 (CreateAmulet), Hork spawn nothing, and the Defiler
  and Na-Krul nothing but their quest items. Before, each dropped an ordinary roll.
- **Not in play, as Hellfire's default:** the Jersey's Jersey (the Complete Nut, UseCowFarmer) and the Little Girl
  (Celia, UseTheoQuest) are switched off in Hellfire unless their settings are given, and the Wandering Trader has no
  code in Hellfire 1.01. Not built.
- **Set levels:** all four of Diablo's quests' set levels are places (Lazarus's lair 2026-12-09; the Chamber of Bone, the
  Poisoned Water Supply and King Leoric's Tomb 2026-12-11); SL_MAZE, which no quest uses, is not.
- **Differences in what is built:**
  - The lair's portal back stands from the start, the player arrives on it, and it is named "Hell Level 3" (Diablo:
    "level 15").
  - Level 15's pentagram opens at once, not when the player next comes in.
  - Diablo's slow death fall isn't done.
  - Only the monsters in rooms in play die with Diablo, and the player isn't invulnerable meanwhile.
  - Diablo's first-talk quest messages aren't shown.

### 3.2 Objects

- **Fountains** (2026-12-15): Diablo's four, as OperateFountains (DECISIONS.md). Not seen in a game: none came up in the
  levels searched (Cathedral 1 to Caves 13 of one character, and four levels of two others), as fountains are theme
  rooms; a fountain is logged with -modlog where a level has one.
- **Shrines:** 23 of Diablo's 26 are done; since 2026-12-11 Secluded (the level's whole map, drawn by darkening.dll's
  automap; a player of another process in the game wouldn't see it) and Eldritch (the inventory's and belt's healing
  and mana potions made again as Rejuvenation, the full ones as Full Rejuvenation, where they lie: Iblis-Engine 0332's
  `UserItemSetBase`). Hellfire's Shimmering (full mana), Solar (a stat by the hour, of the server's clock), Town (a
  town portal: the Town Portal spell cast for the player) and Murphy's (1 in 3 for each worn item in Diablo II's order,
  the first with durability loses half; else a third of the gold) since 2026-12-11, and the other four the same day
  (Iblis-Engine 0333's `UserExperience`): Oily (+2 to the class's stat, then a fire wall on the player at his level;
  for Diablo's four classes; Diablo II's classes no longer use shrines at all, below), Glowing (above 5000 experience Magic +5 and a twentieth
  lost; below, Magic + experience / 1000 and all of it lost, as Hellfire has it), Mendicant (half the gold to
  experience) and Sparkling (1000 x the dungeon level in experience, then a Flash from the shrine). The shrines'
  missiles come from an unseen trap monster at the shrine (Iblis-Engine 0330) and hurt players only, as Diablo's. A shrine's message ("You
  feel more agile...") shows over the player's head since 2026-12-11 (Iblis-Engine 0329's `UserMessage`, `ShrineMessage`
  in native/src/darkening_native.cpp); Diablo shows it in the middle of the screen.
- **Shrines are Diablo's only** (2026-12-18, the owner): a shrine, goat shrine or cauldron does nothing for a Diablo
  II class (the click is refused before the use; the shrine stays for a Diablo class), and no Diablo II shrine is
  drawn above them any more. Their objects.txt rows had copied Diablo II's act 1 shrine (SubClass 1, InitFn 1,
  PopulateFn 2), so Diablo II's InitShrine picked a Diablo II shrine for each and floated its overlay above it; the rows
  now set all three to 0 (rules/objects.json "set"). Checked under Wine on Cathedral 1 with a test-placed shrine:
  no overlay above the wall shrine, the goat shrine or the cauldron; the Barbarian's use refused; the Warrior's run as
  Diablo's.
- **Goat shrines and cauldrons** (2026-12-18): as OperateGoatShrine and OperateCauldron, a valid shrine drawn from
  the object's seed (FindValidShrine, never Thaumaturgic), then that shrine's effect, with their own sounds
  (gshrine, caldron). Before, neither had a use. Checked under Wine with each test-placed in Cathedral 1: shrine 23
  drawn and used, the goat shrine's sound row played.
- **Every shrine single player can meet is done** (found 2026-12-13): the two not written, Spooky and Tainted, are
  multiplayer shrines (shrineavail 2), which Diablo's AddShrine never places with gbMaxPlayers 1, as darkening.monsters
  makes the levels.
- **Shrine differences:**
  - Enchanted can't take a spell to 0.
  - Hidden picks among worn items rather than Diablo's body places.
  - Weird's damage is a bonus.
- **Traps** (2026-12-11, `FireTrap` and `SetOffTraps` in native/src/darkening_native.cpp, Iblis-Engine 0330's
  `ObjectTrap`): a trapped chest fires its _oVar4 missile at the player who opens it (an arrow, a fire arrow, a Nova;
  Hellfire's Ring of Fire), and a wall trap fires its _oVar3 (an arrow, a Fire Bolt, lightning) once the door, lever,
  chest, sarcophagus or skull switch it watches is opened or used, with Diablo's IS_TRAP sound. The missiles are the
  Darkening's spells (Firebolt, Lightning, Nova, Ring of Fire), whose damage for a trap is Diablo's from the dungeon level
  (`SpellDamage`), and two skills of their own, Trap Arrow (the level to twice it) and Trap Fire Arrow (random(10) + 1 +
  the level to random(10) + 1 + twice it, as a blow and again as fire; `mod/excel/skills.txt`, kind "trap"). Differences:
  - a wall trap's missile starts one square out of the wall, toward what it watches, and every trap aims at the player
    who set it off (Diablo: at a player beside the trigger, else the trigger);
  - the traps' missiles hurt players only (Diablo's hurt monsters in their way too), and always hit (no armour roll);
  - Hellfire's potion and mana thieves (a trapped chest's _oVar4 4 and 5; since 2026-12-11, AddStealPotions and
    AddManaTrap) take from the player who opened the chest; Diablo, from a player within two squares of it, and it goes
    through its belt's slots in order where here the belt's potions go in Diablo II's;
  - Trap Disarm knows Diablo's traps since 2026-12-14 (Iblis-Engine 0354: the cast's game seed and level origin;
    `DarkeningTryDisarm`, from Diablo's TryDisarm): cast at a trapped object, rnd(100) <= 2 x Dexterity - 5 x the
    dungeon level spends the wall traps watching it and clears its flag. Hellfire's TryDisarm doesn't clear a trapped
    chest's own flag (Diablo's 1.07 and later do), so in darkening.dll a disarmed trapped chest still fires, as in
    Hellfire. The roll is the caster's (Diablo: random_(154, 100)). Diablo II's own objects keep Diablo II's trap.
  - The Rogue's sight of traps since 2026-12-14 (Iblis-Engine 0355's `object.label`; `ObjectLabel` in
    native/src/darkening_native.cpp): for the Rogue (code drg) a trapped Diablo object is "Trapped <name>" in red on
    its label and in the info box, as GetObjectStr; the trapped squares are kept per game and level as the objects
    are placed, fire (a wall trap's firing clears the object it watched, as OperateTrap) and are disarmed. A player
    on another machine in a multiplayer game would see the traps as placed (the trapped squares are kept where the
    game is).
- **The exploding barrel** (2026-12-11, Iblis-Engine 0331's `ObjectBurst`): fire, 8 to 16 to each player and 1 to 4 to
  each monster within 3 sub-tiles (BreakBarrel's squares around it), and the exploding barrels there break too. Diablo
  rolls each hit (PlayerMHit, MonsterTrapHit); here every one lands.
- **Hellfire's Crypt and Hive art** (2026-12-11): their objects are drawn with Hellfire's own art, as InitObjectGFX
  loads ObjCryptLoadList and ObjHiveLoadList: the Crypt's doors, levers, sarcophagi, candles, books and urns, the Hive's
  pods (rows "<row>_crypt" and "<row>_hive", tools/object_pack.py, in the level's palette; picked by the dungeon level,
  `ObjectRowAt`). A crypt's door opens and closes by Diablo's OperateL1LDoor and OperateL1RDoor, whose crypt pieces
  (206 and the rest) are Hellfire's.
- **Not checked yet:** a crypt door used in a game, and a door closed again.
- **The floor braziers' flames** float about two squares above the bowl.

### 3.3 Items

- **Unique items:** all 111 of devilution's (Diablo's and Hellfire's) are in the pack since 2026-12-15 (`tools/engine_pack.py`):
  the last nine by Iblis-Engine 0387 to 0390: the Rift Bow (arrows at random speeds, `item_d1rndarrowvel`) and Gnat Sting
  (three arrows a shot, `item_d1multishot`, the others a square and two to either side, as DevilutionX); Gotterdamerung
  and Armor of Gloom (fire, lightning and magic resistance 0, `item_d1allreszero`); the Grandfather and Shirotachi (held
  in one hand beside a shield, two-handed damage kept, `item_d1onehand`); Gladiator's Ring (40 % of base life moved to
  mana), Acolyte's Amulet (50 % of base mana to life) and the Heirloom Constricting Ring's signature (20 % of base life
  to mana), by stat op 14 (0390). Different: the transfers follow the wearer's base life and mana as it is now, where
  Hellfire works the numbers out once, from the base of the character who found the item, when the item is made. Not
  checked in the game: the rings' and amulet's text on the item. Also in since 2026-12-15: Rod of Onan and the Withered
  Staff (Golem's charges, the spell packed), and Bone Chain Armor, Demon Plate Armor and Star of Purity (Hellfire's
  armour against undead and demons: `item_d1acundead` and `item_d1acdemon`, a demon's melee blow rolled against 40
  more armour and an undead's against 20, darkening_spells.cpp HitChance with Iblis-Engine 0384). In since 2026-12-11 (`tools/engine_pack.py`): the ones with "+n to all spell
  levels" (Aguinara's Hatchet, Dreamflange, Mindcry, Thinking Cap, Naj's Light Plate: the Darkening's spell-levels
  property, Iblis-Engine 0321) or "-n" (Bloodslayer, Crackrust, Bovine Plate: `item_classlessskillsdown`, 0328), and
  the ones with charges of a packed spell (Gleamsong, Thundercall, the Protector, Naj's Puzzler, Mindcry), named in
  uniqueitems.txt by the skill, which Diablo II's linker resolves. The Empyrean Band is in since 2026-12-10 (half
  missile damage, below). In since 2026-12-14 with Jester's and "of devastation" (below): the restored cut items The
  Jester's Rod, Devastator, Ruinbringer, Starfall and Calamity, and with "of decay" Grave Cudgel, Bonerot, Spinecutter
  and Marrowmaul.
- **Affixes:** all of Diablo's are in the pack since 2026-12-10. Angel's and Arch-Angel's give the Darkening's
  `item_classlessskills` (Iblis-Engine 0321): one or two levels more to every Diablo spell, which no class owns.
  "Of thieves" (and the Empyrean Band) give `item_halfmissiledamage` (0321): half of every missile's damage, as
  Hellfire has it (Diablo 1.09 halves only a trap's; Hellfire 1.01 dropped that check, so every missile: best
  judgement, 2026-12-10, as the pack follows Hellfire). Plentiful and Bountiful are (no power of their own: the staff's charges are doubled
  or tripled when it is made, `Drop` and Diablo's own store code, as `SaveItemPower` does), and "of corruption" is
  Diablo II's -100 % maximum mana (Diablo: no mana at all). Jester's and "of devastation" are in since 2026-12-14:
  the Darkening's `item_d1jesters` and `item_d1devastation`, which its blow reads (Iblis-Engine 0359's
  `HitAttackerStat`, `BlowDamage` in native/src/darkening_spells.cpp) as Hellfire's `PlrHitMonst` does: triple damage
  at 5 %, and the damage times a roll of 0 to 600 %. Only a Diablo class's melee blow, as in Hellfire (its arrows don't
  read them). "Of peril" is in since 2026-12-14 (`item_d1peril`): the blow does double damage, and the player takes
  its base damage (the weapon's roll with the items' percent and flat damage, before the class's bonus), less his damage
  reduced (Diablo's `_pIGetHit`), down to 1 life, through Iblis-Engine 0360. Doppelganger's is in since 2026-12-14
  (`item_d1doppelganger`): at 10 % a blow on a plain monster (not a unique, not Diablo) makes a copy of it beside it
  (Iblis-Engine 0361; Diablo puts it on the first free square of the eight, Diablo II on the nearest free place).
  "Of decay" is in since 2026-12-14 (`item_d1decay`): after each blow the weapon in hand loses 5 from its enhanced
  damage, kept in the save, and crumbles at -100 % (Iblis-Engine 0362, Hellfire's `WeaponDur`). Every one of Diablo's
  affixes has its power now.
  - Seen while checking decay (2026-12-14), not fixed: a Diablo class's blow takes a weapon's enhanced damage as flat
    damage. Diablo II folds a weapon's own percent into the weapon's damage, so `BlowDamage` phase 2 gets it in
    `nDamageMin`/`nDamageMax` (the middle of what they add) with `nDamagePercent` 0, where Diablo multiplies the
    weapon's roll by it (`dam += dam * _pIBonusDam / 100`). The average is close (Grave Cudgel: 5-29 +150 % is
    5-29 + 25 against Diablo's 12-72 spread), the spread is not.
- **Diablo II extras on Diablo's bases** (seen 2026-12-09):
  - every staff got a Diablo II staff skill (gone 2026-12-11 for the drop's and the stores' items, Iblis-Engine 0326);
  - staves and maces get +50 % against undead (for Diablo II's classes; the Diablo classes get Diablo's weapon kinds
    since 2026-12-10, so the Diablo I sword and mace automagic rows, which waited on the engine, are gone);
  - dropped items could be ethereal or socketed (gone 2026-12-11, Iblis-Engine 0326; bought ones since 0187).
- **Staves:**
  - fixed 2026-12-14 (Iblis-Engine 0357): a staff with a spell needs that spell's Magic (Diablo's `_iMinMag`, set by
    `GetStaffSpell` to `sMinInt`; `StaffRequirement` in native/src/darkening_spells.cpp), shown as "Required Magic"
    and enforced as Diablo's `_iStatFlag`: below it the staff can't be wielded and gives nothing. For every class, as
    the requirement is the item's. Diablo re-checks at once when Magic changes; Diablo II re-checks the equipped
    items on joining, equipping and levelling, as for Strength;
  - fixed 2026-12-14: a staff the player sells or has serviced is priced as Diablo's `GetStaffSpell` priced it, the charges
    it rolled times the spell's staff cost / 5, before Plentiful or Bountiful doubled or tripled them (`MakeItem`;
    before, the doubled charges were priced). A Plentiful Staff of Holy Bolt of 154 charges: value 800 and 3600
    identified, as Diablo's numbers give (was 1570 and 5140);
  - fixed 2026-12-14: a dropped staff with a spell but no prefix is normal quality, white as Diablo shows it
    (`GetStaffPower` makes it magic only with a prefix; `SetupDrop`). Its charges are kept in the save: a dropped
    Staff of Healing still had 35 charges after Save and Exit and a new game. A store's staff was already normal
    without an affix;
  - fixed 2026-12-14 (Iblis-Engine 0358): the Sorcerer's starting Short Staff of Mana gets Hellfire's 18 charges of Mana
    (`CreatePlrItems`, `SetPlrHandItem`; Diablo 1.09: 40 of Charged Bolt, on another staff) when she joins a game and it
    has never had a charged skill (`StartingStaffCharges` in native/src/darkening_quests.cpp): Diablo II's starting
    items come from charstats.txt without one. The engine now keeps a mod's charges in the save, as it does a
    drop's; the try of 2026-12-11 put them in the item's base stats, which the save drops;
  - a staff whose spell has no skill row yet drops with no charges: Golem, Telekinesis, Reflect and
    Berserk (held for their native behaviours, deferred.txt). Mana and the Magi have rows
    since 2026-12-11 (`ManaSpell` and `Magi` in native/src/darkening_spells.cpp, Hellfire's `AddMana` and `AddMagi`),
    packed last so every other skill keeps its row number; Town Portal too (`TownPortal`, Iblis-Engine 0327's
    `SkillTownPortal`: Diablo II's scroll portal, drawn since 2026-12-18 as Diablo's town portal, Iblis-Engine 0433), and Warp (`Warp`, `AddWarp`: to the
    stairs nearest the caster, on the square beside them Diablo sets him on; the first stairs of each kind only, as
    the level's exits keep them, and no effect drawn);
  - fixed 2026-12-11 (Iblis-Engine 0325): a staff is named after its spell ("Plentiful Long Staff of Firebolt"), and
    the four Diablo classes cast its spell at their own level in it with their items' bonus (at least 1, where Diablo
    casts at level 0 a spell the player hasn't learned).
- **Books:** fixed 2026-12-14 (Iblis-Engine 0356): they drop identified, as Diablo always shows a book's spell; the
  manifest's `identifiedTypes` lists `dbok`. Seen in game: dropped books read "Book of Firebolt" and "Book of
  Healing".
- **Items on the floor** (owner, 2026-12-14: "Items that drop also disappear on the floor, the item tag is there but the
  model is not"): fixed 2026-12-15. Diablo II draws an item at rest as frame 16 of a 17-frame drop animation, and Diablo's
  are 13 to 16 frames, so the item wasn't drawn; `tools/engine_pack.py` stretches each to 17 frames, the last Diablo's
  own (the item at rest). And the Diablo I floors were drawn over what lies on them (Iblis-Engine 0372).
- **The unique-once flags** (owner, 2026-12-15: "add the unique rule"): a unique is made once for a character in each difficulty, as single-player Diablo keeps UniqueItemFlag with the saved game (CheckUnique leaves out the ones made; the quest state's version 4 keeps them). For drops from monsters (their killer) and objects (their user), and Na-Krul's weapons. Bovine Plate (Hellfire) and Lightforge (1.09's darkening_diablo.dll) share one flag, as they share UniqueItemList's slot. Fixed drops (the Butcher's Cleaver and the other SpawnUnique items) are made whatever the flags, as Diablo's are.

### 3.4 Characters and play

- **Kept on purpose (DECISIONS.md):**
  - Diablo II's run and stamina;
  - a shrine's permanent gain once per character, and elixirs capped per difficulty;
  - attribute caps not enforced (Diablo's caps kept as `d1Max`).
- **Death:** Diablo II's (corpse, gold and, from Nightmare, experience lost). In Diablo's single player a death
  leaves the game menu with Load Game and New Game only (`gamemenu.cpp`, `deathflag`). Not decided.
- **The light radius:** the player's is Diablo's radius 10 in the dungeons (owner, 2026-12-13: Diablo II's 13 sub-tiles left them far too dark; the manifest's `playerLight`, Iblis-Engine 0336), set to 11 squares since 2026-12-14 as Diablo's light reaches full dark at the radius plus one (MakeLightTable's LightLvls); the town keeps its day.
- **Overlapping lights:** each square keeps the brightest, as Diablo's DoLighting (the manifest's `brightestLight`, Iblis-Engine 0368; owner, 2026-12-14: "the colors are much brighter in our version"). Before, Diablo II added them up to full, and near braziers a room was lit full well past the player's light. Still different: a brazier's light reaches 4.5 squares here, where Diablo's (Obj_Light, radius 10) reaches 11; and each level keeps its tileset's first palette (L1_1 and so on) where Diablo picks one of four at random (LoadRndLvlPal), which changes the tint, not the brightness. Not yet: Diablo's items' light radius (+/- 10% a step), which have no stat yet.
- **Diablo's death** (owner, 2026-12-15: "let's also do the Diablo death scene"): a light of Hellfire's radius 8 at his body through the ending (M_DiabloDeath's AddLight; `tools/missile_pack.py` d1_diablo_light, made by darkening.quests with QuestMissile), and his death frames repeated to last the 140 ticks before the ending (M_DoDeath; `tools/monster_pack.py`, 144 frames). The other monsters dying and the view moving to him were already in (Iblis-Engine 0174). Not done: M_DiabloDeath's DoVision around him and the game's sound turned off (Hellfire).

### 3.5 Interface

- **Diablo's screens to build:**
  - the game menu: not needed, Diablo II's stays (owner, 2026-12-13);
  - the gold box;
  - item boxes and ground labels.
  The spell list is built (2026-12-13, docs/SPELL_LIST.md).
  The gold box, item boxes and labels, and the title and character screens, are skipped for now (owner, 2026-12-15,
  DECISIONS.md, "The interface by place").
- **The automap** is kept between games in the character's own file since 2026-12-15, and Old Tristram has Diablo's
  town map (DevilutionX's); it has no scrolling or zoom.
- **Uniques without their powers (found and fixed 2026-12-23).** A unique dropped by a monster or found in a chest is made
  on Diablo's base (`d96`), and the engine gives a unique's powers only on the base its uniqueitems.txt row names. 65 of
  the uniques Diablo drops, and the Undead Crown, named an exceptional or elite base there (`f96`, left from the Diablo
  II-strength tables), so they came with their name and no powers; and 19 share their name with one of Diablo II's, so the
  native code's drop got Diablo II's row (Windforce, required level 73). The pack now puts Diablo's uniques on Diablo's
  base (`normal_bases` in tools/engine_pack.py; the Veil of Steel, Arkaine's Valor and Griswold's Edge keep the ones their
  quests make them on), and the drop asks for the "Heirloom" rows (`DarkeningUniqueRow`), as the shops' value of one does.

- **Seen and not fixed:**
  - a square of scrambled colours right of the spell button with the inventory open;
  - Catacombs 3's grid differs when entered directly and when made beside Catacombs 4;
  - a flat checkered area outside the Catacombs' rooms to compare with Diablo's (the "blue-grey bands" of
    2026-12-07, seen 2026-12-10 as a checkered grey area outside a wall, likely the see-through walls).

## 4. Decided (owner, 2026-12-10)

1:1 behaviour before balance (DECISIONS.md, "Diablo's systems for Diablo's classes"):
1. The spells (2.2): Diablo's mana and damage.
2. Combat (2.3): Diablo's rules for the four Diablo classes in Diablo's places; Diablo II's classes keep their own.
3. Movement: walk only in the dungeons, for every class (for now): done 2026-12-10 (Iblis-Engine 0315, the places'
   `walkOnly`); the client walks too since 2026-12-14 (0363). Eight directions in all of Diablo's places, for every
   class: done 2026-12-14 (Iblis-Engine 0363, the places' `eightWays`; DECISIONS.md). Walk only in Old Tristram too, and
   Diablo's walking speed everywhere (a square each 400 ms whatever the direction): done 2026-12-14 (Iblis-Engine 0366,
   the places' `walkStep`; owner: "Characters move too fast in tristram"; DECISIONS.md). Running allowed in Old Tristram
   again on 2026-12-15 as Hellfire's town jog, drawn with the town walk (owner: "Let's allow running in tristram also";
   Iblis-Engine 0371, Old Tristram's `runStep` 200; DECISIONS.md).
4. Death (3.4): Diablo II's.
5. The footsteps (2.5): Diablo's Walk1.wav.

## 5. Suggested order

1. The fifteen uniques' to-hit and armour (2.1) and the Warrior's death sound (2.5): done 2026-12-10.
2. Black Death's drain (2.4): done 2026-12-10 (Iblis-Engine 0311).
3. The spells' numbers (mana done 2026-12-10, Iblis-Engine 0312; damage of the hitting spells 0313, the walls next), then the combat rules with walking
   only in the dungeons.
4. The quests (3.1), in docs/QUESTS.md's order.
5. The rest of the shrines and the traps (3.2), the item extras (3.3), the screens (3.5).
