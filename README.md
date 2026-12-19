# Iblis: The Darkening

Diablo I and Hellfire played inside Diablo II, on [Iblis Engine](https://github.com/CaptainLegbreak/Iblis-Engine):
Old Tristram, the Cathedral, Catacombs, Caves and Hell, the Hive and the Crypt, and the Warrior, Rogue, Sorcerer
and Monk, with Diablo II's controls, items, skills and multiplayer. The mod's design is `IBLIS_MODS_DESIGN_r5.md`
§6.2 and `IBLIS_CLASS_SKILLS.md` on the owner's Drive.

## What is in this repository, and what the player brings

The mod is **its own tables, text and settings**, in `mod/` (owner, 2026-12-03), the way DevilutionX ships its data
tables: monsters, items, skills, quests, shops, levels, strings and the pack's manifest. Building the mod needs only
**art and sound from the player's own files**: Diablo I's `DIABDAT.MPQ` (and for Hellfire `hellfire.mpq`,
`hfmonk.mpq`, `hfmusic.mpq`, `hfvoice.mpq`), and Diablo II 1.14d's own archives for its string tables. Those are
converted on the player's machine. The repository holds no art, sound or video (owner, 2026-12-03: tables and text
yes, art and sound never); `out/` and every archive and asset extension are git-ignored for that reason.

**Hellfire can be switched off** (built 2026-12-18, the owner's request: the Mods screen's "Hellfire: on / off" button
under the Darkening's description, Iblis-Engine 0435's settings; or `-modsetting iblis-darkening:hellfire=off`). Its quests, townsfolk and places (the Hive, the Crypt and the Uber bosses' Hellfire
arenas) carry a `hellfire` mark in the tables (`levels.darkening.txt`, `towners.txt`, `quests.txt`, `cut_quests.txt`);
the game leaves them out when the switch is off (the host's setting in multiplayer): `native/src/darkening_quests.cpp`
`HellfireOn` takes Lester, the Complete Nut and Celia out of town, keeps the Hive's and the Crypt's ways in closed
(the Rune Bomb and the Cathedral Map do nothing there, and Gillian doesn't start Grave Matters) and leaves Hellfire's
quests out of the quest log. Its monsters, the Monk, spells,
items and shrines stay. A character's Hellfire quest progress is kept in every game: joining a game with Hellfire off
hides it, never clears it. A player without Hellfire's files gets it switched off; the Monk's art is in
`hfmonk.mpq`, so such a player has no Monk.

## The base build: Diablo I and Hellfire, nothing added (owner, 2026-12-06)

The first build the Darkening ships, **version 1.0**, is **Diablo I and Hellfire as they were, played in Diablo
II**, with nothing the Darkening designed on top: a clean base to share. **Version 2.0** is the integrated mod, with
the cut content and the new features; what it adds waits until then (owner, 2026-12-06). Diablo II's own classes may
enter Diablo I's world in 1.0 (they just can't read spellbooks). For 1.0:

- **Skills:** Diablo's way. Any of the Darkening's four classes learns a spell from a book and raises it by reading
  more (only the Warrior, Rogue, Sorcerer and Monk read them; Diablo II's own classes can't, owner, 2026-12-06); each class keeps only
  its own Diablo skill (the Warrior's Repair, the Rogue's Trap Disarm, the Sorcerer's Recharge, the Monk's Search). Each starts
  with it. Repair and Recharge work as Diablo's: cast, then click the item, in the pack or worn (Diablo's formulas, by character level; a repair
  that wears the item's most durability to 0 destroys it, as Diablo's does:
  `native/src/darkening_spells.cpp`); Trap Disarm is cast at a chest or a door and disarms its trap by Diablo's chance
  (2 x Dexterity - 5 x the dungeon level, in 100). Search (Hellfire's, also a
  level-1 book any of the four may read, in the spellbook's square of Resurrect, which 1.0 doesn't have; the Monk has
  it as his own, first, 2026-12-07; as in Hellfire they are two: the Monk's skill is free, the book's spell is its own
  row, "Search Spell" shown as "Search", copying Search's numbers the way Blood Boil copies Rage, and costs mana like
  the other book spells: Hellfire's 15, 1 less a level, at least 1, since 2026-12-10, Diablo's mana for every spell) shows the items on the ground on the automap for 2 x character level + 10 x spell level + 245 of
  Diablo's frames. Every class also gets Diablo II's
  scrolls and books of Identify and Town Portal.
  The books are the four Diablo book items as magic items "of" a spell, each naming one of Diablo's and Hellfire's
  32 book spells (tools/d1_book_list.py, 2026-12-07: Diablo's list exactly, at its book levels; a monster's book is
  one of the spells half its level reaches, as Diablo's GetBookSpell picks it); the engine's `item.use` behaviour (Iblis-Engine docs/MODDING.md) reads
  them in `native/src/darkening_spells.cpp`: one level per book, to 15, when the reader has Diablo's Magic for it
  (the spell's own, a fifth more for each level he has; Magic is Energy); otherwise, or for another class, the book
  stays. A book shows that Magic on its tooltip, "Required Magic: N", red when the reader is short of it, and a
  rune its Hellfire Magic (Lightning 13, Stone 25, the Greater Runes 42; the engine's `item.requirement`). A rune
  below it isn't laid and stays in the inventory. The four get no skill points (the engine's `"skillPoints": false`).
  Hellfire's runes are scrolls of their rune spell: carrying them puts the spell in the skill list with their count,
  and each rune laid uses one up (Rune of Fire, Rune of Lightning, the Greater Runes of Fire and Lightning, which lay
  Immolation and Nova, and Rune of Stone). Diablo's scrolls of Identify and Town Portal work as Diablo II's, from the skill list or read with a right click in the inventory as Diablo reads them (owner, 2026-12-18: "scrolls dont work": until then the right click did nothing; misc pSpell 1 and 2, as Diablo II's isc and tsc); its 16 spell
  scrolls (Healing, Fireball, Teleport and the rest) are scrolls of a "Scroll of" skill copied from their spell: carrying
  them gives the skill with their count, each cast uses one up. Since 2026-12-18 (the owner: "we need scrolls to work from inventory and belt") they and the runes are also read as
  Diablo reads them, with a right click in the inventory or from the belt (where runes now go too, as in Hellfire): a spell
  Diablo casts at once is cast at the cursor; a targeted one (Diablo's `sTargeted`: Lightning, Fire Wall, Inferno,
  Flame Wave, Fireball, Stone Curse, Guardian, Teleport, and every rune) waits for a left click on the map, a right
  click cancelling it; in town only the town spells (Iblis-Engine 0440 `readScrolls`). Unlike Diablo, a cancelled
  targeted scroll is kept. The scrolls of Resurrect, Infravision and Golem (and
  Diablo's unused "Scroll of None") don't drop in 1.0: their spells aren't in it. The skills
  and scrolls show Diablo's spell icons in the colours Diablo draws them in (spells blue, scrolls and runes red, the
  classes' own skills as they are), and since 2026-12-18 (the owner: "d1 characters still use d2 skill icons") the skills of no class too: the scrolls of Identify and Town Portal with Diablo's icons in its scroll colours, and the right-hand button with no spell (Diablo II's Attack) Diablo's empty spell icon in its greys (Iblis-Engine 0438's class art `sharedSkillIcons`, `Spells\\DkSharedSkillicon` made by the converter; Diablo II's classes keep Diablo II's icons). The skill panel (T) is Diablo's spellbook, its own art: four pages of seven,
  each known spell on its page and row as in Diablo's book with its icon, name, level and mana, the class's own skill
  first ("Skill", costing nothing); a click on a spell readies it in the right hand. The character panel (C) is
  Diablo's character sheet the same way (Iblis-Engine's `"characterPanel": "diablo"`; docs/CHARACTER_SHEET.md),
  with Diablo II's numbers in Diablo's boxes. The right hand's skill picker is Diablo's spell list
  (since 2026-12-13: docs/SPELL_LIST.md). What 1.0 still lacks against Diablo and Hellfire, area by area: docs/AUDIT.md. How close 1.0 is to Diablo, level by level and
  quest by quest, is kept in docs/PLAYTHROUGH.md. The two
  Diablo II skill trees each class has, and the 50 skills designed for them (new, inspired, monster and
  restored, Sentinel and Mind Mace among them), wait.
- **The way in:** a red portal in the Rogue Encampment to Old Tristram, open from the start; no key, no quest.
  It stands in an empty corner of the camp, a spot picked for each of the camp's four maps (owner,
  2026-12-18: "move the diablo 1 portal over to an empty corner of the rogue encampment"; Iblis-Engine 0434,
  tools/camp_corners.py), no longer beside the first player there.
  It is drawn as Diablo's red portal in the camp, and Diablo's Town Portal (scroll, book, staff) opens portals drawn as
  Diablo's town portal at both ends (owner, 2026-12-18; Iblis-Engine 0433, tools/object_pack.py PORTALS). The way in's
  partner in Old Tristram stays Diablo II's red portal, as the owner asked ("only on diablo 2s side"). The
  Black Reliquary and the Countess's quest wait.
- **Left out for now:** Diablo's cut quests (`cut_quests.txt`) and the Uber bosses with their arenas (the
  Pandemonium-style event).
- **Items:** every item change the Darkening made stays (owner, 2026-12-06): Hellfire's cut items restored as
  uniques, the Heirloom signatures, the drops, the spellbooks' grimoire prices. The Uber bosses' rewards and keys stay
  in the tables with no way to get them until the Ubers come back.
- **Diablo's own numbers (owner, 2026-12-07):** 1.0's monsters, items and characters take Diablo's and Hellfire's
  numbers, not the earlier Diablo II scale (rules/monsters.json's level map, rules/classes.json's rescaling,
  rules/items.json's levels):
  - monsters: Diablo's level, life, damage, to-hit, armour and experience, Nightmare and Hell by Diablo's rules,
    resistant 75 % and immune 100 %;
  - items: Diablo's levels, and only Diablo's one version of each base drops: the exceptional and elite tiers wait for 2.0;
  - the characters: life, mana and experience.
  What changes and in what order: docs/AUDIT.md, section 3.
  The monsters' numbers are done (tools/d1_monster_numbers.py, 2026-12-07), and the item bases' (tools/d1_item_numbers.py,
  2026-12-07: Diablo's level, requirements, damage, armour, durability and price, and no level requirement, as Diablo has none),
  and the affixes' and uniques' (tools/d1_affix_numbers.py, 2026-12-07: Diablo's minimum levels, no level requirements).
  Monsters in the dungeons drop by Diablo's own rules (2026-12-07): nothing, gold or one item, magic and unique as
  Diablo rolls them (the native `darkening.drop`, docs/AUDIT.md 3.3).
- **Diablo's systems for Diablo's classes (owner, 2026-12-10, after the audit, docs/AUDIT.md):** 1:1 behaviour comes
  before balance.
  - The four Diablo classes take Diablo's spells (mana and damage formulas) and Diablo's combat rules (to-hit,
    monster hits, block, the Warrior's double damage, weapon kinds against undead and animals) in Diablo's places.
  - Diablo II's classes keep their own combat in Diablo's places, even though Diablo's monsters don't challenge them.
  - Every class walks only in Diablo's dungeons, as in Diablo (since 2026-12-10). In Old Tristram the town walk is
    always shown (owner, 2026-12-14: "The characters should always use their town walk animation in town even when
    running"), and running is allowed there again as Hellfire's town jog, a square each 200 ms, twice the walk, drawn
    with the town walk (owner, 2026-12-15: "Let's allow running in tristram also"; Iblis-Engine 0371). From
    2026-12-14 to 2026-12-15 Old Tristram was walk only too.
  - Diablo's four classes move at Old Tristram's speeds in Diablo II's towns too (owner, 2026-12-18: "D1 classes need to
    move at the same speed in d2 towns as they can in tristram"): a square each 400 ms walking and 200 running, drawn
    with the town walk, where before they walked at Diablo II's town walk and couldn't run (the classes'
    `townWalkStep` and `townRunStep`, Iblis-Engine 0439). Diablo II's classes keep Diablo II's speeds.
  - Every class walks at Diablo's speed in Diablo's places: one square a step, each step 400 ms whatever its direction,
    in town and dungeon alike (devilution `PWVel` and the town's velocities, 8 ticks at 20 a second; the places'
    `walkStep`, Iblis-Engine 0366, 2026-12-14). Diablo II's speed, the same every way, was 1.9 times Diablo's along an
    axis and 1.33 times on a diagonal.
  - Every class moves in Diablo's eight directions in all of Diablo's places, town included, as Diablo's players step
    from square to square (owner, 2026-12-14: "make the movement 8 directional and force walk in the dungeon areas for
    all classes in d1"; the places' `eightWays`, Iblis-Engine 0363). Diablo II keeps its own free paths, now made of
    straight and diagonal legs only.
  - The four classes keep each hand to its kind: a weapon only in the weapon hand, a shield only in the off hand, as
    they can't dual wield (owner, 2026-12-15: "d1 shields can be equipped on main hand when it should only be on
    offhand, and weapons should not be equippable on offhand"; Iblis-Engine 0370 "fixedHands").
  - A town portal from any of Diablo's places leads to Old Tristram and stands on Diablo's portal square by the well
    (57,40), and a player who dies in one of them comes back in Old Tristram (owner, 2026-12-15: "town portals take me
    to rogue encampment, it should take you to tristram"; Iblis-Engine 0369).
  - Death stays Diablo II's: Diablo's single-player death leaves only Load Game, which Diablo II's constant saving
    can't give.
  - The footsteps are Diablo 1.09's Walk1.wav.
  - Each dungeon level takes one of Diablo's palettes for its tileset each game (L1 to L4 one of four, the Hive one of
    four, the Crypt its one), as Diablo's LoadRndLvlPal picks one on loading a level; only the tiles take it, the
    classes', monsters' and spells' colours stay as they are (owner, 2026-12-15: "color pallets, but keep the class and
    spell effects consistent"; Iblis-Engine, a "d1" "palette" list). The set levels keep the one Diablo loads.
  - Diablo's missing spells are in (owner, 2026-12-15: "let's finish the spells"): Telekinesis (Diablo II's own: no
    damage, pushes a monster back as Hellfire's does, opens or uses an object and pulls an item from afar), Golem
    (Diablo II's clay golem's summoning with Diablo's golem and its numbers, Iblis-Engine 0379), Berserk (Diablo II's
    Confuse kept until the monster dies, its damage 20 to 29 percent up; as Hellfire's it passes over uniques, Diablo,
    golems, the magic-immune and half the magic-resistant, 2026-12-15, Iblis-Engine 0393), Reflect (charges kept with
    the character, in his save since 2026-12-15 (0392), 20 to 29 percent of each monster blow sent back, 0379) and
    Infravision (dark monsters drawn red at full light, 0380). Resurrect stays out: Diablo II's death rules (above)
    leave no fallen player to raise.
  - Diablo's four fountains (2026-12-15): the Fountain of Blood and the Purifying Spring give a point of life or mana
    a use while the player is below his most, and stay; the Murky Pool casts Infravision on him at twice the level
    type's number, once; the Fountain of Tears takes a point from one attribute and gives one to another, once
    (OperateFountains).
  - Traps roll to hit and strike monsters in the way, as Diablo's (Iblis-Engine 0378); a wall trap aims as Diablo's:
    at the player beside what it watches, else at that object, as when it is opened from afar with Telekinesis
    (2026-12-15, Iblis-Engine 0386). Monsters' spells roll
    to hit a Diablo class too.
  - A weapon's enhanced damage multiplies its roll, as Diablo's does (Iblis-Engine 0377).
  - Braziers, torches and candles light as far as Diablo's (the brazier 10 squares), and items' light radius counts
    in Diablo's squares (Iblis-Engine 0376).
  - Ogden welcomes a character at each talk until he has first gone down (Diablo's TEXT_INTRO).
  - The Monk stands where Hellfire draws him (owner, 2026-12-15: "leave him as hellfire does it"). His frames are
    centred on his square at Hellfire's own widths (112 standing and walking, 130 attacking), as Hellfire and
    DevilutionX draw them; his art puts his feet 3 to 6 pixels ahead of the centre, toward where he faces, which the
    other three classes' art doesn't, so he looks a little forward of his square.
  - Old Tristram has a map (owner, 2026-12-15: "the auto map in Tristram needs to be d1 auto map", choosing a town
    map over Diablo's single-player "No automap available in town"): DevilutionX's town map, drawn in Diablo's
    shapes and learned as the player sees, as the dungeons' maps are.
  - A character's levels stay the same from game to game (owner, 2026-12-15: "I like the map needing to be
    regenerated, Diablo 1 classic let's you continue from where you left off"). Diablo II's single player keeps the
    map seed in the save and starts the next game from it, so the Cathedral and the rest are built again from the same
    seed, as Diablo's saved game continues where it left off. A new world needs a new character or the `-seed` switch.
  - Diablo II stays Diablo II (owner, 2026-12-16: "I do not want diablo 1 items to drop in diablo 2, be sold by d2
    merchants, or for d1 affixes to be placed on d2 items. I want diablo 2 to function entirely as it normally does
    until you step into tristram"). Every Diablo base and affix row is spawnable 0 and has no Diablo II vendor column
    (`native_only_items` in tools/engine_pack.py), so Diablo II's treasure classes, gambling, vendors and magic rolls
    never pick them; Diablo's own code still makes them by name (Iblis-Engine engine/patches/0396). In Den of Evil,
    3,000 Diablo II drops gave no Diablo base and no Diablo affix (before: 368 and 27).
  - Clicking a monster or an object in Tristram walks to it, as Diablo does (Iblis-Engine 0394); to a person he runs
    when his run is on (owner, 2026-12-16: clicking an NPC runs up and talks; Iblis-Engine 0422, 0426). In the dungeons
    every way there is a walk.
  - Diablo's places are drawn in Diablo's order, square by square, with its arches (dSpecial: the Cathedral's arcades,
    doorways, Tristram's roofs and trees), and an object's art is cut where Diablo draws a later square's floor over it,
    so a sarcophagus has no shadow on its right (owner, 2026-12-16, with a screenshot of Diablo; Iblis-Engine 0420,
    0424; tools/object_pack.py `cut_floor`, tools/d1_levels.py `ARCHES`). Not cut: monsters' and the classes' art.
  - Every class walks Diablo's grid in Diablo's places, Diablo II's classes too (owner, 2026-12-16: "I also want
    diablo 1 areas to use the exact grid and movement from diablo 1 even for d2 classes"): a walk starts, turns and
    ends only on squares, whole squares in one of the eight directions, finishing the step under way before it turns
    (Iblis-Engine 0398, with 0363's eight ways and 0366's step).
  - Diablo's places, Tristram and its dungeons, are drawn 1.25 times as large, the HUD as it is (owner, 2026-12-16:
    "Scaling is off, let's shift diablo 1 everything up to match the size of diablo 1 skeletons to diablo 2
    skeletons", "Everything, levels too"; Iblis-Engine 0419 `worldZoom`, under `-sdl`). 1.25 is Diablo's own view:
    480 rows of its world where Diablo II shows 600. Measured before the change, at 1:1, a standing Skeleton was about
    72 pixels tall and Diablo II's about 75, so 1.25 makes Diablo's larger than Diablo II's; the number is one line in
    tools/d1_levels.py.
  - The Cathedral, Catacombs, Caves, Hell and the quest levels darken by Diablo's own light tables, monsters and
    objects with them (owner, 2026-12-16: "I feel like the cathedral colors and darkness are off"; Iblis-Engine 0427,
    tools/d1_levels.py `SHADES`). Differs from Hellfire: the Hive and the Crypt keep the even light, near Hellfire's to
    about 9 squares, but Hellfire's reaches past the 11 where ours ends. Tristram keeps Diablo II's days and nights.
  - Each game's items show on the other's classes (owner, 2026-12-17: "assign equivalent weapon and armor classes ... so it
    automatically applies the art to current and future classes"): Diablo's weapons, helms, shields and armour have the look
    and grip of Diablo II's item of the name (rules/items.json `looks`, `weapon_class`; tools/item_looks.py), for every class
    drawn in Diablo II's parts; the four classes hold any item as the figure of its type (`weapon_sets`, Iblis-Engine 0430).
    A Diablo II class so swings Diablo's weapons at the pace of Diablo II's grip.
  - Every hit plays the struck monster's hit sound or the player's hurt line, even while it has another sound going, as
    Diablo's PlayEffect and StartPlrHit do (owner, 2026-12-16: "Hit sounds not playing"; Iblis-Engine 0399).
  - Monsters are drawn only where a player's sight reaches, so a shut door hides what is behind it until it opens
    (owner, 2026-12-16: "want it to work like how d1 works with shut doors hiding enemies from sight before you open
    them"). Devilution's `DoVision` crawl marks the lit squares from each player at the local player's light radius,
    as `DrawMonsterHelper` reads `BFLAG_LIT`; Infravision still shows them (Iblis-Engine 0397). Diablo's town is lit
    throughout, so Tristram is left as it is. Differs from Diablo: each other player's sight uses the local player's
    radius, not his own.
  - Hellfire 1.01's Fire Wall bug stays (owner, 2026-12-10): its damage is the caster's level alone, the dice lost to
    a missing parenthesis in AddFirewall, and Ring of Fire's flames with it.
- **Kept:** the rules that only stop Diablo II's remade levels being farmed without end (a shrine's permanent bonus
  once per character, elixirs capped per difficulty), and everything Hellfire shipped (its quests, the Hive and the
  Crypt, the Monk, its spells, monsters, items and shrines), still behind the Hellfire switch above.

## The interface by place (owner, 2026-12-07)

"For 1.0 I want classic classes to use entirely Diablo 1 HUDs and menus while in Tristram and Diablo 2 menus while
in Diablo 2 where applicable, and Diablo 2 classes to use Diablo 1 menus where applicable."

**What the interface switches by:** where the character is (Old Tristram and its dungeons, or Diablo II's acts)
and the character's class. Read as follows (2026-12-07):

**Changed (owner, 2026-12-15): the HUD follows the class, the quest log follows the place.**
- "I want diablo 2 classes to just use their default hud everywhere, and d1 classes to use the d1 hud everywhere."
  The HUD (control panel, flasks, belt slots, buttons), the character sheet and the inventory panel are Diablo's for
  the four Diablo classes wherever they are, Diablo II's acts too, and Diablo II's for Diablo II's classes wherever
  they are, Tristram too (class `"ui": "diablo"`, Iblis-Engine 0374). This replaces the HUD, character sheet and
  inventory lines below.
- "I want the quest menu to reflect which area you're in though, tristram and all d1 areas get d1 quest menu, d2 gets
  d2 quest menu, for all characters." The quest log, quest box, talk and shops stay by place, for every class.
- "I want to use the default diablo 1 hud that doesn't have boots and gloves for this 1.0 version." The inventory
  panel is Diablo's own, unchanged: Diablo's slots where Diablo has them, hands 2 x 3, no gloves, belt or boots
  slots; the left hand is the weapon hand, as in Diablo (rules/inventory.json `"layout": "diablo"`). The rearranged
  panel with gloves and boots (2026-12-01) is kept as `"layout": "extended"` for later.

**The four Diablo classes in Tristram: everything is Diablo's.**
- **The HUD:** Diablo's control panel, its orbs, its eight belt slots, and its CHAR / QUESTS / MAP / MENU / INV /
  SPELLS buttons.
- **The screens:**
  - the character sheet and the spellbook;
  - the spell list (the right-hand picker);
  - the inventory panel;
  - the quest log and the automap;
  - the game menu;
  - talk and shops;
  - item boxes, ground labels, and the gold box.

**The four Diablo classes in Diablo II's acts: Diablo II's screens where one fits.**
- These go back to Diablo II's: the HUD, the character panel, the inventory, the quest log, the automap, the game
  menu, the trade screens and the item boxes.
- These stay Diablo's, because Diablo II has none for their spells: the spellbook and the spell list.

**Diablo II's classes in Tristram: Diablo's screens where one fits.**
- These become Diablo's: the HUD, the inventory, the character sheet (Diablo II's numbers in Diablo's boxes, as
  for the four), the quest log, the automap, the game menu, talk and shops, item boxes, labels and the gold box.
- These stay Diablo II's, because Diablo has no screen for them: the skill trees and the right-hand skill picker.

**Diablo II's classes in Diablo II's acts:** Diablo II's, as now.

**The inventory (owner, 2026-12-07):** "let's use that inventory for d2 characters using the d1 HUD". In Tristram,
Diablo II's classes, like the four, get the expanded classic inventory: Diablo's panel with Diablo II's gloves, boots,
belt and 2 x 4 hands added (`tools/classic_inventory.py`, `rules/inventory.json`). It has the same 10 x 4 grid as
Diablo II's. Each class gets one of Diablo's three panels, as decided on 2026-12-01:
- the Rogue's for the Amazon, the Sorceress and the Assassin;
- the Sorcerer's for the Monk, the Necromancer, the Druid and the Warlock;
- the Warrior's for the Warrior, the Barbarian and the Paladin.

This replaces the classic inventory's per-character switches from 2026-12-01 (docs/PIPELINE.md, decision 6). The
inventory now follows these rules. The work: docs/AUDIT.md, section 2.8.

**Skipped for now (owner, 2026-12-15: "Skip 3 4, do the rest"):** Diablo's title and character screens for the four
classes, and Diablo's gold box, item boxes and ground labels, stay Diablo II's in this pass. The lists above still say
where they belong when they are built.

**The view beside Diablo's panels (owner, 2026-12-14):** "we'll just use Diablo 2 rules for this". With a side panel
open the view follows Diablo II: it moves over by a quarter of the screen and the panel's half stays covered, black
around Diablo's 320 x 352 panel as decided on 2026-12-07 (no Diablo II frame). Not Diablo's 640 x 480 view, whose
panel filled its half, nor DevilutionX's, which shows the world around the panels on bigger screens.

## Layout

- `tools/`: the converter. `mpq.py` reads Diablo I's archives (with `blast.py`, the PKWARE explode they use),
  `inventory.py` is step 1 of the pipeline, `d1gfx.py` decodes the level graphics, `render_town.py` and
  `palettes.py` make the first previews.
- `native/`: the mod's native code for Iblis Engine: Diablo I's dungeon generators, Devilution's own code under the
  **Sustainable Use License** (free, non-commercial; native/LICENSE.md, native/CHANGES.md), unlike the rest of the
  repository (owner, 2026-12-05). native/README.md says how it is built and checked.
- `convert/`: the player's converter (`darkening_convert.dll`), native code that makes the mod's art, sound and video
  from the player's own archives at the first start (docs/CONVERTER.md). `mod/convert/` is its recipe, written by
  `tools/convert_recipe.py`.
- `mod/`: the mod itself: its tables (`excel/` in Diablo II's format, `darkening/` its own), strings and manifest.
- `docs/`: `HANDOFF.md` (where the work stands, how to build and test), `CONVERTER.md`, `AUDIT.md` (every difference
  from Diablo found), `PLAYTHROUGH.md` (what has been seen in game), `PIPELINE.md` (what gets converted to what),
  `SPELL_LIST.md` and `CHARACTER_SHEET.md`.
- `out/`: local output on the player's machine (ignored).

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

Pillow is needed.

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
