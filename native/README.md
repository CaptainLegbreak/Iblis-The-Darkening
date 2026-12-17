# The Darkening's native code

Diablo I's dungeon generators for Iblis Engine (Iblis-Engine docs/DARKENING.md, step D6): the engine's
`level.generate` behaviour `darkening.dungeon`, which makes each of Diablo I's 16 dungeon levels and Hellfire's 8 the
way Diablo makes them, from the game's seed.

**Licence.** This folder is not under the rest of the repository's terms: it is Devilution's code and code built on
it, under the **Sustainable Use License** (LICENSE.md): free and non-commercial only, notices kept, changes marked
(CHANGES.md). The owner chose this on 2026-12-05 so the levels match Diablo I seed for seed. Nothing here is
Blizzard's data: the generators read the player's own converted files at run time.

## What it does

The generators are Devilution's own (the reconstruction of Diablo 1.09 and Hellfire 1.01), built unchanged.
`src/darkening_native.cpp` does what Diablo's game does around them for one level, in Devilution's order:

1. `SetRndSeed(game seed)`, then each level's seed `glSeedTbl[i] = GetRndSeed()` (multi.cpp).
2. Single player's quests (`InitQuests`: the quest pools from level 15's seed), which decide the set pieces.
3. The level type's megatiles (`LoadLvlGFX`), then `CreateL5Dungeon` ... `CreateL4Dungeon(glSeedTbl[level])` and the
   level's triggers (`CreateLevel`).
4. To the engine: Diablo's `dPiece` (112 x 112 squares, pillars counted from 0), each square's SOL, and the stairs:
   exit 0 up, 1 down, 2 the way up to town.

The place's `param` is the level: `"diablo:1"` to `"diablo:16"` as Diablo 1.09 makes them (darkening_diablo.dll),
`17` to `24` (the Hive, the Crypt) as Hellfire 1.01 does (darkening.dll; Hellfire also changed the Cathedral's
stairs, so `1` to `16` without the prefix are Hellfire's versions). The pack (tools/engine_pack.py, tools/d1_levels.py)
uses Diablo's for 1 to 16.

Files it reads, from the profile's mods: the tilesets' TIL and SOL (data/global/darkening/art/levels/<set>/) and the
DUN layouts its quest set pieces load, rebuilt by tools/d1_duns.py (data/global/darkening/levels/dun/<set>/).

## The monsters

`darkening.monsters`, the places' `level.populate` behaviour, puts a level's monsters where Diablo does when a player
first comes in, in `LoadGameLevel`'s order: `InitLevelMonsters`, the level made again, `FillSolidBlockTbls`, from
the level's seed `GetLevelMTypes` and `InitThemes`, from it again one seed drawn and `InitMonsters` (Devilution's
monster.cpp, themes.cpp and path.cpp, unchanged): the level's monster types, its uniques and quest monsters, groups
scattered away from what is seen from the stairs. Each goes to the engine as the Darkening's monstats row of its
type (data/darkening/monster_rows.txt, in Diablo's monster order, from tools/monster_pack.py), a unique as its own row. The same seed
gives the same monsters every time. The rows, their art and their monai rows come from tools/monster_pack.py.

Their drops: `darkening.drop`, the dungeons' `monster.drop` behaviour (Iblis-Engine 0089), rolls what a monster
killed there leaves by Diablo's own drop (items.cpp's `RndItem`, `SetupAllItems`, `CheckUnique`, `GetItemPower`,
the gold of `GetItemAttrs`; native/CHANGES.md) with the engine's seed for the drop, and names the base by
data/darkening/item_rows.txt, the affixes by Diablo's names and a unique by its name; the engine makes the item.
A monster that isn't one of the Darkening's keeps its treasure class.

Their AI: a monai row per Diablo AI (`d1zombie` ... `d1bonedemon`), each a `monster.ai` behaviour here, run by Diablo's
own routines (monster.cpp's `AiProc` table, `MAI_*`, unchanged). The level is made again from the game's seed (the
engine gives the level's corner and seed with each monster) and kept while its monsters think; making or filling
another level marks it stale, so it is made again when they next think (`-modlog` counts how often). Each monster
gets a slot in Diablo's `monster[]` (`InitMonster` with its type, on its square), is set standing with the first
player as its target, and its routine runs once; the mode it leaves is the command given to the engine: walking to
its next square, attacking, a special attack, waiting its delay, charging, else standing. A ranged attack is the
row's A2 (the attack graphic again) and a ranged special its S1: Diablo II fires the row's MissA2 or MissS1 on the
mode's action frame, with the monster's damage for that mode (tools/missile_pack.py: Diablo's arrows, firebolts,
fireballs, magma balls, flares, acid, the Hellfire orbs, charged bolts, lightning, each with Diablo's art, speed,
range, element and explosion). Diablo's own missile behaviours where Diablo II's straight flight doesn't have them
(the charged bolt's wandering, lightning as a chain, acid's puddle, Diablo's and Lazarus's spells, the firewalls
of Mega demons) are the next part of D7.

The players' spells (tools/spell_pack.py): the 15 whose Diablo II model is their behaviour (Firebolt, Fireball,
Elemental, Immolation, Charged Bolt, Lightning, Chain Lightning, Fire Wall, Flame Wave, Lightning Wall, Ring of
Fire, Inferno, Nova, Flash, Holy Bolt) cast with the model's mechanics, Diablo's numbers, art, speeds and casting
figures. Healing, Heal Other, Teleport and Phasing run as native skill.cast behaviours (src/darkening_spells.cpp,
Iblis-Engine's "Skills in native code"), as Diablo's AddHeal, AddHealOther, AddTeleport and AddRndTeleport do them:
Diablo's heal (doubled for warriors and monks, half again for rogues), the caster moved to the point or 4 to 6
squares away. Stone Curse holds the monster cast at for (spell level + 6) x 16 ticks, at most 240 (Diablo II's
stunned state). Mana Shield is Diablo II's Energy Shield with Diablo's terms: all damage taken from mana, a mana a
point of life, 48 ticks a character level (drawn as Diablo II's energy-shield orb, which sits where it does for a
stock class; Diablo's own shield art is still to come). Blood Boil and Rage (the same Hellfire spell) raise strength, dexterity and vitality by 2, 1.5 and 2 a
character level for (character level + 10 a spell level + 245) ticks, then lower them as much for as long, then cost
6 life a character level (Iblis-Engine's SkillStates, on two states of the Darkening's own: darkening_bloodboil and
darkening_fatigue, rows 185 and 186). Charged Bolt's sparks wander as Diablo's MI_Cbolt does them, as a
missile.move behaviour (Iblis-Engine's "Missiles in native code"): each starts towards the point cast at and, every 17
ticks, turns to that direction plus Diablo's step table (-1, 0 or 1 of 8 directions), from a place in the table
drawn from the spark's seed, which the server and the client share. Lightning is Diablo's (AddLightctrl,
MI_Lightctrl): an unseen bolt at Diablo's speed 32 that flies until a wall (256 ticks at most) and leaves a
flickering segment on each square it crosses, for about (spell level / 2 + 6) ticks (Range 7 and 1 a level in frames,
a little longer than Diablo's at high levels). The segments are only drawn, by the client; the bolt makes the hits on
the server, once a unit it passes (Diablo's segments hit each tick they last, so a monster standing in the chain
takes more there). Hellfire's Rune of Fire, Light, Nova, Immolation and Stone are laid by a native skill.cast at the point
cast at (Diablo looks for a free square near it; here the point itself) as a still missile with Diablo's rglows1 art
that both sides keep; the first player or monster on its square (the caster too, as in Diablo) sets it off, on each
side: the fire rune's fireball and the light rune's bolt at whoever stepped on it, the nova rune's ring of 32 and the
immolation rune's 16 fireballs all around, with the skill's damage, and the rune is gone. Diablo's fire rune is a
blast over the nine squares and its light rune a lightning ball; these use the Fire Ball and Lightning models' missiles
instead. Rune of Stone turns a monster on it to stone as Stone Curse does (a player only sets it off). Guardian (AddGuardian, MI_Guardian) is laid the same way, on a
free square near the point (cast at a monster: two squares back towards the caster), as Diablo's standing guardian
(guard2), and every 16 ticks fires Fire Bolt's missile at the nearest monster within 23 squares on each side, for
(spell level + 2) x 16 ticks (Diablo adds half the character level, which a missile doesn't know); a wall takes the
bolt (Diablo's needs a clear line). Sentinel, a restored spell with no numbers yet, is held. Blood Star (AddFlare) is Diablo II's Bone Spear row as a plain
bolt with Diablo's Flare art at speed 16 that ends on its first hit, and costs its caster 5 life as it leaves.
Apocalypse (AddApoca, MI_Apoca, MI_Boom) is an
unseen missile laid at the caster that bursts (Diablo's Newexp) on every monster within 8 squares, each hit with the
skill's damage on the server; Diablo's go one a tick and need a clear line, these go all at once. Bone Spirit
(MI_Bonespirit) is Diablo II's Bone Spirit row flying straight at Diablo's speed 16 (Diablo II's seeking circles its
target and differs between the sides): at the point cast at it turns once at the nearest player or monster within 19
squares other than its caster, and the first monster it reaches loses a third of its life, as magic (Iblis-Engine's
Skill commands from a missile, and SkillUnitLife), and it bursts with Diablo's skull-ball art. Diablo's 6 life a cast
is taken as it leaves (Iblis-Engine's SkillLifeCost). The rest wait for more native behaviours;
deferred.txt says why for each.

Missile speeds: Diablo's v is in its screen's units a tick (a square's step is 32 x sqrt(2) of them), and a square is
two of Diablo II's sub-tiles, so Diablo II's Vel (16ths of a sub-tile a frame) is about 0.566 v. The packs used half
of that until 2026-12-06, so Diablo's missiles flew at half their speed.

## Building

MSVC for x64 (the engine is 64-bit), against Iblis Engine's mod interface:

    cmake -S native -B native/build -G Ninja -DIBLIS_ENGINE_INCLUDE=<Iblis-Engine>/engine/include
    ninja -C native/build
    python tools/engine_pack.py ... --native native/build

Two libraries come out, `darkening.dll` (Hellfire) and `darkening_diablo.dll` (Diablo); the first hands `diablo:`
levels to the second. Build output is never committed.

## Not yet

- The Hive's and Crypt's own colour cycling.
- Multiplayer's quest rules (the generators use single player's).

Built since this list was first written: the objects and items a level places, its light, Diablo's random palette per level
(2026-12-15), quest progress, level 15's stairs down, the ways up to town, and Hellfire's Tristram with its own ways into the
Hive and the Crypt.

## The check against DevilutionX's fixtures

Since 2026-12-16 Crypt 4 (dungeon level 24) no longer matches its fixture, and shouldn't: DevilutionX's crypt code doesn't
keep decorations off the squares its set rooms protect, where Hellfire 1.01 does (native/CHANGES.md, `drlg_l1_crypt_rndset`). The
same holds for its Crypt 1 fixture, which the script below doesn't run. The counts below are from before that.

`test/run_devx_fixtures.sh <DevilutionX checkout> <engine mod folder>` builds this code both ways with
`test/devx_fixtures.cpp` and compares each level with DevilutionX's own test fixtures (its test/drlg_l*_test.cpp
cases), megatile by megatile and room index by room index. On 2026-12-05, 15 of the 39 cases match exactly (5 of
Diablo's, 10 of Hellfire's, every Hive and two of three Crypt levels among them). The rest differ where DevilutionX
deliberately changed Diablo's behaviour, so its fixtures are not Diablo's own output there: for example its
Catacombs `Substitution` skips the set piece's room where Diablo's `DRLG_L2Subs` uses a mistaken test (Devilution's
own BUGFIX note on that line), which changes how many random numbers are drawn and every decoration after; DevilutionX's
Cathedral, Catacombs and Caves code also notes bounds checks it added where Diablo reads past the map's edge, which
the one-megatile differences at the edge look like (not traced case by case). This code keeps Diablo's behaviour. The fixtures are DevilutionX's and are never copied here.
