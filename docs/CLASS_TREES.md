# The Diablo classes as Diablo II classes

The owner, 2026-12-22: "I'd like to get started on integrating my plan for iblis the darkening where the d1 classes function
as d2 classes." Later the same day: "I don't feel like doing spellbook skills lets allocate those spells to classes". So every
spell is a class's, raised with skill points; there are no spellbooks. This replaces the design's shared spellbook
(`IBLIS_CLASS_SKILLS.md` section 8.6, `rules/darkening/classes.json` "book") here; 1.0 keeps its books. The rest of the design's
trees stand. This is version 2.0's work; 1.0 stays as it is.

## Three trees each (owner, 2026-12-25)

The owner, after asking whether every tree is full: "Feel free to reorganize, rearrange, rebalance the existing skills into trees that
make more sense and rewrite these new skills to fit in", and to the trees below, "Yes looks good". Four classes, three trees of ten:
81 skills that were in the game, the Monk's 12 still planned that day, and 27 new ones. No skill changed class and none was dropped. **This is
where each skill stands now**; the places named in the older sections below are as they were when each skill was built.

- **mod/excel/skilldesc.d2.txt holds every one of the 120**, unbuilt ones too: page, row, column and prerequisites. A skill that is built takes its
  level, square and arrows from there by itself. Until a prerequisite is built, its own prerequisite stands in for it (tools/spell_pack.py), so
  Butcher's Reckoning asked for Cleaver Frenzy until Rout was in (2026-12-28).
- **Tabs:** `TREE_NAMES`, tools/engine_pack.py. Blood Crown's says "Crown": the whole name is wider than the tab.
- **Rows keep their numbers,** so a character made before keeps the points in every skill.
- **Weaker at the first ranks, as strong from the 16th on,** since they come sooner: Blood Star (8 to 16 at the first rank, was 16 to 24), Holy Bolt (5 to
  10, was 8 to 16). Flash and Blood Ritual are as they were: Flash's 1 to 10 is already low, and what Blood Ritual gives is a share of his life.
- **The new skills' numbers are Claude's,** first rank to 20th, to be tuned in play. A new skill with something to see still goes in only once the owner has
  seen it from every direction.
- **No dual wielding** (kept from 1.0), so Shadows is made for one blade. One of the Monk's blessings works at a time, as a Paladin's auras do.
- Build order proposed: the Monk's planned skills, Shrines, Blood Crown, Shadows, then Rout, Headsman's Blow, Iron Skin, Arrow Trap, Bone Arrow, Fall
  Back and Staff Sweep.

### Warrior

**Arms**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Rage |  |  |
| 1 | 3 | Weapon Master |  |  |
| 6 | 1 | Cleaver Frenzy | Rage |  |
| 6 | 2 | Overlord's Blow |  |  |
| 12 | 1 | Rout | Cleaver Frenzy | Built. Passive. A kill can send enemies within four squares running: 20% chance for 2 seconds, up to 58% for 5. From: Fallen Ones, who bolt when one of them dies. |
| 12 | 2 | Horned Charge | Overlord's Blow |  |
| 18 | 2 | Sunder | Horned Charge |  |
| 18 | 3 | Arsenal | Weapon Master |  |
| 24 | 2 | Headsman's Blow | Sunder | Built. One blow for 60% more damage, up to 288%. Doubled on an enemy under a quarter life, but not on champions, uniques or bosses. |
| 30 | 1 | Butcher's Reckoning | Rout |  |

**Bulwark**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Shield Wall |  |  |
| 1 | 2 | Shield Glare |  |  |
| 1 | 3 | Item Repair |  |  |
| 6 | 1 | Reflect | Shield Wall |  |
| 6 | 3 | Iron Skin | Item Repair | Built. Passive. 30% more defense, up to 220%, and 5% to 24% to all resistances. From: Hellfire's cut Barbarian. |
| 12 | 2 | Challenge | Shield Glare |  |
| 12 | 3 | Stone Skin | Iron Skin |  |
| 18 | 3 | Etherealize | Stone Skin |  |
| 24 | 2 | Ricochet Shield | Challenge |  |
| 30 | 1 | Bastion | Reflect |  |

**Blood Crown**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Rallying Yell |  | Built. Heals him and his allies for 3% to 12% of their life and speeds their attacks by 10% to 30% for 12 seconds. From: Fallen Ones' cry. |
| 1 | 2 | King's Guard |  | Built. Raises a skeleton soldier from a corpse. One at rank 1, up to five at rank 16. From: The Skeleton King's skeletons. |
| 6 | 2 | Oath of Service | King's Guard | Built. Passive. His dead have 15% more life and damage, up to 130%. |
| 6 | 3 | Blood Ritual |  |  |
| 12 | 1 | Berserk | Rallying Yell |  |
| 12 | 3 | Blood Star | Blood Ritual |  |
| 18 | 1 | Guardian |  |  |
| 18 | 2 | Fallen Knight | Oath of Service | Built. Raises one black knight, worth about four guards. One at a time. From: Lachdanan. |
| 24 | 3 | Warlord's Due | Blood Star | Built. Pays 15% of his life. He and his dead do 40% to 135% more damage for 10 seconds. From: The Warlord of Blood. |
| 30 | 2 | The Mad King | Fallen Knight | Built. Calls Leoric to fight for 20 to 39 seconds. He raises skeletons of his own. 90 seconds between calls. From: The Skeleton King. |

### Rogue

**Traps**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Arrow Trap |  | Built. Sets one of the dungeon's own arrow traps on the floor. It fires 5 to 15 arrows, and its first hit earns a trap point. From: Diablo's wall traps. |
| 1 | 2 | Trap Disarm |  |  |
| 6 | 1 | Rune of Fire | Arrow Trap |  |
| 6 | 3 | Lightning Wall |  |  |
| 12 | 1 | Rune of Light | Rune of Fire |  |
| 12 | 3 | Fire Wall | Lightning Wall |  |
| 18 | 2 | Rune of Stone | Trap Disarm |  |
| 18 | 3 | Ring of Fire | Fire Wall |  |
| 24 | 1 | Rune of Nova | Rune of Light |  |
| 30 | 1 | Rune of Immolation | Rune of Nova |  |

**Marksman**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Steady Aim |  |  |
| 1 | 3 | Bone Arrow |  | Built. An arrow for 10% to 105% more damage that ignores 10% to 48% of the target's defense. From: Skeleton archers. |
| 6 | 1 | Goat Volley | Steady Aim |  |
| 6 | 3 | Burning Oil | Bone Arrow |  |
| 12 | 1 | Pinning Shot | Goat Volley |  |
| 12 | 2 | Fall Back |  | Built. Fires at full damage, up to 95% more, and leaps back four squares. 2 seconds between uses. |
| 18 | 1 | Quickdraw | Pinning Shot |  |
| 18 | 2 | Point Blank | Fall Back |  |
| 24 | 2 | Tripwire Shot | Point Blank |  |
| 30 | 1 | Deadeye | Quickdraw |  |

**Shadows**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Quick Cut |  | Built. Two fast cuts, each at 75% to 170% of her weapon's damage. |
| 1 | 3 | Infravision |  |  |
| 6 | 1 | Venom Edge | Quick Cut | Built. Poisons her blade for 30 seconds: 10 to 300 damage over 4 seconds. |
| 6 | 3 | Telekinesis | Infravision |  |
| 12 | 1 | Backstab | Venom Edge | Built. Passive. 50% to 240% more damage from behind or out of Invisibility. A kill with one earns a trap point. From: The Hidden. |
| 12 | 2 | Invisibility |  |  |
| 18 | 2 | Fade | Invisibility | Built. Vanishes and reappears up to 6 to 12 squares away, where she can see. From: Counselors. |
| 18 | 3 | Succubus' Kiss |  | Built. Passive. Her blade steals 4% to 14% of its damage as life. From: Succubi. |
| 24 | 1 | Bat Dance | Backstab | Built. Strikes for 60% to 250% more damage and springs three squares away. From: Winged Fiends. |
| 30 | 2 | Thousand Cuts | Fade | Built. Spends every trap point to dash from enemy to enemy: one cut, and one more a point, each 20% to 210% harder. |

### Sorcerer

**Fire**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Firebolt |  |  |
| 1 | 3 | Magma Spit |  |  |
| 6 | 2 | Inferno |  |  |
| 6 | 3 | Elemental | Magma Spit |  |
| 12 | 1 | Fireball | Firebolt |  |
| 12 | 3 | Firebat Swarm | Elemental |  |
| 18 | 2 | Flame Wave | Inferno |  |
| 18 | 3 | Sentinel | Firebat Swarm |  |
| 24 | 1 | Immolation | Fireball |  |
| 30 | 2 | Apocalypse | Immolation, Flame Wave |  |

**Storm**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Charged Bolt |  |  |
| 1 | 3 | Mind Mace |  |  |
| 6 | 1 | Lightning | Charged Bolt |  |
| 6 | 2 | Stone Curse |  |  |
| 12 | 2 | Golem | Stone Curse |  |
| 18 | 1 | Chain Lightning | Lightning |  |
| 18 | 3 | Void Rift | Mind Mace |  |
| 24 | 1 | Nova | Chain Lightning |  |
| 24 | 2 | Familiar | Golem |  |
| 30 | 1 | Doom Serpents | Nova |  |

**Lore**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Identify |  |  |
| 1 | 2 | Mana Shield |  |  |
| 6 | 1 | Staff Recharge | Identify |  |
| 6 | 2 | Phasing |  |  |
| 6 | 3 | Staff Lore |  |  |
| 12 | 2 | Teleport | Phasing |  |
| 18 | 2 | Warp | Teleport |  |
| 18 | 3 | Enchantment | Staff Lore |  |
| 24 | 1 | Jester's Gambit | Staff Recharge |  |
| 30 | 3 | Arcane Form | Enchantment |  |

### Monk

**Fists**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Open Hand |  |  |
| 1 | 3 | Sweeping Palm |  | Built. |
| 6 | 1 | Gloom Rush | Open Hand | Built. It has Flurry's row and place: Flurry became part of Storm Palm. |
| 6 | 3 | Storm Palm | Sweeping Palm | Built. |
| 12 | 2 | Staff Sweep |  | Built. Passive. Staff blows also hit the enemies on either side, at 40% to 97% damage. From: Hellfire's Monk. |
| 12 | 3 | Acid Touch | Storm Palm | Built. Poisons and eats away armor; one that dies with it on bursts into a pool of acid. |
| 18 | 1 | Cyclone Palm | Gloom Rush | Built. Draws in the enemies around him and strikes them all. |
| 18 | 3 | Bursting Palm | Acid Touch | Built. The target bleeds, and bursts when it dies. |
| 24 | 2 | Spirit of the Order | Staff Sweep | Built. A spirit monk fights beside him for a while. |
| 30 | 1 | Epiphany | Cyclone Palm | Built. For a while each strike dashes him to his target and restores mana. |

**Prayer**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Healing |  |  |
| 1 | 3 | Holy Bolt |  |  |
| 6 | 1 | Heal Other | Healing |  |
| 6 | 3 | Flash | Holy Bolt |  |
| 12 | 2 | Mana |  |  |
| 18 | 1 | Resurrect | Heal Other | Built. Brings back a dead player where they fell, or his own dead mercenary. |
| 18 | 2 | the Magi | Mana |  |
| 18 | 3 | Bone Spirit | Flash |  |
| 24 | 2 | Serenity | the Magi | Built. A moment when nothing can hurt or hold him. |
| 30 | 3 | Bell of Light | Bone Spirit | Built. Brings a great bell of light down on the enemies in front of him. |

**Shrines**

| Level | Column | Skill | After | |
|---|---|---|---|---|
| 1 | 1 | Search |  |  |
| 1 | 2 | Weird Blessing |  | Built. Aura. 20% to 115% more damage for his party. From: Weird Shrine. |
| 1 | 3 | Gloomy Blessing |  | Built. Aura. 35% to 130% more defense for his party. From: Gloomy Shrine. |
| 6 | 1 | Town Portal | Search |  |
| 6 | 3 | Quiet Blessing | Gloomy Blessing | Built. Aura. 8% to 27% more life for his party. From: Quiet Shrine. |
| 12 | 1 | Hidden Paths | Town Portal | Built. Shows his map for 20 to 58 squares around him. |
| 12 | 3 | Holy Blessing | Quiet Blessing | Built. Aura. When he is hit below a third of his life, a 20% to 58% chance to blink away. Once in 8 seconds at most. From: Holy Shrine. |
| 18 | 2 | Cryptic Blessing | Weird Blessing | Built. Aura. Sends out a Nova every 3 seconds, at two thirds of the Sorcerer's damage. From: Cryptic Shrine. |
| 24 | 3 | Spooky Blessing | Holy Blessing | Built. Aura. Heals everyone in his party but him, 2% to 7% of their life every 2 seconds. From: Spooky Shrine. |
| 30 | 2 | Murphy's Curse | Cryptic Blessing | Built. Aura. Nearby enemies miss 5% to 24% more often, stumble, and drop 25% to 120% more gold. From: Murphy's Shrine. |

## Where the book's spells went (Claude, 2026-12-22; the owner left the allocation open)

| Class | Tree | Spells (level) |
|---|---|---|
| Sorcerer | **Elements**, a third tree | Firebolt, Charged Bolt (1); Inferno, Lightning (6); Fireball (12); Flame Wave, Chain Lightning (18); Immolation, Nova (24); Apocalypse (30) |
| Rogue | Traps | Fire Wall (12), between Lightning Wall and Ring of Fire |
| Warrior | Arms | Blood Star (24): it costs life, which he has the most of |
| Monk | Seeker | Town Portal (6), after Search; Bone Spirit (18) |

Their squares, levels and prerequisites are in mod/excel/skilldesc.d2.txt; the levels follow the order of Diablo's book levels.
Left out: Blood Boil (the Warrior's Rage is the same spell), Hellfire's Search book (Search is the Monk's), and the cut Blood
Ritual (since 2026-12-24 a skill of the Warrior's) and Invisibility (since 2026-12-23 the Rogue's); both are below, and Burning Oil with them.

Until 2026-12-25 the Sorcerer had three trees and the others two; the trees in this table are those (now: "Three trees each", above).

## Building it

    python3 tools/engine_pack.py ... --classes diablo2

It is a switch on the 1.0 pack (Claude, 2026-12-22), not `--layer full`: that layer lacks what 1.0 has gained since 2026-12-06
(Diablo's HUD, voices, quest log and stores, town speeds). Without the switch the pack is 1.0's, byte for byte. It needs
Iblis-Engine 0287, 0285 to 0289. There is no pack for players yet: `convert/` doesn't make the tree pages.

Since 2026-12-23 it is its own mod, `iblis-darkening-2` ("Iblis: The Darkening 2 (early build)"), so both can be in Mods, each in its own
profile. For the owner's PC, `--private --convert DIR` makes the zip as 1.0's: his machine converts the art, and the eight
pictures the converter doesn't make (the tree pages and skill icons, Diablo II's art) are in the zip, which is never given out.

A character made in 1.0 and one made here aren't the same (skills, life, mana, experience): keep them in separate profiles.

## What changes against 1.0

| | 1.0 | `--classes diablo2` |
|---|---|---|
| Control panel and belt, inventory, character sheet | Diablo's | Diablo II's (a belt is worn), since 2026-12-23 |
| Dungeons | Walking only | Running |
| Skill panel | Diablo's spellbook | Skill trees (tools/tree_art.py draws the pages from the player's Diablo II) |
| Spells (44) | From books | Skill points, with levels and prerequisites |
| Spellbooks | Drop, sold, quest rewards | None: their bases have no row in item_rows.txt, for which Diablo's drop gives nothing |
| "+n to all spell levels" | Diablo's spells | +n to All Skills |
| Skill points | None | Diablo II's |
| Life and mana a point | Diablo's | The design's, on Diablo II's scale (mod/excel/charstats.d2.txt, the numbers before 9dd272c) |
| Mana costs | Diablo's | The design's, on Diablo II's scale (mod/excel/skills.d2.txt, the numbers before 3a37a03) |
| Experience | Diablo's table, to 50 | Diablo II's, to 99 |
| To-hit, block, melee damage in Diablo's places | Diablo's | Diablo II's (the places' `hitRule` is left out) |
| Right-hand picker | Diablo's spell list | Diablo II's |
| Monsters | Diablo's numbers | Diablo II's scale (2026-11-30): level, life, damage, armour, experience, in all three difficulties (mod/excel/monstats.d2.txt) |
| Items | Diablo's numbers and chances, one tier | Diablo II's scale: normal, exceptional and elite bases, level requirements, affix and unique levels (mod/excel/*.d2.txt), rares |
| Spell damage | Diablo's formulas | skills.txt's, on Diablo II's scale; a trap's stay Diablo's |
| Cut monsters | Out | Diablo's 16 cut families in the dungeons |
| Resistance penalty in Nightmare and Hell | None | Diablo II's |

Kept from 1.0: Diablo's quest log, quest box and stores, voices, town speeds, no dual wielding, bows without arrows, staves'
charges, and Hellfire's rune items and Diablo's scrolls (each casts a copy of its spell that belongs to no class).

On the trees on 2026-12-25: Warrior 21, Rogue 20, Sorcerer 30, Monk 12. A skill added to the pack gets its square and arrows by itself.

## The strength, built 2026-12-23

`*.d2.txt` tables hold only the cells that differ from 1.0's, by row (`strength_tables`, tools/engine_pack.py). The pack writes
`data/darkening/strength.txt`; the native code uses Diablo II's levels when that file is there (native/src/strength.h).

**Drops** (`StrengthDrop`). Diablo decides whether a monster drops, and what kind of thing: 60 % nothing, 30 % gold, 10 % an
item. Then, with the monster's level (or the area's, for a chest) as the item level (the odds are Claude's, open to change):
- **Tier:** any the level reaches; the best of them half the time, the next a third, the lowest a sixth.
- **Magic:** Diablo's chance, by dungeon level and difficulty; always for rings, amulets, and unique monsters.
- **Rare:** 3 % of magic drops, 8 % where Diablo makes a good item, 20 % from a unique monster; three to six powers.
- **Unique:** Diablo's 1 %, 15 % from a unique monster; half that above unique level 30, a quarter above 60. No limit of one
  of each a player.
- **Affixes:** up to the item's level, and not below half of it (to 40), as Diablo keeps weak ones off deep items.
- A spellbook's drop is another item in its place.

**Cut monsters** (`RestoreCutMonsters`): the Invisible Lord, the four Wyrms, Red Death's three, the Incinerator's four and the
Hollow One's three, on the levels Hellfire's table gives (owner, 2026-12-01): dungeon levels 5 to 12 and 18 to 24. The sixteenth, the
Bone Demon, is already in Hellfire's Crypt.

**Area levels** (`area_levels`): in Nightmare and Hell Diablo II gives a monster its area's level, so the pack writes
mod/excel/levels.txt's (Cathedral 1: 11, 40, 75; Hell 4: 28, 58, 85). Found 2026-12-23 on the first run in Hell: tools/d1_levels.py
leaves them at 1, which 1.0 never reads, and the monsters there were level 1.

**Checked** on the Linux build: 86,000 drops from the native library outside the game (Normal, Nightmare, Hell); monsters of 22
dungeon levels, 40 seeds each; in the game, a rare staff and an elite unique bow identified with their powers, and the cut families
drawn. On the Windows build under Wine: Nightmare (monsters of level 57) and Hell (85) in Hell 2, with exceptional and elite rares and
a unique; rare hand wraps identified; two items bought from Griswold, with the powers he named. Not checked: a fight at each
level's strength; multiplayer; real Windows.

## The class items, built 2026-12-23

`mod/excel/classitems.d2.txt` holds the classes' own bases (`class_items`, tools/engine_pack.py). Only their class can wear them, and
they carry skills of that class as Diablo II's class items do: none to three, one to three levels each, the skill's level by the
item's (Iblis-Engine 0291). The powers, names and numbers are Claude's, open to change.

| Item | Class | Bases (level, required) | Numbers |
|---|---|---|---|
| Hand wraps (Diablo II's leather gloves) | Monk | Hand Wraps (7, 0), Knotted (42, 25), Dragon (72, 54) | unarmed 12-28, 24-58, 83-99 |
| Three-headed flail (picture 130) | Warrior | Barbed Flail (12, 0), Templar (42, 25), Dread (72, 54) | one hand 4-15, 14-36, 38-72 |
| Cloak (picture 94, a ragged red tunic; body armour) | Rogue | Shadow Cloak (12, 0), Stalker's (42, 25), Nightwalker's (72, 54) | defense 20-26, 96-112, 250-292 |
| Skull staff (picture 125) | Sorcerer | Skull Staff (12, 0), Grave (42, 25), Archlich (72, 54) | two hands 5-13, 16-36, 42-90 |

- **Where:** one weapon in twenty that drops is a flail, one piece of armour in twenty a cloak and one wraps, one staff in eight
  a skull staff. Griswold has one of each plain and one magic, and Wirt gambles with them.
- **Powers:** Diablo's for the kind of thing it is; the wraps take armour's and jewellery's. A skull staff has skills in the place
  of a Diablo staff's charges.
- **A cloak holds one more trap point** (since 2026-12-24, the design's): "+1 to Most Trap Points Held" on every one, plain ones too, as an automatic affix of
  Diablo II's (`TRAPS_AFFIX`). One found before then hasn't it. Cutpurse's Mantle has two in its place.
- **The wraps** are gloves whose damage is the Monk's bare hands' (Iblis-Engine 0288); Strength and Dexterity each add 75 %. None of
  Diablo II's art is in this repository. A palm skill with a staff in hand should take their damage: when those skills are built.
- **Prices:** a skill adds what Diablo II's skills of its level add, so a good staff is dear.
- **Pictures:** a file's number is the list's (rules/unused_art.json) and 12. tools/unused_pictures.py makes the 13 that 1.0's pack
  hasn't, and the converter's lines for them.

**Checked** on the Windows build under Wine: each at Griswold's, plain and magic, with skills and prices; a skull staff's Inferno shown in the
Sorcerer's tree, a cloak worn by the Rogue and refused to the Monk, a flail worn and swung by the Warrior, 4-15 damage made 6-24 by
60 Strength. Outside the game: 180,000 drops at three levels, 0.5 to 3.6 % of the items a class's own. Not checked: a fight with
them; real Windows; the converter making the 13 pictures from Diablo's files (the owner's pack has them ready made).

**Strength and Dexterity now add to weapons' damage** as in Diablo II (StrBonus, DexBonus): 1 % a point for most, 1.1 % for big two-handed
weapons, Dexterity for bows, 0.75 % of each for daggers. Until this build Diablo's weapons had no such numbers, and neither added
any damage.

**The Cathedral is not for a new character.** On Diablo II's scale its first level is level 11, so a level 1 Monk hits 11 % of the
time there. The open portal still lets one in.

## The shops, the stash and gambling, built 2026-12-23

Griswold, Pepin and Adria sell in Diablo II's trade window (Iblis-Engine 0290; `StoresTrade`, native/src/darkening_stores.cpp).
Their menus keep Diablo's box, voices and gossip, with one row, "Trade" (Griswold's "Trade and repair"), for buying, selling and
repairing. Adria's "Recharge staves" and Cain's "Identify an item" are Diablo's still, and Pepin still heals who talks to him.

- **Stock:** Diablo's own draw each time the player comes into town, as before, on this build's strength: Griswold's basic items
  plain, his premium ones magic (another comes in the place of one sold), Adria's and Pepin's as Diablo's, with the
  potions and the scroll Diablo always has never running out. No spellbooks. Griswold also has each class item, one plain and
  one magic.
- **Item level:** the area level of the deepest dungeon level reached, and 4 (Claude's choice, open to change).
- **Prices:** Diablo II's, as Akara's, without her quest's discount; he pays half, and at most 15,000 (25,000 in Nightmare and
  Hell). An item sold is gone, as in Diablo.
- **Wirt gambles** in place of his one item for 50 gold: a ring, an amulet, each class item and Diablo's weapons and armour to
  fourteen, new each time, near the player's level, at Diablo II's gambling prices. One in ten is rare, one in two thousand
  unique (Diablo II's odds).
- **The stash** is Diablo II's chest, between Griswold and the fountain (the manifest's `fixtures`), with its own gold.
- **Mercenaries:** nothing keeps one out of Diablo's areas, and nobody in Old Tristram hires them out. Not tried.

Found on the way and fixed: a game begun in Old Tristram always had the same stock (1.0 too); some rares lost most of their powers,
as a power's row had no room for the wraps or, for some, for helms (`class_items`); and Diablo's durability powers over
107 % shrank to that when the item was saved (capped at 107 % here; 1.0 still has it).

**Checked** on the Windows build under Wine: the four windows; buying (the gold taken, or its lack told; worn at once), selling by Ctrl-click and
by hand, repair all, the same stock on opening again; a premium item replaced; potions that stay; gambled items identified with the powers
drawn for them; a scroll put in the stash. 1.0's pack is unchanged but for its native library. Not checked: several players, real Windows,
the prices against the gold that drops.

## The uniques, built 2026-12-23

mod/excel/uniques.d2.txt has them (owner, 2026-12-22, to the thirteen and the effects); the numbers, the levels and which effect each of
Hellfire's cut ones has are Claude's and open to change. An effect Diablo II's properties haven't is a number in the stat
item_d1effect (native/src/darkening_uniques.cpp, Iblis-Engine 0292); its text shows among the item's properties.

| Unique | Base | Level | What it does |
|---|---|---|---|
| Stormwall | elite Tower Shield | 78 | 25% chance on a block of a ring of lightning |
| The Twin Suns | exceptional Large Shield | 48 | Blocks let loose a ring of fire, then Flash, by turns |
| Moonsinew | exceptional Long Bow | 50 | Arrows take 4 mana and strike 1% harder for every 2 of your maximum mana Without mana they do a quarter of their damage |
| Night's Arc | elite Long War Bow | 85 | Arrows strike 12% harder for each point of light radius you have lost |
| Bloodmail | exceptional Chain Mail | 50 | Blood Star parts in two, for 2 life Potions give half their life |
| The Long Bone | Club | 16 | Undead it kills have a 20% chance to rise and fight for you for a minute |
| Gravedigger's Pick | exceptional Spiked Club | 36 | Undead it kills have a 30% chance to drop a second time |
| Beast's Paw | Dragon Wraps | 84 | Double damage with bare hands |
| The Plain Band | Ring | 13 | Life, mana, attack rating and magic find, each growing with his level |
| Cutpurse's Mantle | Stalker's Cloak | 52 | Five trap points in place of three, which fade after ten seconds in place of fifteen |
| Horns of the Charger | exceptional Great Helm | 56 | Horned Charge runs through all in its way; for three seconds after, 25% more damage taken |
| Penance | Templar Flail | 55 | Rage lasts until it is cast again, and drains your life the whole time |
| The Whispering Skull | Grave Staff | 54 | Each kill gives back a charge |

**Cutpurse's Mantle** and **Horns of the Charger** are in since 2026-12-24, with the skills they change, so all thirteen are. The charge with the helm
runs straight over everything but walls to five squares past the one he aims at, strikes each enemy in reach once and throws it back, and has no swing at its end (Iblis-Engine 0604).
The Mantle looks as the cloak it is made on, as Diablo has no other picture like it to spare. The Grave Cudgel becomes the Butcher's Old Chamber's reward when that quest is built.

Hellfire's 25 cut uniques never dropped here, as Diablo's own list hasn't them; they do now, on their base like Diablo's own.
Nine are on another base, as large as their picture (a unique takes its squares from its base): Carnage and Grave Cudgel on a
War Hammer, Nightfall, Starfall and Calamity on a Flail, Marrowmaul and The Ouch on a Maul, Spinecutter and Devastator on a Two-Handed Sword.

| Unique | What it does now |
|---|---|
| Wellspring | Each kill gives back 3% of your mana |
| The Arcane Torc | +3 to Bone Spirit, for any class |
| Heartsblood Pendant | One healing potion in five heals you whole |
| Grounding Band | Absorbs 10 to 15 % of lightning |
| The Warding Pentacle | Its ward takes a blow whole, once in ten seconds |
| Pendant of Truth | 25% more damage to champions, uniques and bosses |
| Coiled Copper | 12 % chance of Charged Bolt when struck |
| Star of Purity | Undead and demons you kill give back 3% of your life |
| The Glimmering Blade | Parries 15% of blows by itself |
| The Sawtooth | Half its blows open wounds, and what it cuts doesn't heal |
| The Jester's Rod | 20% chance on a kill of a spell, any of six |
| Fount of Mana | A quarter of the damage taken becomes mana |
| The Ancient Edge | Double damage to those not yet hurt |
| Carnage | Each kill adds 10% damage, up to 50%, until six seconds pass without one |
| Nightfall | Slows what it hits by a quarter |
| Grave Cudgel | Each kill gives back 30% of its damage; stronger against the undead |
| Bonerot | Each kill gives back 30% of its damage; opens wounds |
| Spinecutter | Each kill gives back 30% of its damage; 25 % deadly strike |
| Marrowmaul | Each kill gives back 30% of its damage; 20 % crushing blow |
| The Withered Staff | Each kill gives back 30% of its damage; weakens what it hits |
| The Ouch | 25% chance to stun whoever strikes you |
| Devastator | 8 % triple damage, and ignores defence |
| Ruinbringer | 8 % triple damage, 25 % crushing blow |
| Starfall | 8 % chance of Diablo II's Meteor on a hit |
| Calamity | 10 % chance of Apocalypse on a kill |

**Found and set right with them:**
- Hellfire's "of devastation", Jester's, "of peril" and "of decay" did nothing in this build: they were part of Diablo's blow, which
  it doesn't use. They work on Diablo II's now. "Doppelganger's" and the extra armour against demons and undead still don't.
- A staff's charges above level 1 couldn't be cast by the Diablo classes; they cast at the charge's own level now.
- In 1.0 too: a unique drew as its plain base, and now has Diablo's own picture (85 there, 94 here; four of another size than their base
  keep the base's); and every unique that dropped was indestructible, and now has its base's durability, less what Diablo takes from it
  (Iblis-Engine 0292). Uniques found before stay as they were.

**Checked** on the Windows build under Wine: the text, picture and durability of the 36 at Griswold's (a test stock, not kept). Worn, with
the log read: Stormwall, The Twin Suns (the ring of fire), Moonsinew, Night's Arc, Bloodmail, The Long Bone, Gravedigger's Pick, Beast's Paw, Penance, The Whispering
Skull, The Warding Pentacle, The Glimmering Blade, The Ancient Edge, Carnage, The Jester's Rod, Grave Cudgel. All 36 come up in 180,000 drops outside
the game. Not checked: the other effects in play, balance, several players, real Windows.

## The Rogue's skills, one at a time (from 2026-12-23)

Each is made from a Diablo II skill's row (tools/spell_pack.py `DESIGNED`) with its own square, text and an icon drawn in
tools/emblems.py on Diablo's blank plate. A skill with something to see goes in once the owner has seen it from every direction.

- **Steady Aim** (Marksman, level 1, passive): Critical Strike's chance, 16 % at the first rank and towards 80 %, counted only once she has
  stood still for a second (Iblis-Engine 0293). It works for every blow, as Critical Strike does.
- **Point Blank** (Marksman, level 18, passive): her missiles' physical damage up 17 % at the first rank, 52 % at the 20th, on what is within five
  squares; it falls to nothing at ten (0293).
- **Goat Volley** (Marksman, level 6, after Steady Aim): Multiple Shot kept at three of Diablo's arrows, each at 3/4 of the weapon's damage, plus
  8 % a rank after the first in place of Diablo II's extra arrows; 4 mana, rising to 8.7. One of them passing a rune she
  laid sets it off, and the fire or lightning goes the way the arrow flies. Rune of Stone waits for a monster still: it has nothing
  to turn to stone. In since 2026-12-23, after the owner had seen its
  preview and said to continue.
- **Trap points** (Trap Disarm, changed; it takes Sprung's place): one for each trap she disarms and each of her runes that an enemy sets
  off, three at most, all fading 15 seconds after the last one, as the Assassin's charges do (Iblis-Engine 0294). They show as the
  lights of Fists of Fire's charges round her. With a cloak that holds more than three, the number held stands over the right skill's picture from four on
  (Iblis-Engine 0602). A rune set off by her own arrow gives none. Trap Disarm's ranks make each one stronger: 20 % more
  damage on the shot that spends it at the first rank, 5 % a rank after. In since 2026-12-23, after the owner had seen its preview and said to
  continue.
- **Pinning Shot** (Marksman, level 12, after Goat Volley): one arrow at the weapon's full damage and 10 % a rank, stronger with a point held;
  where it lands it spends the point, and what it hit stands held for 2 seconds (a champion or unique for 1), Diablo's arrow, twice its
  size, through its foot. It starts no step but still turns and strikes what it can reach (Iblis-Engine 0296). Without a point it is an arrow. 6
  mana, rising to 10.7. In since 2026-12-23, after the owner had seen its preview and said to continue.
- **Quickdraw** (Marksman, level 18, after Pinning Shot): Strafe kept on the one she aims at: 4 quick arrows, one more every 5 ranks, 8 at
  most, five a second, each at 3/4 of the weapon's damage and 5 % more, 5 % a rank after. When the target dies, the rest go at the next in
  range; aimed at the ground, they all fly there (Iblis-Engine 0297). 11 mana, a quarter less for each trap point she holds, three quarters at the most; the points stay hers.
  In since 2026-12-23, after the owner had seen its preview and said to continue.
- **Tripwire Shot** (Marksman, level 24, after Pinning Shot): spends every trap point she holds for an arrow each (three; four or five with a cloak), laid in
  a line across the shot, four sub-tiles apart, one of them where she aims. Each does 3/4 of the weapon's damage, 8 % a rank more and its
  point's strength, and comes down at that distance, or in what it hits, or at a wall in its way. There it leaves a snare for 15 seconds:
  Diablo's arrow in the floor with the light of Hellfire's runes at its point. The first enemy within two sub-tiles that nothing holds yet is
  held as Pinning Shot holds, 2 seconds at the first rank and 2 frames a rank more (3.5 at 20), a champion or unique half that, and
  the snare is gone. A snare gives no trap point (it was made of one). Without a point it is one arrow and no snare. 10 mana. The design names
  the snare, not its numbers or picture, which are Claude's (Iblis-Engine 0298).
  In since 2026-12-23, after the owner had seen its preview and said to continue.
- **Deadeye** (Marksman, level 30, after Quickdraw): spends every trap point she holds on one arrow, at the weapon's full damage, 20 % more at the
  first rank and 10 % a rank after, with each point's strength on top (three points at 20 ranks of both: 555 % more). With any point held it can't
  miss or be blocked, is a critical hit, and goes through everything in its way but a wall (Iblis-Engine 0299). Without one it is an
  ordinary arrow. 12 mana. It flies as Diablo's arrow at twice its size. The numbers and the size are Claude's.
  In since 2026-12-23, after the owner had seen its preview and said to continue.
- **Burning Oil** (Marksman, level 6, beside Goat Volley; the row keeps its first name, Oil Coating): cast on herself, for 30 seconds and 3 more a rank after
  the first. While it lasts every shot of hers, plain or by a skill, flies as Diablo's fire arrow (MIS_FARROW) and bursts where it
  lands, on a monster, at a wall or on the floor, as his does (MFILE_MAGBLOS): 3 to 8 fire damage at the first rank, 61 to 89 at 20, to each enemy within
  two sub-tiles, about half of Diablo II's Exploding Arrow (Iblis-Engine 0600). 15 mana, 1 a rank more. The numbers are Claude's.
  In since 2026-12-23, after the owner had seen its preview and said to continue.
- **Invisibility** (Marksman, level 12, after Infravision; the row keeps its first name, Unseen, and Diablo's own row of the cut spell stays unused):
  no monster finds her and those hunting her lose her, until she attacks or an enemy with nothing in the way comes close: five squares, four from
  the 7th rank, three from the 13th, two from the 19th, the distances at which Diablo shows its Hidden, Stalkers, Unseen and Illusion
  Weavers (MAI_Sneak, 5 less _mint; they hide again when he is off, she casts it again). Ten minutes at the most. Infravision, Trap Disarm,
  Telekinesis and Burning Oil don't show her; anything else she does with her hands does (Iblis-Engine 0601). 30 mana, one less a rank. The
  icon and the sound are the cut spell's own (spelicon.cel, Sfx\Misc\Invisibl.wav). The mana is Claude's.
  In since 2026-12-24, after the owner had seen its preview and said to continue.
- Pinning Shot holds, and Goat Volley sets off runes, with a crossbow's bolts too (2026-12-23; only a bow's arrows did).
- Her own rune skills ask no Magic any more, only the rune items do (Nova and Immolation asked 42).
- **Runes work again after the first** (Iblis-Engine 0295; in 1.0 too): once one had gone off, one laid later could be drawn and do nothing,
  and the picture of one that had gone off stayed on the floor.

**Checked** on the Windows build under Wine with a log that wasn't kept: 30 of 40 arrows were critical at 68 %, standing still, and the
chance was off 23 frames after a step; Point Blank's percent at 2, 7 and 13 sub-tiles; the volley in all 16 directions, and Rune of
Immolation set off by it. The first round of volleys in one game flew as a single arrow the way she faced; three later rounds,
one in a new game with the same clicks, were right, and the cause isn't known. Trap points: gained from three Runes of Fire set off by a monster, held at three
after five, faded, and seen in eight directions; every rune went off and none stayed drawn. Pinning Shot: a walking monster held for two
seconds, then on again, one point spent; the shot in 16 directions. Quickdraw: eight arrows at one monster in under two seconds, the string in 16 directions at empty ground, 11 mana once
a string by a trace, 2 shown with three points held and the points still there after it. (Moonsinew's 4 mana an arrow comes on top.) Tripwire Shot: three snares in 16 directions, one laid at a pillar in the
way, a walking monster and a skeleton each held by a snare they stepped on, the snare gone after; one monster can walk from one snare into the next. Deadeye, by a trace: 21 of 21 shots with points landed, every one looked at a
critical, one arrow through four monsters; 16 directions. Burning Oil: 16 directions, 12 arrows and 12 bursts of 62 to
84 on one monster by a log, a burst at a pillar. Invisibility: an awake cadaver lost her, stood for six
seconds and came when she shot; one saw her as she walked up; the cast in 16 directions. The cloaks, by eye: four points with a plain Shadow Cloak after six runes and still there at nine seconds, five with
Cutpurse's Mantle and gone by eleven; five snares from five points; Quickdraw's text at 2 mana with five; the Mantle worn again from a save. Infravision and Burning Oil
don't show her, a rune does. Not checked: Trap Disarm and Telekinesis while unseen, a wall between, Quickdraw's next target after a kill, a crossbow, a champion on a snare, balance, several players, real Windows, the other runes, points from a disarmed trap, a unique held.

## The Warrior's skills, one at a time (from 2026-12-24)

- **Overlord's Blow** (Arms, level 6, before Horned Charge): one slow, heavy blow, at 60 % of his attack's speed, with the Overlord's own grunt (fata1). It does
  twice the weapon's damage at the first rank and 15 % more a rank, and stuns as Diablo II's Stun does: 1.2 seconds at the first rank, 4.5 at 20; 4 mana.
  While he rages it strikes everyone in the half circle before him (the blow is Diablo II: Resurrected's Cleave's, whose arc Rage's own stat,
  `darkening_raging`, opens). It throws nobody back: Overlords don't. The numbers are Claude's.
  In since 2026-12-24, after the owner had seen its preview and said to continue.
- **Weapon Master** (Arms, level 1, in Weapon Training's old square; passive): the Barbarian's masteries in one. With every melee weapon 28 % damage at the first
  rank and 5 % more a rank, 28 % attack and 8 % more a rank. Swords strike critically (5 % at the first rank, towards 35), axes open wounds (9 %, towards 60), and
  maces, clubs, flails and staves stun for a second (5 %, towards 35) (Iblis-Engine 0605: `PassiveItype1` to `6`, event functions 60 and 61). The wounds' and stun's numbers are Claude's.
- **Cleaver Frenzy** (Arms, level 6, after Rage): Diablo II's Zeal with the Butcher's grunt (fatca1): two chops at the first rank, one more a rank up to five; 6 % harder
  a rank from the fifth, 10 % to hit a rank, 2 mana. After the first, each chop starts two fifths into his swing (`Param2` 60; Zeal's 100 made
  five full swings of it). While he rages, each chop that lands gives him 1 % of his life, 2 % from the tenth rank and 3 % at the twentieth (`hitheals`). Those percents are Claude's.
  In since 2026-12-24, after the owner had seen its preview and said to continue.
- **Sunder** (Arms, level 18, after Horned Charge): one blow with half more damage and 5 % a rank, 15 % to hit and 5 a rank (Bash's), 4 mana. What it lands on loses
  defence as Battle Cry takes it: half at the first rank and 2 % more a rank (88 % at 20), for 12 seconds and 2.4 a rank, on that one enemy, with Battle Cry's
  sign over it and Diablo's own sound of armour breaking (armrfkd). It is no curse, so a curse laid on the enemy leaves it. Defence is only the chance to be hit in Diablo II, so it doesn't add damage.
  In since 2026-12-24, after the owner had seen its preview and said to continue.
- **Arsenal** (Arms, level 18, after Weapon Master; passive): after he changes to his other set of weapons, the first melee blow that lands within five seconds does
  twice the damage, 5 % more a rank (195 % more at 20), and shows Concentrate's sign on whom it struck. A change readies it once in eight seconds, with the sound
  of a sword drawn (Iblis-Engine 0606; native/src/darkening_warrior.cpp). The numbers are Claude's.
- **Butcher's Reckoning** (Arms, level 30; passive): each kill while he rages puts off Rage's end, and the weakness after it, by a second, 0.12 more a rank (3.3 at 20),
  to at most half a minute from then. It stands under Sunder and asks for it: from Cleaver Frenzy, as rules/classes.json had it, its arrow would run through three other squares.
  The numbers are Claude's.
- **Blood Ritual** (Arms, level 18, before Blood Star, which moved a square to the right under it): the spell Diablo has a name, an icon and a mana cost for and no code. He pays a tenth of his most
  life and gets 60 % of it as mana, 10 more a rank (250 % at 20), in Diablo's cast with its own burst of blood (blodburs), which no spell of Diablo's uses. The blood is drawn behind him and lies on the floor round his feet for a second and a half (the owner, 2026-12-24: over his body it looked bad). Not with
  less life than that, or his mana full. The numbers are Claude's.
  In since 2026-12-24: the owner said it looks fine.
- **Shield Wall** (Bulwark, level 1): Holy Shield's chance to block (14 % more at the first rank, 35 at 20, to Diablo II's 75 at most) and its 50 % faster block, for 10 seconds
  and one more a rank, 10 mana, only with a shield. No defence and no smite, which are the Paladin's. The sign over him is Diablo II's Armor Shrine's. The time and mana are Claude's.
  In since 2026-12-24, after the owner had seen its preview and said to continue.
- **Shield Glare** (Bulwark, level 1; in since 2026-12-24, after the owner had seen its preview and said to continue): a flash off his shield that blinds the enemies in the
  quarter circle before him, as Diablo II's Dim Vision blinds and with its sign: 7 seconds at the first rank and 2 more a rank (Dim Vision's
  time), to 10 sub-tiles and half a one more a rank, 6 mana, with a shield only (the engine's 0608). The flash is Diablo's own burst of a Holy Bolt with Diablo's Flash's
  sound, set as far from him on the screen every way he faces, so it is never over his body.
- **Stone Skin** (Bulwark, level 6; in since 2026-12-24, after the owner had seen its preview and said to continue): the Gargoyles' stone (devilution's `M_StartHeal`, `M_DoHeal`,
  `CheckMonsterHit`): he stands as a grey statue, can do nothing, and heals 1/128 of his life each Diablo tick at the first rank, 1/64 from the 17th
  (a gargoyle draws between the two), until he is whole, a second at least. A blow does nothing but wake him, as it wakes a gargoyle; every four
  ranks the stone takes one more (6 at 20). It cuts what is left of Rage's weakness by 27 % at the first rank, 75 at 20. 10 mana, 15 seconds before he can
  again. The ranks' blows, the cut, the mana and the 15 seconds are Claude's. The engine's 0610 holds him still and draws him standing.
- **Etherealize** (Bulwark, level 12, after Stone Skin; in since 2026-12-24, after the owner had seen its preview and said to continue): the spell Diablo finished and gave no book
  (devilution's `AddEtherealize`, `MI_Etherealize`, `M_TryH2HHit`, `PlayerMHit`): for its length no melee blow and no arrow touches him, while every spell
  does, under Diablo's own ring for it (`Ethrshld`, never shown in Diablo), with its own sound and icon and its 31 mana. Its length in Diablo is
  8 ticks a character level and an eighth more for each spell level, compounded, which would keep a high character safe for minutes; here it is
  that of a level 12 character, the level it is learned at, with the eighth added, not compounded: 5.4 seconds at the first rank, 16.8 at 20, and not again
  within 30 seconds. That and the 30 seconds are Claude's (the engine's 0611).
- **Challenge** (Bulwark, level 12, after Shield Glare; in since 2026-12-24, after the owner had seen its preview and said to continue): Diablo II's Taunt on every enemy within 12 sub-tiles
  that he sees, half a one more a rank (the engine's 0612): each comes at him and strikes, those that shoot too, with Taunt's sign over it, under Battle Cry's
  ring and with the Warrior's own "Time to die" (Diablo's `Warior60`). Their blows are 5 % weaker and 5 % surer to miss, 1 more a rank (Taunt's is 2). 10 seconds and 1
  more a rank, where Taunt lasts for good. 8 mana. Bosses don't take it. The reach, the length, the 1 % a rank and the mana are Claude's.
- **Ricochet Shield** (Bulwark, level 24; in since 2026-12-25, after the owner had seen its preview and said to continue): he throws the shield he holds,
  tumbling as Diablo's shields do when they drop (`items\Shield.CEL`, twice its size). From each enemy it strikes it goes on to the one Chain Lightning would go
  to, over whoever stands between, and from the last, a wall or the end of its way back to his arm. 3 enemies and one more every four ranks (8 at 20), each
  struck with the shield's own damage as Smite strikes, without the stun, 15 % harder a rank. Until it is back he is drawn without it and can't throw it again; it
  still blocks. 9 mana. The throw is his own blocking motion. Diablo's shields take their damage from the Diablo II shields they match. The numbers and the
  motion are Claude's (the engine's 0613).
- **Bastion** (Bulwark, level 30, after Shield Wall and Stone Skin; in since 2026-12-25, after the owner had seen its preview and said to continue): a
  passive. While Shield Wall is up each blow or missile he blocks takes 5 % more off the physical damage he takes (Fade's stat, `damageresist`, which Diablo II
  stops at 50 % in all), to at most 15 % at the first rank and 1 more a rank (34 at 20). It ends with Shield Wall; if he casts Shield Wall again before that, it
  goes on. No bar on the screen: a second Armor Shrine shield beside Shield Wall's shows that half is built up, a third that all is. The numbers and the signs are Claude's.
- **The succubi's flares** (2026-12-24, this build only): the four succubi's did no damage on Normal, as their least damage came to under one point and
  Diablo II's missiles then do none. The packer now keeps such a least at one point.
- **Diablo's monsters and such skills** (2026-12-24, this build only): 134 of Diablo's monsters may now be blinded, taunted, frightened and
  confused (monstats' `switchai`), as Diablo II's common monsters may. The rows marked as bosses may not, nor the Butcher, the Skeleton King,
  the Arch-Lich and Diablo, as Diablo II's act bosses may not. 1.0 stays as it was.
- **Item Repair** (Bulwark, level 1): as Diablo's, and each rank makes his gear wear less often, 13 % at the first and 51 at 20 (Iblis-Engine 0607's `skill_slowerwear_percent`;
  the numbers are Claude's).
- **Horned Charge** (Arms, level 12): Diablo II's Charge, as Diablo's Horned Demons do it (MAI_Rhino, MissToMonst): he runs at an enemy in a clear line, Charge's
  images behind him, strikes it and throws it back. Twice the weapon's damage at the first rank and 25 % more a rank, 50 to hit and 15 a rank, 9
  mana: Charge's numbers, without Vigor's and Might's share. The Horned Demon's own cry at the start. His swing is taken about its own frame of
  the blow (Iblis-Engine 0603). It asks for Overlord's Blow.
  In since 2026-12-24, after the owner had seen its preview and said to continue.
- **Knockback moves Diablo's monsters** (2026-12-24): a blow that knocks back, by a skill or an item's power, only made them flinch, as their rows had no
  knockback mode. Now it throws them one square, as Diablo's does (M_GetKnockback), in their hit animation (Iblis-Engine 0603's
  `KnockDist`). 1.0 is unchanged, and an item's knockback there still moves none.

**Checked** on the Windows build under Wine: Shield Wall by a trace at rank 20: the chance to block 42 % before and 69 with it, the block's speed 17 before and 50 with it (with
Stormwall's 20 % slower block); the sign gone when its time was up; the cast in 16 directions; a block during the cast stops it, as in Diablo II. Item Repair by a trace: 19 of 37 wears spared at 51 %. Arsenal by a trace: the first blow after a change at 295 %, the next at 100, a second change within eight seconds readying nothing, one after them
readying it again; Butcher's Reckoning by a trace: six kills in Rage put its end off by 82 frames each; Blood Ritual: 103 mana to 377 for a tenth of 1096 life, the cast in 16 directions, refused with his mana full. Not
checked: the sounds by ear, Arsenal's with a bow, the half minute's limit reached. Sunder by a trace at rank 20: the Cadaver's defence 127 before, 16 after the blow, 127 again a minute later;
the blow round it from all sides, the sign beside Battle Cry's own. Not checked: the sound by ear, a curse over it, champions. Weapon Master and Cleaver Frenzy by a trace at rank 20: with a sword 29 % critical, with a Cleaver none and 9 of
22 blows opening wounds, with a club 8 of 29 stunning, the damage and attack with all three; five chops a cast; in Rage 54 of 1816 life for each that
landed, none outside it; the flurry round one monster from all sides. Not checked: a flail or a staff in hand, several monsters around him, the ranks between. Overlord's Blow by a trace: without Rage only the one aimed at was struck, with a skeleton on the other
side of him; in Rage one blow brought down several in front of him; the stun showing on the Cadaver; the swing in 16 directions. The charge at one stunned monster from 16 directions, the swing after it, the monster a square back each
time, and in the Cathedral. With Horns of the Charger: the helm's text, picture and wear, a run through a Cadaver from both sides, struck once, and
a skeleton beside him struck with it. Not checked: the helm's extra damage taken, a longer line, axes, maces, staves and the flail, a target that moves away, monsters larger than a man, knockback from an item, several
players, real Windows.

**Checked** on the Windows build under Wine: Shield Glare by a trace at rank 20 in a crowd of Cathedral 1: 6 and 10 monsters blinded in two casts, with
Dim Vision's sign over them; monsters behind him weren't, the blind ones wandered, and after the time they came at him again. The flash seen from all 16
directions, whole each time and off his body. Not checked: bosses refusing it, other players, its sound by ear.

**Checked** on the Windows build under Wine: Stone Skin by a trace: at rank 20 462 of 1111 life to whole in 47 frames, and Rage's weakness from 448 frames
to 112; at rank 1 the first blow woke him and took no life. In a crowd of Cathedral 1 he stood through blows and clicks to walk, and walked once awake.
The statue in 16 directions. Not checked: arrows and spells on the stone, poison, other players, its sound by ear.

**Checked** on the Windows build under Wine: Etherealize by a trace at rank 20, his defence set far down: in Cathedral 4 82 blows missed and none landed, in the
Catacombs 26 blows and 32 arrows, and in Hell 27 of the succubi's flares reached him, with their damage; before and after it he was hit by all. The ring in 16
directions, and under Shield Wall's sign. Not checked: another player's blows, traps, its sound by ear.

**Checked** on the Windows build under Wine: Challenge by a trace at rank 20: 16, 15 and 6 monsters taunted in Cathedral 4, the Catacombs and Hell, gathering on
him; in Hell the signs gone after its 29 seconds, and the succubi shooting again. The ring in 16 directions, on the floor round him. Not checked: bosses refusing it, other
players, the line by ear (a speech recogniser read it).

**Checked** on the Windows build under Wine: Ricochet Shield by a trace: at rank 20 eight enemies struck one after another in Cathedral 4, for 47 to 96 each, at rank 1
three in the Catacombs; thrown at a wall it struck none and came back; the shield off his arm meanwhile and on it again. The throw and the return in 16
directions. Not checked: his walking away meanwhile, death or a change of weapons with it in the air, bosses, other players, its sounds by ear.

**Checked** on the Windows build under Wine: Bastion by a trace, his defence set far down: in Cathedral 4 at rank 20 seven blocks to 34 %, through a second cast of Shield Wall, and
the signs gone with it; at rank 1 to 15 % by the Catacombs' archers and goats. That the damage falls: with 40 % set, blows of 5 to 10 points (5 of them) where
without it they were 6 to 18 (8). A crowd of Cathedral 4 lands few blows on a strong character, so all of it takes most of a Shield Wall there. Not checked: a change of
weapons meanwhile, bosses, other players.

## The Sorcerer's skills, one at a time (from 2026-12-25)

- **Identify** (Lore, level 1; in since 2026-12-25, nothing to preview): Hellfire's spell, never finished: `AddIdentify` takes the mana and shows the cursor, as here. The item he
  picks is identified, and with each rank after the first one more of those he wears or carries. 6 mana, in town too. The ranks' use and the mana are Claude's. The
  design's other half, the ranges an item can roll, isn't built.
- **Staff Lore** (Lore, level 6; in since 2026-12-25, nothing to preview): a passive. While he holds a staff his fire, lightning and magic hit 10 % harder and 4 more a rank (86 at
  20), by Diablo II's masteries, and his spells take 5 % less mana at the first rank and 34 at 20. A state while the staff is in his hands (the engine's 0615), as Diablo II keeps a
  mastery bound to a weapon where only that weapon's blows find it. The skill's text doesn't show the lower mana in the other skills' costs. The numbers are Claude's.
- **Magma Spit** (Arcana, level 1; in since 2026-12-25, after the owner had seen its previews and said to continue): the Magma Demons' own ball (`MIS_MAGMABALL`,
  `Magball`) at twice its size, thrown in an arc (the engine's 0614) to the place he points at, over whoever is between; there, or at a wall on the way, it bursts (`Magblos`)
  on every enemy within three sub-tiles and leaves a pool that burns for three seconds, as the Acid Beasts' spit leaves its puddle: that puddle's shape at twice its
  size in the ball's colours, on the floor under everyone. The burst does about four fifths of a Fire Bolt's damage, the pool about 2 to 3 a second at the first rank and 24
  to 27 at 20, before Staff Lore. 3 mana. The Magma Demons throw it straight and it leaves nothing; the arc, the pool and the numbers are Claude's, for the design's "lobs molten fire".

- **Mind Mace** (Arcana, level 1; in since 2026-12-25, after the owner had seen its previews and said to continue): a spell Diablo never finished; its spinning mace
  (`missiles\mindmace.cel`, 8 frames) is all that is left. Diablo II's Blessed Hammer with that mace: the same spiral, whichever way he aims, through all it passes until a
  wall or its time ends it, drawn translucent as the hammer is; without the paladin's parts (more against the undead and demons, Concentration, synergies). Magic damage, 3 to 6
  at the first rank as a Firebolt, 56 to 64 at rank 21; 4 mana. It is taken as twice as wide as the hammer, as it is drawn. The numbers are Claude's.
- **Firebat Swarm** (Arcana, level 12; in since 2026-12-25, after the owner had seen its previews and said to continue): Diablo II's Raven with Hellfire's Firebats
  (`Helbat`) for the birds. A cast calls one, up to one a rank and five at most; each circles him as a raven does, with no body to stand in the way or be struck, and spits
  Hellfire's firebolt (`MIS_FIREBOLT`, as `MAI_Firebat` has it) at an enemy within 20 sub-tiles that no wall hides, where the raven flies up and pecks (the engine's 0617). It falls
  after 13 bolts at the first rank and 32 at 20. A bolt does 5 to 10 at the first rank and 43 to 68 at rank 21, with Staff Lore's bonus as his own fire has it; 6 mana. Its count is
  in the corner under its own picture (Raven's gilt frame, the bat's head). Lich Orb, which stood before it in the older plan, was dropped from the design, so nothing is needed first. The numbers of
  bolts and bats are Raven's; the damage is Claude's.
- **Sentinel** (Arcana, level 12, after Elemental; in since 2026-12-25, after the owner had seen its previews and said to continue): a spell Diablo never finished; its eye
  (`missiles\sentup`, `sentout`, `sentfr`) is what is left. Diablo II's Assassin's sentry with that eye for the trap: it grows out of a point where he aims, looks about it, flares red
  as it hurls a Fireball at the nearest enemy within 23 sub-tiles in its sight, and shrinks away when its count is spent: 6 at the first rank and 16 at 20, about one a second.
  One stands at a time, a new one in place of the old; nothing can strike it or is stopped by it. A ball bursts as Fireball's does, at about half its strength: 4 to 9 at the first
  rank, 104 to 129 at rank 21, with Staff Lore's bonus; 14 mana and 1 more a rank. The design says "Hydra": one eye that is raised once and counts its shots is the sentry's way,
  and the picture is one eye, not three heads. The numbers are Claude's.
- **Void Rift** (Arcana, level 18, after Golem; in since 2026-12-25, after the owner had seen its previews and said to continue): new, after Diablo III's Black Hole. A hole
  opens in the floor where he points, for three seconds: Diablo's own Town Portal (`portal2`) laid flat and turning, with streams in the colours of his Flash's ring winding in.
  Pointed at or past a wall, it opens on the last open floor before it (an unseen missile flies there first, as Magma Spit's ball does; found 2026-12-25 in the Catacombs).
  What stands within ten sub-tiles is drawn to it, a sub-tile every three frames, and slowed by 60 % (Iblis-Engine's quicksand that draws in, 0456 and 0472, made for Scions' Bell
  Trap: nothing is drawn through a wall or over lava; uniques, champions and bosses are slowed by 50 % and not drawn). After each of its first two seconds it crushes them for a
  quarter of its damage, and as it closes for all of it on what is within five sub-tiles, with Flash's burst. Magic, 24 to 36 at the first rank and 296 to 348 at rank 21, with Staff
  Lore's bonus; 20 mana and 1 more a rank; five seconds between casts, which in Diablo II hold up his other skills with a delay too. The numbers are Claude's.
- **Familiar** (Arcana, level 24; in since 2026-12-25, after the owner had seen its previews and said to continue): Diablo's Familiars, which fly at a man, strike him with
  lightning (`MAI_Bat`'s `MIS_LIGHTNING`) and draw back, on the player's side, as Diablo II's unused familiar (`monsters\FI`, a spirit of lightning that 1.14d has standing and in no
  game). Raven's pet that stays (0474) and strikes from five sub-tiles (0617), about every second and a half; one of them, that nothing can strike, until a new one is called. The
  pack takes its picture from the player's own Diablo II, and uses the one animation it has for its flying and its blow too. Lightning, 1 to 48 at the first rank and 1 to 360 at rank
  21, with Staff Lore's bonus; 25 mana and 1 more a rank. The older plan had Searing Ray before it, which the design dropped, so nothing is needed first. The numbers are Claude's.
- **Doom Serpents** (Arcana, level 30, after Firebat Swarm; in since 2026-12-25, after the owner had seen its previews and said to continue): the spell Diablo cut. Its table
  still has it (`SPL_DOOMSERP`), as lightning, and so has its sound (`DSerp.wav`), which is heard here; no picture of it is left. Serpents of lightning, 3 and one more every ten
  ranks, each hunting on its own (native, not Guided Arrow's: a client can't tell his pets from his enemies, so the server flies them): it winds towards the nearest enemy within 22
  sub-tiles, bites it, goes on to another, or comes round to the same one when it is alone, and is gone after two bites, five seconds, or at a wall. Its picture is made by the pack:
  each stretch of its way is a still missile (`serpent_way`, sixteen ways of four frames) with the head running down it and the body lying where the head has been, in the colours of
  Diablo's lightning. 5 to 35 a bite at the first rank and 30 to 133 at rank 21, with Staff Lore's bonus; 24 mana and 1 more a rank. The numbers are Claude's. With it the Arcana
  tree is whole.
- **Enchantment** (Lore, level 18; in since 2026-12-25: a passive, with no picture of its own to show first): after Diablo II's items that cast when struck. When a monster hits
  him, the spell of the staff in his hand may cast itself at it, for one of the staff's charges (the engine's 0618) and no mana: 10 % at the first rank and 2 more a rank, at most once
  in two seconds. It is cast at the best of the staff's own level, his rank in the spell and his rank in Enchantment, and leaves from him. Mana Shield takes the hurt but not the hit. What
  heals or fills his mana waits until he is below three quarters, and Mana Shield until it is down. Spells that would carry him off (Teleport, Phasing, Town Portal, Warp), call
  someone in another's place (Golem), or open, find, light or mend something stay in the staff (`ITEM_CASTS` in tools/spell_pack.py, skills.txt's `ItemEffect`). The older plan had
  Spell Memory before it, which the design dropped, so nothing is needed first. The numbers are Claude's.
- **Jester's Gambit** (Lore, level 24, after Staff Recharge; in since 2026-12-25: it draws only spells the owner had seen): Hellfire's Jester, a staff's spell that is another spell each
  time. Three of his staff's charges and no mana for one of the sixteen spells of his trees that strike or hold an enemy, drawn by lot, whether he has it or not: two levels above his own
  rank in it, and one more every two ranks. Those that call someone to his side are left out, as they would take the place of what is there. Without three charges nothing happens.
  Different: Hellfire's draws from nine (devilution's `missiles_jester`: Firebolt twice as often, Fireball, Fire Wall, Guardian, Chain Lightning, Town Portal, Teleport,
  Apocalypse, Stone Curse) at the spell's own level, and could send him through a portal. The numbers are Claude's.
- **Arcane Form** (Lore, level 30, after Enchantment; in since 2026-12-25, after the owner had seen its previews and said yes): after Diablo III's Archon. For 15 seconds and
  half a one more a rank he is arcane power himself: his own picture, in whatever he wears, drawn as light in the hues of Hellfire's blue stars, with waves running through it and a glow
  about its edge (the engine's 0619; no Druid's shape, so he casts all his spells and Diablo's animations stay). His fire, lightning and magic hit 20 % harder and 2 more a rank, he takes
  20 % less from anything and 1 more a rank, and once a second it leaps from him at the nearest enemies within 16 sub-tiles, one and one more every five ranks: Hellfire's blue star
  (`scubmisb`), 20 to 32 magic at the first rank, with these bonuses in it. Each enemy that dies by his hand puts off the end a second, to at most the whole length from then. 40 mana,
  and a minute from one cast to the next, its own (`localdelay`), which holds up no other skill. The numbers are Claude's. With it the Sorcerer is whole.
- **Nova and Flash from an item** (2026-12-25): these two had Diablo II's way for an item's Nova, a ring round the enemy, which does nothing without one: so Stormwall's Nova and The Twin
  Suns' Flash, cast round the wearer as he blocks, could never come (read in the code; the blocks weren't tried again). In these classes' pack they are now cast as the spells themselves are.
- **Staff Lore's magic** (2026-12-25): its bonus did nothing for magic, as 1.14d has the mastery's stat and never reads it; the engine's 0616 does.

**Checked** on the Windows build under Wine: Arcane Form at rank 21 with a staff: 25 bolts of 362 to 470 by a trace, where its text says 357 to 470; standing, striking and walking to 8 sides;
in a crowd in the Caves, where it struck on every side and the kills made it longer; his own colours back as it ends, and its minute counted on the button. The 40 % less damage was
not measured, nor was it seen in medium or heavy armour. Enchantment at rank 21 in a crowd in the Caves: the staff's twelve charges spent one at a time, each a Bone Spirit, and none after the last;
with other spells put in its place in a test build, sixteen of them cast themselves and Phasing, Golem and Town Portal didn't, nor Mana Shield while it was up, and hits taken by Mana Shield
counted. Jester's Gambit: fifteen of its spells cast one after another in a test build, to 8 sides in a field, all seen (Apocalypse with no one there to strike). As it is packed: four casts took a staff from 12 charges to none, and a fifth did nothing. Doom Serpents by a trace at rank 21 with a staff: bites from 66, where its text says 57 to 252 (several in one frame are one number in the
trace, up to 999); loosed to 8 sides in a field, at a crowd in the Caves, and through the Cathedral's arches. Familiar goes with him by Teleport and down the stairs. Familiar by a trace at rank 21 with a staff: 57 strikes of 3 to 684, where its text says 1 to 684; a new one in place of the old; against a
stunned skeleton in a field and a crowd in the Caves. Void Rift by a trace at rank 21 with a staff: 142 to 166 for each second and 565 to 661 as it closes, where its text says 562 to 661; by
another of where the monsters stood, in the Caves with its damage turned down: from up to 7 sub-tiles off to 2 to 4 within 15 frames, those over the lava left where they were; opened to 8 sides of him.
Sentinel by a trace at rank 21 with a staff: 34 balls of 198 to 245, where its text says 197 to 245; raised to 8 sides of him; a new one
taking the old one's place; one fading once its balls were spent; a crowd in the Caves, and shots through the Cathedral's arches. Firebat Swarm by a trace at rank 21 with a staff: 100 bolts of 83 to 130, where its text says 81 to 129; five bats at most, the oldest
falling for a sixth; one falling once its bolts were spent; crowds in the Caves and the Cathedral, on every side of him. That test found that pets of every kind saw only enemies
one step away in the 64-bit engine: fixed in Iblis-64 (0065), and the Golem was seen going from one enemy to the next in the Caves (not compared with how it did before). Mind Mace by a trace at rank 20: 107 to 121 a blow with a staff and 56 to 60 without; its spiral cast to 16 sides; a crowd in the
Caves; stopped by a wall in the Catacombs. Identify on a ring and an amulet dropped unidentified: both identified by one cast at rank 20. Staff Lore by a trace at rank 20: Magma
Spit's burst 72 to 105 with a staff and 35 to 51 without, for 66 % of its mana with it. Magma Spit by a trace: every ball down on the place aimed at, 16 sides round him; three monsters struck at
once in the Caves; stopped by a wall beside him in the Cathedral and the Catacombs, with its pool there. On a dummy that resists fire, a throw at rank 20 did 38 to 52 at once and
about 58 over its pool's three seconds. Not checked: other players, bosses, the sounds by ear, Identify at the ranks between, Staff Lore on lightning.

## The Monk's skills, one at a time (from 2026-12-25)

A palm's blow takes the damage of his wraps whatever he holds, as the owner settled on 2026-12-22 (the engine's 0620), with his Strength, Dexterity and Open Hand in it; a unique whose bare
hands do double does so for a palm too. The skills are in native/src/darkening_monk.cpp.

- **Open Hand** (Fists, level 1; in since 2026-12-25: a passive, with no picture to show first): Hellfire's Monk, further. In Hellfire he has twice his level more armour without body armour
  and strikes best with a staff or bare hands (devilution's `CalcPlrItemVals`). With a staff or nothing in his hands: 20 % more damage and 6 more a rank, and 14 % more attack speed at the
  first rank, 35 at 20. Without body armour: half his level more defence for each rank (900 at rank 20 and level 90). Hellfire's half share for medium armour is left out. The numbers
  are Claude's.
- **Sweeping Palm** (Fists, level 1; in since 2026-12-25, after the owner had seen its previews and said to continue): his attack with whatever he holds, by which his open hand takes
  in every enemy in the half circle before him, five sub-tiles out. The wraps' damage, 12 % more a rank after the first; 10 % surer to hit and 5 more a rank; what it hits moves and strikes
  slower for three seconds, by 24 % at the first rank and 45 at 20. 3 mana. The sweep on the floor is drawn by the pack (`sweep_arc`), sixteen sides, under everyone. The numbers are Claude's.

- **Storm Palm** (Fists, level 6, after Sweeping Palm; in since 2026-12-25, after the owner had seen its previews and said to continue): the Storm Demons' way of striking (devilution's
  `M_DoAttack`: a second blow four Diablo ticks after the first, harder). One enemy struck twice in one motion with the wraps' damage: the first blow 10 % more a rank after the first, the second
  100 % and 15 more a rank, and with lightning in it, 1 to 18 at the first rank and 1 to 203 at 20, seen on him as the Storm Demons' own (`thinlght`). If the first blow kills, the second goes to
  who is beside him. 15 % surer to hit and 5 more a rank; 4 mana. Where the Storm Demons' second blow is less sure to hit, his isn't. The design's sure critical on a marked enemy comes with
  Search's marks, which aren't built. The numbers are Claude's.
- **Gloom Rush** (Fists, level 6, after Open Hand; in since 2026-12-25, after the owner had seen its previews and said to continue): the Gloom bats' rush at one far off
  (devilution's `MAI_Bat`, `MIS_RHINO`), made of Diablo II's Charge: he runs at an enemy in a clear line, his images behind him, and strikes it with his palm. The bats' rush does no harm of its own
  and throws nobody back (`MissToMonst` leaves the Glooms out of both), so his throws nobody back either; the blow is the design's. The wraps' damage whatever he holds (Iblis-Engine 0621), 50 % more
  and 15 more a rank; 20 % surer to hit and 10 more a rank; 6 mana; the bats' own cry (`bata1`). At an enemy already beside him it is his ordinary attack, as Diablo II's Charge is. It has the square
  and the row of Flurry, which became part of Storm Palm (the row keeps its first name, as Unseen's does), so Cyclone Palm asks for it. The numbers are Claude's.
- **Acid Touch** (Fists, level 12, after Storm Palm; in since 2026-12-25, after the owner had seen its previews and said to continue): the Acid Beasts' acid. His palm, with the wraps' damage and 10 %
  more a rank after the first, poisons for four seconds: 25 to 37 at the first rank, 712 to 784 at 20; and meanwhile
  eats 20 % of the enemy's defence and one more a rank. One that dies with the acid on it, of the blow, the poison or anything else, bursts into a pool, as the
  Acid Beasts do as they die (devilution's `M2MStartKill`, `MIS_ACIDPUD`; Iblis-Engine 0622's `DeathMissile`). The pool reaches three sub-tiles, lies for four seconds and poisons who stands in it as the palm
  does; those don't burst for it, so it doesn't run through a whole crowd by itself. Diablo's puddle does a little harm at every tick and lies for two seconds or more, by the beast. 15 % surer to hit and 5 more a rank; 5 mana.
  The pool is the puddle's shape, larger (`magma_pool`'s drawing), in greens. Bursting Palm, which the first design made part of it, is a skill of its own
  in the trees of 2026-12-25. The numbers are Claude's.
- **Cyclone Palm** (Fists, level 18, after Gloom Rush; in since 2026-12-26, after the owner had seen its previews and said to continue): Void Rift's pull about himself, after Diablo III's Cyclone
  Strike. All within eight sub-tiles, one more every four ranks (13 at 20), are drawn to him a sub-tile a frame, slowed by 60 % meanwhile, and half a second on his palm strikes everyone within six: the wraps'
  damage, 30 % more and 12 more a rank; 15 % surer to hit and 5 more a rank; 10 mana. As with the Rift, only what he has a clear line to comes, bodies and barrels stand in the way, and uniques, champions and
  bosses are slowed and not drawn, though the palm strikes them. The wind on the floor and the ring of the blow are drawn by the pack (`cyclone`), under everyone. The design's drawing of marked enemies
  from much farther comes with Search's marks. The numbers are Claude's.
- **Bursting Palm** (Fists, level 18, after Acid Touch; in since 2026-12-26, after the owner had seen its previews and said to continue): Diablo III's Exploding Palm. One blow with the wraps'
  damage, 20 % more and 10 more a rank, that leaves its mark for five seconds: it bleeds 40 points and 40 more a rank in all (Diablo II's open wounds, half on uniques, champions and players), and if it dies
  meanwhile, of the blow, the bleeding or anything else, it bursts: 40 % of its most life and 2 more a rank, physical, on every enemy within five sub-tiles (Iblis-Engine 0622 and 0623). Where Acid
  Touch's pool is a fixed poison, this grows with the monsters. Those the burst kills don't burst for it, unless they had the mark. 15 % surer to hit and 5 more a rank; 8 mana. The blood is Diablo's own burst of
  it (`blodbur0`) at twice its size, drawn under everyone so that it never covers him (the owner, of the Warrior's: "blood overlaps his body, looks bad"), with a ring on the floor as wide as it
  reaches. The numbers are Claude's.
- **Spirit of the Order** (Fists, level 24, after Staff Sweep; in since 2026-12-26, after the owner had seen its previews and said yes): Diablo III's Mystic Ally. A monk of his order comes where he
  points and fights beside him, 22 seconds at the first rank and 60 at 20; one at a time, a new one in place of the old. He is the Monk's own sprites, lightly clad and with a staff, drawn as pale green light
  (Iblis-Engine 0619), and thins out to nothing when his time is up or he falls. Valkyrie's summoning with an end to it (the engine's do 173) and the golems' mind, so he follows the Monk and comes to him when left
  behind. 250 life at the first rank and 2150 at 20; 15 to 25 a blow and 157 to 262, with Diablo II's 5 % of critical hits for a summon; 20 % more defence and 30 more attack a rank; 24 % of each resistance
  growing toward 75; 20 mana and 1 more a rank. The numbers are Claude's.
- **Staff Sweep** (Fists, level 12, nothing first; in since 2026-12-27, a passive): Hellfire's Monk with a staff strikes those to the right and the left of the one he aims at as well
  (devilution's `PM_DoAttack`). His plain attack's swing does here (Iblis-Engine 0624): the nearest enemy to each side that the staff reaches, for 40 % of what the staff does and 3 more a rank (97 at 20), each
  rolled to hit for itself. Never one behind him, and not with bare hands or another weapon. It is the first skill with no row in 1.0's tables: `spell_pack.py` makes one for this version alone
  (`NEW_ROWS`), as the other new skills will need. The numbers are Claude's.
- **The bite of the Doom Serpents** (2026-12-25): its flash and its sound were never sent to the player's screen, as Storm Palm's lightning wasn't at first (a burst's row has no `ClientSend`); now they are.

- **Epiphany** (Fists, level 30, after Cyclone Palm; in since 2026-12-28, after the owner had seen its preview and said yes): Diablo III's. For 15 seconds and half a one more a rank (25 at
  20) whoever he strikes he is beside at once, from up to ten squares off with no wall between (the state's `DashStrikes`, Iblis-Engine 0625), by his plain attack and by the palms with a blow's reach (Storm,
  Acid, Bursting; not Sweeping or Cyclone, which are about himself); and each blow that lands gives back 4 mana and one more every two ranks (14 at 20), once however many it strikes, and Storm Palm's second again. 25 mana; 60 seconds between uses. A ribbon of golden light lies on the floor where he passed, under everyone, for half
  a second (`dash_glow`, drawn by the pack); Diablo II's sign of a mana shrine is over him while it lasts. The numbers are Claude's.

- **Serenity** (Prayer, level 24, after the Magi; in since 2026-12-28, after the owner had seen its preview and said to continue): Diablo III's. For two seconds and a tenth of one more a rank (3.8 at 20)
  no hit takes life or mana from him, chills, stuns, poisons, staggers or throws him back (Iblis-Engine 0626's `state_unharmed`) and no curse takes; what poison, cold, stun, open wounds and curses are on him end
  at once, and he heals 10 % of his life and 1 more a rank (29 at 20). He is free to walk and fight meanwhile, drawn as warm golden light (0619's ramp). 20 mana; 30 seconds between uses. The numbers are Claude's.

- **Resurrect** (Prayer, level 18, after Heal Other; in since 2026-12-28, after the owner had seen its preview and said to continue): Diablo's (devilution's `AddResurrect`, `DoResurrect`: a dead player
  back where he fell, with 10 life and no mana). The dead player nearest where he points, within ten squares of it, who hasn't pressed Escape yet, stands up there (Iblis-Engine 0628) with 25 % of his life and mana and 3 more a rank
  (82 at 20). What he left with his body is his again, and nothing harms him for two seconds. A hardcore player stays dead. With no player there, his own dead mercenary comes back to him with as much life, which Diablo has not: so it is of
  use alone too. With no one at all it says so and costs nothing. 20 mana, as Diablo's. A column of golden light comes down a sub-tile behind who rises, so he is drawn over it (`raise_beam`, drawn by the pack after Diablo's `ressur1`, which is a hard
  white stripe over him); Diablo's sound (`resur`) and icon. The numbers, the two seconds and the mercenary are Claude's.

- **Bell of Light** (Prayer, level 30, after Bone Spirit; in since 2026-12-28, after the owner had seen its preview and said to continue): Diablo III's Wave of Light. A great bell of light comes down where he points, four
  to five squares from him, and as it lands, half a second on, its toll strikes every enemy within three squares and throws it back: 90 to 120 magic damage at the first rank and 644 to 750 at 20. 15 mana and 1 more a rank (34 at 20); a
  second between casts. It falls before a wall or whatever else stops a missile, not beyond it (as Void Rift opens); stopped right by him it comes down behind him, so it never hangs over him. The bell and the two rings of its
  toll are drawn by the pack (`light_bell`, `bell_ring`), and so is its sound made (`tools/toll.py`): neither game has a bell's. The numbers are Claude's.

- **Weird Blessing, Gloomy Blessing and Quiet Blessing** (Shrines, levels 1, 1 and 6; in since 2026-12-28, after the owner had seen their preview and said to continue): auras like the Paladin's, on Diablo II's own
  code (Might's and Defiance's rows), one at a time as his right skill, for him and his party: 20 % more damage and 5 a rank, 35 % more defense and 5 a rank, 8 % more life and 1 a rank. Their reach is Might's (36 yards at 20), they cost no
  mana, and as with any aura of Diablo II's his party has nothing of them in town. Each has a sign of its own standing behind everyone who has it, never over him: the auras Blizzard first drew for the Paladin and cut (`Extra\AuraDefiance`,
  a red blaze, for damage; `Extra\AuraReflection`, blue glass, for defense; `Extra\AuraInspiration`, green glass, for life), in place of signs of Claude's (owner, 2026-12-28: cut graphics first). Heard as Diablo's shrines are (`IS_MAGIC`). In the trees' packs a skill now has its name on Diablo II's character sheet too, where it said "an evil force".

- **Hidden Paths** (Shrines, level 12, after Town Portal; in since 2026-12-28; the owner, of its preview: "I love it"): what Diablo's Secluded Shrine does for a whole level, around him: the squares
  within 20 of him, and 2 more a rank (58 at 20), open on his map through every wall, outward from him in under a second. 15 mana. His own map only, and it stays, as what he has walked past does (it is kept with his other maps).
  Seen as he casts: runes Blizzard drew for a lightning cast and never used, rising behind him (`Extra\LightningCastRunesBack`); the white smoke is Hellfire's own Monk casting. In places with Diablo's map (his dungeons and
  Hellfire's). The numbers are Claude's. It needs Iblis-Engine 0629.

- **Holy Blessing** (Shrines, level 12, after Quiet Blessing; in since 2026-12-28, after the owner had seen its preview and said to continue): Diablo's Holy Shrine casts Phasing on who touches it. An aura of the Monk's
  alone, costing no mana: when a blow leaves him below a third of his life, 20 % of the time and 2 more a rank (58 % at 20) he blinks up to nine squares away, from the enemies about him, once in 8 seconds at most. He never lands right beside
  where he was, nor beside stairs, which would take him. It does nothing against the blow itself. All of its looks are Blizzard's, cut: the pale gold ring behind him (`Extra\AuraResistLightning`), the same closing round him as he lands
  (`Extra\AuraResistLightningCast`), and the burst of light left where he stood (missiles `Extra\FamiliarFade`). The numbers but the design's chance and rest are Claude's. It needs Iblis-Engine 0630 and 0631.

- **Cryptic Blessing** (Shrines, level 18, after Weird Blessing; in since 2026-12-28, after the owner had seen its preview: "I like it, continue"): Diablo's Cryptic Shrine casts Nova. An aura of the Monk's alone, costing no
  mana: every 3 seconds a ring of lightning goes out from him, for two thirds of what the Sorcerer's Nova does at the same rank (1 to 13 at the first, 87 to 126 at 20). It waits while no enemy is within its reach (11 sub-tiles, Claude's
  addition), so it is quiet in town and between fights. Its looks are Blizzard's, cut: the jagged blue ring behind him (`Extra\AuraResistCold`) and the nova itself (missiles `NovaBlue`, 32 directions). Heard as Diablo's Nova.

- **Spooky Blessing** (Shrines, level 24, after Holy Blessing; in since 2026-12-28, after the owner had seen its preview: "Nice continue"): Diablo's Spooky Shrine heals every player but the one who touches it. An aura
  that heals his party, their mercenaries and pets, never himself, costing no mana: 2 % of their life every 2 seconds at the first rank and 7 % at 20 (told as 10 % to 35 % in 10 seconds, so that each rank shows). Its reach is its sisters'
  (36 yards at 20); none in town. Its looks are Blizzard's, cut: gold glass behind him (`Extra\AuraAbsorb`), and green wisps rising behind whoever is being healed (`Extra\CurseEffectGreen`). It needs Iblis-Engine 0632.

- **Murphy's Curse** (Shrines, level 30, after Cryptic Blessing; in since 2026-12-28, after the owner had seen its preview: "Yes continue"): Hellfire's Murphy's Shrine breaks an item or takes gold one time in three. An
  aura that turns the luck of the enemies near him, costing no mana: 5 in 100 of their hits that would have landed miss, 1 more a rank (24 at 20); they drop 25 % more gold, 5 more a rank (120 at 20), whoever kills them; and each second
  each may stumble, held for half a second (5 % at the first rank, 15 % at 20; Diablo II's stun; never a unique one). Its reach is 12 sub-tiles and 1 more a rank (about 20 yards at 20). Its looks are Blizzard's, cut: a red web on the floor under him
  (`Extra\EvilAura`) and red flecks circling at the feet of the cursed (`Extra\AMRedSpellSections`). The stumble's numbers and the reach are Claude's. It needs Iblis-Engine 0632 and 0633.

**Checked** on the Linux build (2026-12-28), Murphy's Curse at rank 20, by throwaway builds that logged the rolls: a chance to hit of 27 % became 21 and 14 became 11; every monster killed under it dropped 2.2 times its gold (8 of them), one
killed without it its own; 1 to 3 of 14 to 24 stumble in a second. The second of two players over TCP/IP on one computer sees the signs, and neither player is cursed. Its text and icon. Not checked: arrows, other ranks, hostile players, its
sound, the Windows build.

- **King's Guard** (Blood Crown, level 1; in since 2026-12-28, after the owner had seen its preview: "Continue"): the Skeleton King's own soldiers, raised from corpses as the Necromancer's skeletons are (Diablo II's
  Raise Skeleton, its pet AI and its animation of the corpse bursting). One at the first rank, two at 4, three at 8, four at 12 and five at 16; one more takes the place of the oldest. A guard is Diablo's Skeleton Captain with sword and shield,
  his red bones made white so that he isn't taken for one of the captains he fights, and he climbs out of the ground with Diablo's own picture for it. Around him is the light Blizzard drew where the dead are raised, and cut (`Extra\RaiseDead`).
  At rank 20 a guard has 344 life in Normal (84 at the start in Hell, where this makes 722), 305 defense and attack rating, and deals 142 to 149; mana 8, 1 more a rank. The numbers are Claude's: fewer men than the Necromancer's, each stouter. A
  fallen guard leaves nothing to raise again.

- **Oath of Service** (Blood Crown, level 6, after King's Guard; in since 2026-12-28, a passive with nothing of its own to see): his dead have 15 % more life and damage at the first rank and 130 % at the twentieth, times what they have
  already. It is read as one is raised, as Diablo II's Skeleton Mastery is, so a new rank helps the next one raised. Every skill of his that raises the dead takes it from `OATH` in tools/spell_pack.py; King's Guard's text counts it in.

- **Fallen Knight** (Blood Crown, level 18, after Oath of Service; in since 2026-12-28, after the owner had seen its preview: "Continue"): one of the knights who fell with Lachdanan, raised from a corpse as a guard
  is, one at a time. He is Diablo's black knight, the gold of his armour silver so that he isn't taken for one he fights. The black knights die in fire, and he stands up out of it: their death played backwards, burning blue. Behind him is the star
  over a ring that Blizzard drew for a necromancer's spell, and cut (`Extra\NecroMindCast`). At rank 20 in Normal, without the oath, he has 1440 life (300 at the first rank; 630 in Hell), 405 defense and attack rating, and deals 376 to 415;
  mana 20, 1 more a rank. The numbers are Claude's, for the design's "about four guards". Needs Iblis-Engine 0634, with which the guards too climb out of the ground from the first picture of it.

- **The Mad King** (Blood Crown, level 30, after Fallen Knight; in since 2026-12-28, after the owner had seen its preview: "Yes"): Leoric himself, Diablo's Skeleton King in his own colours, stands up where he is called:
  he falls apart as he dies, and here that is played backwards, in the fire Blizzard drew for a greater mummy's spell, and cut (`Extra\GreaterMummyCast`). He stays 20 seconds and 1 more a rank (39 at 20), and can be called again 90 after he was called.
  With an enemy near he raises guards out of the bare ground, one every 4 seconds, 2 at once and 1 more every 7 ranks (4 at 14), each a King's Guard of the skill's own rank, counted apart from the Warrior's; when his time is up they fall with him. At
  rank 20 in Normal, without the oath, he has 3840 life (800 at the first rank; 1700 in Hell) and deals 678 to 756; mana 40, 1 more a rank. The numbers are Claude's. Oath of Service counts for him and for them. It needs Iblis-Engine 0635.

- **Rout** (Arms, level 12, after Cleaver Frenzy; in since 2026-12-28, after the owner had seen its preview: "Yes continue"): Diablo's Fallen run when one of them dies. A passive: 20 % of the time and 2 more a rank (58 at 20),
  a kill of his, or of one of his dead, frightens the enemies within four squares of whoever died, for 2 seconds, 5 at rank 20. The fear is Diablo II's Terror, with its sign, so whom Terror can't frighten isn't. Over the dead stand the rays that
  Blizzard drew for a warcry's curse, and cut (`Extra\BattleCryCurse`).
- **Iron Skin** (Bulwark, level 6, after Item Repair; in since 2026-12-28, a passive with nothing to see): Hellfire's cut Barbarian's hide. Diablo II's Iron Skin, 30 % more defense and 10 more a rank (220 at 20), and 5 % to fire, cold, lightning and
  poison resistance, 1 more a rank (24 at 20).

- **Headsman's Blow** (Arms, level 24, after Sunder; in since 2026-12-28, after the owner had seen its preview: "Continue"): one blow, Diablo II's Bash without its throwing back, for 60 % more damage and 12 more a rank (288 at
  20) and 28 % more attack rating, 8 more a rank; mana 10. It does twice its damage to an enemy with less than a quarter of its life left. The design left out bosses; champions and uniques are left out too, as the engine tells a behaviour of the
  great ones together. Over whom the doubled blow finds stands a red streak that Blizzard drew for something's death, and cut: it lies among the missiles (`Extra\DeathMissile`), so the pack, made from the player's own files, puts a copy where
  an overlay is looked for. A unit shows one sign a frame: when the blow kills and Rout answers, Rout's rays give way to the streak.

- **Rallying Yell** (Blood Crown, level 1; built 2026-12-28, in since the owner saw it: "Continue"): the Fallen's cry, with a Fallen One's own sound. He and his allies within 12 sub-tiles (22 at rank 20), players of his
  party, mercenaries and pets, get back 3 % of their life (12 at 20) and strike 10 % faster (30 at 20) for 12 seconds; mana 8, five seconds' rest, as he could otherwise heal without end. The ring that closes on each is the one Blizzard drew for
  Fanaticism's taking hold, and cut (`Extra\AuraFanaticCast`).
- **Warlord's Due** (Blood Crown, level 24, after Blood Star; built 2026-12-28, in since the owner saw it: "Continue"): he pays 15 % of his full life, never the last point, and for ten seconds he and his dead (King's Guard, Fallen Knight, The Mad King and
  his court, within 40 sub-tiles; a party's other Warrior's too) do 40 % more damage, 135 at rank 20, added to what they have; mana 5. Red wisps over each, a curse's that Blizzard drew among the missiles, and cut (`Extra\CurseEffectRed`).

**Checked** on the Linux build (2026-12-28), both at rank 20, by traces in a throwaway build. Rallying Yell: attack rate 100 to 130 on him and each of five guards; of two players in a party over TCP/IP on one computer, the second's yell healed them both, him from
1450 to 2411 of 8000, and both see the rings. Warlord's Due: 8000 life to 6800, damage 0 to 135 % on him and 435 to 570 on each of five guards, the wisps gone after ten seconds. Their texts and icons. Not checked: a mercenary, other ranks, Warlord's Due with
the knight, Leoric or a second player, sounds, the Windows build.

**Checked** on the Linux build (2026-12-28), Headsman's Blow at rank 20, by a trace of each blow in a throwaway build on black knights given more life for it: 24 to 48 damage a blow, some near twice that (critical, by the look of it), from 3 to 6 with 200 strength; below a quarter the life they lost
was twice the blow's, less what they take off every blow. On an ordinary black knight the streak stands over his head as the blow kills him. Rout goes off on his own kills. The second of two players over TCP/IP on one computer strikes with it. Its
text and icon. Not checked: the streak on another player's screen, champions, uniques and bosses, other ranks, its sound, the Windows build.

- **Arrow Trap** (Traps, level 1; built 2026-12-28, in since the owner saw it with its smaller arrows: "Continue"): she lays the dungeon's own pressure plate (Diablo's
  `prsrplt1`, three shades lighter so it shows on dark floors) where she points, or on this side of a wall in the way. It shoots the nearest enemy within 20 sub-tiles that nothing hides, one arrow every 12 frames, and is pressed
  down as it does: 5 arrows at rank 1, 15 at 20, then it is gone. It waits 30 seconds at most. An arrow does 3 to 6, and 2 to 3 more a rank. Its first hit gives her a trap point. 5 mana, two seconds between traps. The arrow is
  Diablo's at its own size, its shaft lighter so it can be followed (it was Deadeye's, twice the size; the owner, 2026-12-28: "Arrows way too big"); the click and the arrow's sounds are Diablo's.

**Checked** on the Linux build (2026-12-28). At rank 20, by traces in a throwaway build: 12 hits of 53 to 84 (the text says 41 to 63; the test Rogue's high stats are likely the rest, not traced), and one trap point from the plate, on its first hit; at rank 1, hits of 3 and 5. It killed black
knights and went when its arrows were spent. Aimed past a wall, it lies on the near side. A guest Rogue's plates and arrows show on her screen and the host's, and a spent plate goes from both. Its text and icon. Not checked: sounds,
the Windows build, a plate left the full 30 seconds, other ranks.

- **Bone Arrow** (Marksman, level 1; built 2026-12-28, in since the owner saw it: "Continue", 2026-12-29): one arrow at the weapon's damage and 10 % more, 105 at rank 20, that
  passes over 10 % of what it hits' defense, 48 at rank 20 (Iblis-Engine 0636's `DefenseIgnored`; in full on bosses and players too). 2 mana, 6.7 at rank 20. The arrow is a spike of bone Blizzard drew
  for a great Spike Fiend and cut, at 7/10 of its size, about as long as Diablo's arrow; it breaks up in what it hits, a bone shield's cut end at 6/10.

**Checked** on the Linux build (2026-12-28). By traces in a throwaway build: a black knight's defense of 183 counted as 165 at rank 1 and 96 at rank 20, and a weak Rogue's chance to hit was 35 % and 48 %. A guest Rogue's
arrows break up on both players' screens. Its text and icon. Not checked: its damage in numbers, a crossbow, bosses, sounds, the Windows build.

- **Fall Back** (Marksman, level 12; built 2026-12-29, in since the owner saw it: "Continue", 2026-12-29): one arrow at the weapon's damage, 5 % more a rank, 95 at 20, and she leaps back
  four squares from the spot she shoots at, or as far as there is room, facing it (Iblis-Engine 0637), at every shot. 5 mana, two seconds between uses. Where she leaves the ground is the cloud Blizzard drew for a jump and cut,
  at 7/10 of its size. She is drawn in her own step with a foot in the air (Iblis-Engine 0638's `knockbackArt`; `BASH` in tools/player_sprites.py), since Diablo's struck pose turns her aside; so she is too when a blow throws her back.

**Checked** on the Linux build (2026-12-29), at rank 20. By traces: 7 to 8 sub-tiles back where there was room, 1 before a torch stand. She lands standing, facing what she shot at. A guest Rogue's leap ends at the same spot on both players'
screens. Its text and icon. Not checked: its damage in numbers, a crossbow, being thrown back by a monster, sounds, the Windows build, other ranks.

- **Quick Cut** (Shadows, level 1; built 2026-12-29, in since the owner saw it: "Continue", 2026-12-29): two cuts at one enemy, about a third of a second apart. Each does 75 % of a
  plain blow at rank 1, 5 % more a rank, 170 at 20: `QuickCut` in native/src/darkening_warrior.cpp scales the blow itself, since Diablo II's own damage bonus adds to strength's and came out at about 114 % for 170.
  Attack rating 15 % more at rank 1, 110 at 20. 2 mana. Each cut that lands shows a small glint, the hit Blizzard drew for a curse and cut, at 45 % of its size.

**Checked** on the Linux build (2026-12-29). By traces in a throwaway build: two cuts 8 frames apart, a round in about 22; the share applied was 75 at rank 1 and 170 at rank 20. Mean damage over few blows: 12.7 a cut
against 15.2 a plain blow at rank 1, 40.4 against 30.7 at rank 20. It kills black knights. A guest Rogue's cuts, their glints and the blood show on both players' screens. Its text and icon. Not checked: a dagger or an axe, a shield,
other ranks, hostile players, sounds, the Windows build.

- **Venom Edge** (Shadows, level 6; built 2026-12-29, in since the owner saw it: "Continue", 2026-12-29): for 30 seconds each melee blow of hers that lands poisons too, over four
  seconds: 10 points at rank 1, 100 at 10, 300 at 20 (`VenomEdge` in native/src/darkening_warrior.cpp, with Iblis-Engine 0639's `WornPoison`). Diablo II's rules hold: a new dose takes the old one's place, it doesn't add
  to it. 8 mana, with a melee weapon in hand; arrows and traps don't carry it. It doesn't end her Invisibility. She raises her blade, holds it up and lowers it (her swing's first drawings; `BASH` in tools/player_sprites.py),
  since Diablo's magic pose has a blue flash. Three pictures Blizzard drew and cut: a ring of green lights that closes on her as she casts, a thin haze on the floor about her while it lasts (the end of a cloud of poison gas, half its size), and
  drops that fly from the wound, half size too; a quick cut shows its own glint instead. The puff and the green are Diablo II's own poison.

**Checked** on the Linux build (2026-12-29). By traces in a throwaway build: 300 points over 100 frames at rank 20, 10 at rank 1, 30 % of it on a mummy that resists 70 %. One cut at rank 20 and the poison after it killed a
black knight. Quick Cut carries it. With the venom on she changed to a bow, and her arrows killed a knight unpoisoned; it can't be cast with a bow. The haze is gone when the time is up. A guest Rogue's pose, ring, poison and kill show on both players'
screens. Its text and icon. Not checked: that it leaves her unseen, traps, a weapon with poison of its own, hostile players, sounds, the Windows build.

- **Backstab** (Shadows, level 12, a passive; in 2026-12-29 with no preview, since it brings no picture of its own): a melee blow at an enemy that has its back to her, within 67 degrees of straight behind it, does 50 % more damage at
  rank 1 and 10 more a rank, 240 at 20. So does her first within three seconds of being Invisible, whichever way the enemy faces: her Invisibility ends as one within reach sees her, so "while Invisible" alone would never come
  true (Claude's reading of the design). Quick Cut's second cut counts with its first. Arrows and traps don't. A kill with one earns a trap point, with or without Trap Disarm; one left to her venom doesn't.
  The struck enemy shows Diablo II's own gold sign of a harder blow, as for the Warrior's Arsenal, in place of Quick Cut's glint or the venom's drops. `Backstab` in native/src/darkening_warrior.cpp, Iblis-Engine 0640.

**Checked** on the Linux build (2026-12-29), at rank 20. By traces in throwaway builds: no blow at a knight or zombie facing her counted; her first out of Invisibility did and the next nine didn't; one at a zombie that was fighting
another player did, killed it and gave a point, whose light both players saw. The sign on a struck knight, its text and icon. Not checked: the damage in numbers, other ranks, Quick Cut out of Invisibility, fleeing enemies, hostile
players, the Windows build.

- **Fade** (Shadows, level 18; built 2026-12-29, in since the owner saw it: "Yes", 2026-12-29): she is gone in a puff of smoke and back towards where it was cast, up to 6 squares off at rank 1 and 12 at 20.
  Never past what she sees: a wall or a pillar in the way stops her before it (Iblis-Engine 0642's `SkillSight`). 12 mana, nothing between uses. It doesn't end her Invisibility. The smoke, where she was and behind her where she is, Blizzard drew for a
  fire and cut (`Extra\FireSmoke`, a third bigger). She takes a step into it, in her walk's drawings, for Diablo's magic pose has a blue flash. `FadeCast` in native/src/darkening_warrior.cpp.

**Checked** on the Linux build (2026-12-29). By traces: at most 12 sub-tiles, 6 squares, at rank 1 and 23 of 24 at rank 20, and short of the walls and a pillar she cast it past. She gets out from among black knights, who come after her
again. Invisible, she stays so. A guest Rogue's fades, the smoke and where she lands show on both players' screens. Its text and icon. Not checked: with a bow in hand, doors, stairs, other ranks, sounds, the Windows build.

- **Succubus' Kiss** (Shadows, level 18, a passive; in 2026-12-29 with no preview, since it brings no picture of its own): each melee blow of hers that lands gives her 4 % of its physical damage as life at rank 1, 14 at 20, by Diablo II's
  own rules (Iblis-Engine 0643's `WornLeech`): half as much in Nightmare and a third in Hell, and less again by what the monster lets itself be drained. Arrows and traps give nothing, nor does her venom. Diablo II's red wisp shows on her as she drinks.
  `SuccubusKiss` in native/src/darkening_warrior.cpp.

**Checked** on the Linux build (2026-12-29). By traces in a throwaway build: 14 % on every melee blow at rank 20, 4 at rank 1, none on arrows. Its text and icon. Not checked: Nightmare and Hell, other ranks, with an item that steals life,
the second of two players, the Windows build.

- **Bat Dance** (Shadows, level 24, after Backstab; built 2026-12-29, in since the owner saw it: "Continue", 2026-12-29): a strike with the blade for 60 % more damage at rank 1 and 250 at 20, attack bonus 15 % to 110, and she springs three squares (6 sub-tiles) away, whether
  or not it lands (Iblis-Engine 0644's `SpringBack`). Straight back where there is room, else to a side; ringed by enemies she stays, or gets a step. 5 mana, nothing between uses. The puff of dust where she leaves the ground is Blizzard's, cut
  (missile `DustCloud01`, made smaller).

**Checked** on the Linux build (2026-12-29). By traces in a throwaway build: 6 sub-tiles back from black knights where there was room, a diagonal with one behind her, a step or none in a ring of them. A guest Rogue's strikes, leaps and dust show on
both players' screens. Its text and icon. Not checked: the damage in numbers, other ranks, a miss, hostile players, sounds, the Windows build.

- **Thousand Cuts** (Shadows, level 30, after Fade; built 2026-12-29, in since the owner saw it: "Continue", 2026-12-29): she is beside the enemy she aims at, up to 6 squares off, and cuts it; then past the next one and cuts that, one more for each trap point she held: four
  cuts with three points, more with a cloak (Iblis-Engine 0645's `DashOn` and `DashCharges`). Each does 20 % more damage at rank 1 and 210 at 20, attack bonus 15 % to 110. The points go as the first cut falls; a swing at no one keeps them. She takes the
  nearest she hasn't cut yet, never through a wall or a door, and one alone takes them all. 10 mana in all; no blow staggers her and what is clicked waits until she is done (both Claude's). About 0.4 seconds a cut. A gust of wind is left where she
  was, Blizzard's and cut (`Extra\HolyWind`, half size), and Quick Cut's glint is on each wound (`ThousandCuts` in native/src/darkening_warrior.cpp).

**Checked** on the Linux build (2026-12-29). By traces in a throwaway build: with four points given to her, five cuts ten frames apart on five of six black knights, on five of eight in a tight crowd, and all five on one alone; mana for the first cut
only; clicks on bare floor don't break it. With three real points, from an arrow trap, four cuts and no point left, then one cut a use. A guest Rogue's dashes and cuts show on both players' screens. Its text and icon. Not checked: the damage in numbers,
other ranks, bosses, hostile players (she goes on to monsters alone), with Venom Edge on, sounds, the Windows build.

**Checked** on the Linux build (2026-12-28), Rout at rank 20 among captains, who never run by themselves, set round him by a throwaway build: they ran when some of them died, others stood when it didn't come. All the kills were Leoric's and his
guards'. The second of two players over TCP/IP on one computer has it, and the first sees them run. Iron Skin at rank 20: defense 160 from 200 dexterity's 50, and 24 to each of the four. Their texts and icons. Not checked: the chance counted, other ranks, hostile players, sounds, the Windows build.

**Checked** on the Linux build (2026-12-28), The Mad King at rank 20 with the oath at 20, in Cathedral level 4, among captains and black knights set round him by a throwaway build: he rises, kills, and raised four guards in his 39 seconds, one of them
after another had fallen, with at most three out at once; they fell with him; it can't be cast again until the 90 seconds have passed (tried once, at 51 left). He has 8832 life as he is made, as the text says. The second of two players over TCP/IP on
one computer calls him, and both see him and the first guard he raises; that player's button goes red but shows no seconds. Its text, icon and counts in the corner. Not checked: four guards at once, other ranks, his being killed before his time,
Nightmare and Hell, its sounds, the Windows build.

**Checked** on the Linux build (2026-12-28), Fallen Knight at rank 20 with the oath at 20, in Cathedral level 4, over corpses laid out by a throwaway build: he rises whole, 3312 life and 348 % more damage as he is made, as the text says; he
kills black knights and skeletons. The second of two players over TCP/IP on one computer raises him and both see it. Its text, icon and count in the corner. Not checked: a second one taking the first's place, other ranks, Nightmare and Hell,
its sounds, the Windows build.

**Checked** on the Linux build (2026-12-28), Oath of Service, by a throwaway build that logged each guard as he rose: with both skills at 20 he has 791 life (344 without) and 435 % more damage (133 without), as the text says (326 to 342 a
blow); with both at 1, 46 life (40) and 15 %. Its text and icon. Not checked: a second player, Nightmare and Hell, the Windows build.

**Checked** on the Linux build (2026-12-28), King's Guard at rank 20 in Cathedral level 4, over corpses laid out by a throwaway build: five raised, the count stays at five after a sixth; they kill what comes, five Skeleton Captains and a pack
beyond the wall among them, and follow him; at the first rank a second takes the place of the first. Refused in town. The second of two players over TCP/IP on one computer raises them and both see it. Its text, icon and count in the corner. Not
checked: Nightmare and Hell, a warp to another level, raising a fallen guard (his row forbids it), its sounds, the Windows build.

**Checked** on the Linux build (2026-12-28), Spooky Blessing at rank 20, two players in a party over TCP/IP on one computer: the Warrior healed 560 of 8000 a pulse, from about 1500 to full in 24 seconds, on both screens; the Monk's own life
stayed. Its text and icon. Not checked: mercenaries and pets, other ranks, players not in his party, two Monks with it, its sound, the Windows build.

**Checked** on the Linux build (2026-12-28), Cryptic Blessing: 90 to 123 a hit at rank 20 and 1 to 13 at rank 1 by a throwaway test build, one hit on an enemy a nova, 75 frames between two; pillars and walls stop it; none in town in 25
seconds; the second of two players over TCP/IP on one computer sees the aura and the ring. Its text and icon. Not checked: its sound, two Monks with it, against hostile players, the Windows build.

**Checked** on the Linux build (2026-12-28), Holy Blessing at rank 20: it blinks at 1848 to 2000 of 8000 life when hit, and not at full life; a throwaway test build stepping every second, with two players over TCP/IP on one computer: 246 steps in the
Catacombs and the Caves, none failed, none left the level, neither game ended; the second player sees him, his ring and the light. The screen doesn't go dark. Its text and icon. Not checked: its chance by count, its sound, two Monks with it, the Windows build.

**Checked** on the Linux build (2026-12-28), Hidden Paths in the Cathedral: 20 squares at rank 1 and 58 at rank 20, by the map and the log; with two players over TCP/IP on one computer the caster's map opened and the other's didn't;
its text and icon. Not checked: its sound, the map kept to the next game, the other dungeons, the Windows build.

**Checked** on the Linux build (2026-12-28), the three blessings at rank 20, on his sheet: damage 5-14 to 8-20, defense 315 to 724, life 8000 to 10160, each its own number alone. In a party of two over TCP/IP on one computer, outside
town, on the Warrior's sheet: 1-3 to 2-5, 15 to 34, 8000 to 10160; in town nothing. The signs behind both, their texts and icons. Not checked: their sound, a mercenary, how far they reach, the Windows build.

**Checked** on the Linux build (2026-12-28), Bell of Light at rank 20: 644 to 750 by the text, and 649 to 750 lost by a dummy a toll; four of four struck at once in the Catacombs; a dummy thrown back in the Den's field; before a wall in
the Catacombs, and behind him when something stood in the way in the Butcher's room; its look there, in the Cathedral, the Catacombs and the Caves; its text, icon and arrow. Not checked: its sound in the game (the test machine has no
sound), the second between casts, other players' view of it, the Windows build.

**Checked** on the Linux build (2026-12-28), Resurrect at rank 20: two copies in one TCP/IP game on one computer, each player raised by the other with 82 % of his life, on both screens; the raised Warrior walked and struck.
In single player by a throwaway test build: the weapon in his hand back from his body, and monsters hurt him afterwards. A mercenary back with 221 of 270 life. No one to raise: the message. Its text, icon and arrow. Not checked:
the mana given back when no one is there, the two seconds, a hardcore player, the experience in the body, the Windows build, two computers.

**Checked** on the Linux build (2026-12-28), Serenity at rank 20 in the Catacombs with a Monk made weak: monsters' hits took 9 to 24 life each before and after; while it lasted they were refused and he lost none; poison,
cold, a stun and Amplify Damage put on him by a throwaway test build all ended as he cast; 2320 of 8000 life healed; he walked in it. Its text and square. Not checked: a curse cast at him while it lasts (read in the
code), spells and arrows at him, several players, the Windows build.

**Checked** on the Linux build (2026-12-28), Epiphany at rank 20: to a still target from eight sides, 4 to 16 sub-tiles off, with a staff; he stood beside it each time, and the blow fell. 25 seconds; 14 mana a blow
while it lasted, none after. Its text, square and arrow. Storm, Acid and Bursting Palm dash as the plain attack does, Storm Palm and the plain attack with bare hands too. Not checked: a wall between, other players' view of it, the Windows build.

**Checked** on the Linux build (2026-12-27), Staff Sweep with a staff among still targets at both sides, behind him and past the one he struck: at rank 20, 61 swings, each at two; 40 and 33 of them hit, for 10 to
24 where the blow itself did 10 to 25; at rank 1, 3 to 8 where it did 8 to 19; nothing behind or beyond was hurt; with bare hands 24 blows and none beside. Fallen in the Den's field fell to it. Its text, square
and arrow in the tree. 1.0's pack is the same file for file with and without it. Not checked: the Windows build, several players.

**Checked** on the Windows build under Wine: Spirit of the Order at rank 20: about 65 of his blows on a dummy took 159 to 262, and one 453 (a critical hit); he stood 60 seconds and thinned out; he followed the Monk away from
a fight; he fought in the Caves. Bursting Palm at rank 20: a dummy bled 6.4 a frame, 800 in five seconds; with his wraps off two palms of 11 each and the two bursts (170 of 218, 191 of 245) cleared a
group in the Caves; his blow from around the enemy with bare hands and with a staff. Cyclone Palm at rank 20 by a trace of where each enemy stood: in the Caves five of five struck where two had been within six, in the Catacombs four of four where two
had; gargoyles behind barrels stayed until he had a clear line to them; a dummy lost 1369 to 1618, where the text's numbers make 1366 to 1640 with Beast's Paw's double; to 8 sides with bare hands and with a
staff. Acid Touch at rank 20: a dummy that resists 70 % of poison lost 2.3 a frame, where the text's numbers make 2.1 to 2.4; gargoyles in the Catacombs killed by the blow and,
with his wraps off, by the poison alone, each leaving its pool; two beside one poisoned by it; his blow from around the enemy with bare hands and with a staff. Gloom Rush at rank 20 to 8 sides with bare hands and with a staff; two rushes took 1519 and 1608 from a dummy, where the text's numbers make 1496 to
1796 with Beast's Paw's double; two gargoyles killed by a rush each in the Catacombs; its text in the tree. Storm Palm at rank 20 by a trace: the first blow 631 to 739 and the second 794 to 931, twice that with Beast's Paw; the text's numbers make 626 to
753 and 790 to 950. The lightning to 8 sides with bare hands and a staff in a test build that struck with no enemy there; a crowd in the Caves. Sweeping Palm at rank 20 by a trace: 665 to 792 a blow, where his wraps, strength and dexterity and the two skills make 658 to 792; 1329 to
1580 once Beast's Paw's double counted. To 8 sides with bare hands and with a staff; in a crowd in the Caves it struck three of three at once, and two of two (an earlier two of four was the
test character's: with a level given him and no experience, a kill made him level 1 for a moment; a test needs `-teststat 13` too). Open Hand's 900 defence in the skill's text and on
his sheet. Not checked: how much slower what it hits is, his attack speed by a count of frames, Open Hand going as he puts on armour or a sword, other players, bosses.

## Agreed, not built (owner, 2026-12-22)

Discussed after the trees; the owner said yes to these and wants to talk more before the work starts. They are for this build
only and set aside 1.0's rulings of 2026-12-15 (Diablo's panels on Diablo's classes) and 2026-12-10 (walking only in dungeons).

- The rule: the character plays like Diablo II, the world stays Diablo.
- **Shops:** Diablo's stock (Griswold's premium items too) sold in Diablo II's trade window, and gambling at Wirt. Talk and
  gossip keep Diablo's voices and scrolling text. Built 2026-12-23: above.
- **Panels:** Diablo II's control panel and belt, inventory, and character sheet, before the shops, as the trade window
  opens beside the inventory. Built 2026-12-23, with running in the dungeons.
- **A stash** in Old Tristram (built 2026-12-23); **mercenaries** allowed.
- **No waypoint** in Old Tristram: Diablo's town entrances stay.
- **Kept Diablo's:** the quest log, music, light and monsters' behaviour.

Later the same day, the owner's yes to each:

- **Strength:** back to the 2026-11-30 scale parallel to Diablo II (rules/monsters.json `level_map`, rules/items.json), with
  rares and the exceptional and elite tiers. This build only; 1.0 keeps Diablo's numbers. Built: above.
- **The way in:** the Black Reliquary, last; the open portal stays until then.
- **The inventory:** Diablo II's own, not the classic panel of 2026-12-01.
- **A replacement for the spellbooks as these classes' item:** wanted; which one is open.
- **The designed skills stay the plan,** after an in-depth pass over them. Claude's proposal (merges, drops, changes) is with the
  owner and not decided: `rules/darkening/classes.json` is unchanged.
- **Cut content is a major part of this build** (owner): the cut monsters, spells, quests and Uber bosses
  (rules/darkening/cut_quests.json), which 1.0 leaves out.

And the same evening (owner): "I want diablo 1 items to drop only in diablo 1 areas and only be stocked in diablo 1 shops", the
new class items and Wirt's gambling included; this ends the design's spellbooks in Diablo II's loot tables. And "i want all
available d1 skills to have a place, cut skills to get added, and all to get balanced like d2 skill trees": no Diablo or Hellfire
spell or class skill is dropped or merged away; only the design's own skills may be.

**Class items** (owner, the same evening): yes to one item type a class. The Sorcerer's is a staff with an unused look (Claude's
pick: picture 125, the skull staff; the errand's Crystal-Bound Staff shares it); the Monk uses ordinary staves too. The Warrior's is
the flail, picture 130 (Diablo's one-handed mace sprites fit it). No bows or shields for the Rogue and the Warrior. Hand wraps have no
art in either game. The invented skills must make each class feel unique and stay grounded in Diablo II.

**Unused art** (owner): try to use all of Diablo's unused weapon and armour pictures (rules/unused_art.json) for new uniques and the
like. The owner likes Claude's first ten and wants
more ideas gathered from mods and players; the wider list is with him, not decided.

**Settled on 2026-12-22, late** (owner): the flail keeps the mace animations; the Rogue's class item is the cloak, picture 94; the
Monk's gloves give "a huge weapon like bonus to damage when carrying no weapon or using skills that perform an unarmed animation".
The pattern to copy is Diablo II's kick, which reads the boots' mindam/maxdam and StrBonus/DexBonus from the item table
(`SKILLS_CalculateKickDamage`, D2Common Skills.cpp; body location 9, gloves are 10). Diablo II's own gloves have none.

**"All looks great. let's do it"** (owner, 2026-12-22, to the whole design): the 13 uniques from unused art, effects for Hellfire's
25 cut uniques too, and the Grave Cudgel as the reward of the Butcher's old chamber.

## Still to do

0. "Doppelganger's" and the extra armour against demons and undead do nothing in this build (they are part of Diablo's blow).
0. The Rogue's bow is drawn red in both hands in Diablo II's inventory, though she can use it (seen 2026-12-23).
0. Diablo's spell art is drawn at one frame for each of Diablo II's 25 a second (missiles.txt's `AnimSpeed` 16), quicker than Diablo's 20 a second and
   than the slower art's own delay: the packer sets that pace in `animrate`, which the client doesn't draw by (seen 2026-12-24, in 1.0 too).
1. **Native code** (native/src/), found by reading it:
   - Healing, Mana, the Golem, Reflect and the other spells that aren't plain damage still use Diablo's formulas.
   - Gold drops are Diablo's amounts by dungeon level and difficulty (5 to 14 in Cathedral 1, 300 to 750 in Hell 2 in Hell):
     to settle with the shops' prices.
   - Zhar's and Na-Krul's rewards lose their book, and the Ancient Tome raises Guardian, now the Warrior's, for any class: each
     wants another reward.
   - Identify doesn't show the ranges an item can roll (the design's; the item's text is the engine's).
   - "-n to all spell levels" (Bovine Plate, BloodSlayer, Crackrust) touches only skills of no class, so it does nothing here
     (the engine's 0328).
2. **A playthrough** in Diablo's places.
3. **The skills not built** (2026-12-26): the 27 marked "New." and the Monk's marked "Planned" in "Three trees each", above, one at a time.
   Mana and the Magi still want a cost and a long delay between uses. Search's marks come with
   Shrines, and Storm Palm's sure critical and Cyclone Palm's longer pull on a marked enemy with them.
4. **Balance** of the four against the monsters' Diablo II-scale numbers. The Sorcerer has no attack spell until
   his first skill point, at level 2.
5. **The converter's recipe** for the tree pages, for a pack players can use.
