# The cut quests, as built (The Darkening 2)

The designs are `rules/darkening/cut_quests.json`'s, settled with the owner (docs/PIPELINE.md). This page says how each is built and which
choices were made while building. 1.0 has none of them. The code is `native/src/darkening_quests.cpp` (`CQ_...`, `kCutTalk`, `kCutLog`); a
quest is on when the pack has its level, and `tools/engine_pack.py`'s `CUT_QUESTS_WAITING` keeps one out of the pack until the owner has
seen its preview. A character's progress is `QuestState::aCut` (version 5 of the saved state; 1.0 goes on writing version 4, and either is
read).

## The places

Owner, 2026-12-29: "for these cut content quests I want you to copy the locations from the belzebub mod". So each quest happens where Belzebub
(Noktis's "Diablo 1 HD MOD") has it. Where this table and `rules/darkening/cut_quests.json` name different places, this table holds; it also
replaces the owner's earlier choices of place there (Izual's Black Pit, 2026-12-02, among them). The stories, lines and rewards stay as
settled, unless the owner says otherwise. The levels are from Belzebub's own quest list
(mod.diablo.noktis.pl, Documentation v3.0, "Quests"), the maps from the owner's install.

| Quest | Belzebub's place | Its map | Was |
|---|---|---|---|
| Lair of the Worms | the southernmost house, "The Infested Cellar" | Diablo's own `lair.dun` | the same: built |
| The Butcher's Old Chamber | a Town Portal cast in the Butcher's room, dungeon level 2 | `vilepit` (by its look and "Abominable Cellar" in the program; not seen in play) | `rnd5.dun`, played as level 3 |
| Horazon's Sanctum | a telepad on dungeon level 8, then the Sanctum, then The Pit and back | `arcportal`'s floor, `voidpieces`, `pit` | dungeon level 14, our own rooms |
| Lights in the Wood (Andariel) | an entrance in the northwest of town, the Underground Passage, Forest's Edge; told of after dungeon level 11 | `tunnelo48x48` (the closed one is in four pieces), `forest48x48` | our own passage, woods and lair; after level 9 |
| Island of the Sunless Sea | four stones in a chamber on dungeon level 12, then the island | `iossent`, `iossisl` | rocks on level 11, our own island |
| Shadowfang (Fleshdoom) | Fleshdoom on dungeon level 13; a room with a lever and three stones on 14, then the River of Flame and its Hellforge | `hfent`, `rofc96x96`, `rofo96x96` | Fleshdoom on level 11, Act IV's Hellforge |
| The Fallen Angel (Izual) | a room of barrels on dungeon level 15, then the Temple of the Damned | `temple1`, `temple2` | the Black Pit |
| The Strange Map | the great chest at the Unholy Altar, from level 16 | Diablo's | the same |

Tremain's Charge follows Lazarus's quest; the errands, the Wandering Trader and the Uber bosses are not in Belzebub's list and stay as designed.

Still open: Belzebub also has Wirt's Lost Treasure as a quest (the Secret Tunnel and the Soulstone Chamber: the `tunnel` maps, `soul1`, `soul2`). Ours was
folded into Grave Matters (2026-12-02) and stays so until the owner says otherwise. Where in the northwest of town Belzebub's passage opens his town map doesn't show; ours is
below.

`tools/belzebub_maps.py` reads the maps from the player's own Belzebub install when the art pack is made; all are of Diablo I's megatiles. They
are Noktis's work: none goes into this repository. A released build that holds them needs his permission and a credit.

## Lair of the Worms (built 2026-12-29; in since the owner saw it: "Do it", 2026-12-29)

- **Start:** once the character has seen dungeon level 9, Pepin tells of the worms (healer23, his cut recording). The quest is in the log,
  where a click plays the tale again, and the cellar's door opens. Until the cellar is clear Pepin and seven others have a line about it in
  their talk (healer24, bmaid05, bsmith05, drunk05, pegboy05, storyt05, tavown03, witch05).
- **The door** is the house facing Pepin's, "Down to the cellar" (the town's exit 6; `tools/d1_levels.py` WORMS_DOOR).
- **The cellar** is Diablo's unused `Lair.DUN`, played as dungeon level 9. Its monster numbers 93 and 94 are Hellfire's in the finished table,
  so they are read as the Wyrm and the Cave Slug for this level only: 18 Wyrms and 6 Cave Slugs, and Warmaggot the Mad.
- **Done** when all 25 are dead: everyone who has been down in that game has it, whoever struck last. The player says line 81; Pepin thanks
  him (healer25).
- **Reward:** the chest in the nest holds, once for a character in each difficulty, the Heartsblood Pendant on Hell, as it wants character level 70, and a
  unique at random of the difficulty's before that (owner, 2026-12-29: "yes"; until then the pendant on every difficulty). After that it is a chest like any other.
- **Chosen by Claude while building:** Warmaggot's place and the chest's, both in the nest at the far end (Lair.DUN names neither); the
  worms are back in every new game, as every level's monsters are; the last kill's credit shared.

## The Butcher's Old Chamber (built 2026-12-29; in since the owner saw it: "yes", 2026-12-29, the fight and the reward)

- **Start:** the Butcher's quest done, Wirt whispers of it backwards (pegboy21). In the log as "The Butcher's Chamber"; while it is open Wirt spells
  it out again (pegboy22) and seven others have a line (bmaid09, bsmith11, drunk11, healer09, storyt11, tavown09, witch11).
- **The way in:** a town portal opened in the Butcher's room on dungeon level 2 becomes a red one, in the middle of the room (Iblis-Engine 0647; the
  level's exit 4). It stands for the game, and a town portal there after that is a common one. Elsewhere portals are as ever.
- **The chamber** is Belzebub's `vilepit`, played as dungeon level 3. Going in the first time in a game plays the Butcher's unused video (fbutch3.smk).
- **The fight** (owner, 2026-12-29: "I think this hidden butcher cut location should be a stronger butcher fight"): the Butcher himself waits in
  the great room among bodies on their stakes, a fifth bigger and bloodier than on level 2 (`tools/old_butcher.py`, "The Butcher (3)"): three levels
  more, 1.75 times his life, blows a quarter harder. He runs at a player who keeps away. Below half his life he rages for good: always at a run,
  redder, his swing half as fast again. In the other rooms stand 5 Night Clan goat men, 3 archers and 4 Black Deaths (the owner's kinds, 2026-12-02).
- **Done** when he is dead, for everyone who has been in; the others needn't die.
- **Reward** (Claude's proposal; owner: "yes", 2026-12-29): his Cleaver as ever, and once a difficulty for each player a unique at random that he had kept
  (`data/darkening/butcher_uniques.txt`): of level 1 to 20 on Normal, 21 to 45 on Nightmare, over 45 on Hell; none that a quest gives.
- On Hell the dying townsman by the cathedral speaks his earlier recording (deadguy2; owner, 2026-12-02).
- **Chosen by Claude while building:** the Butcher's numbers, his look and his rage; how many of the others; the five bodies.

## Horazon's Sanctum (built 2026-12-29; in since the owner saw it: "yes", 2026-12-29, with these rewards)

- **Start:** once the character has seen dungeon level 8, Cain tells of it (storyt08); the log's entry plays it again, and seven others have a line
  (bmaid07, bsmith08, drunk08, healer06, pegboy08, tavown06, witch08). Reading the tome on level 8 starts it too.
- **The way in:** the Arcane Tome on dungeon level 8, beside the marked floor Belzebub's `arcportal` has. Reading it opens a red portal on that floor. The
  floor is laid where the finished level has open ground, so nothing else on level 8 changes; the way is there again in each game by reading the tome.
  Mended 2026-12-30: about half of level 8s (558 of 1,000) had no floor plain and wide enough, so no portal and no quest in that game. The search now takes
  floor nearer the stairs, or with less room round it, when there is nothing better: none of 1,000 is without it.
- **The Sanctum:** walkways in the dark, Belzebub's `voidpieces`. His file is a kit of pieces, not a map: `tools/belzebub_maps.py` joins them. Four
  books speak the player's cut lines (the warning, the Tome of Knowledge, the Creature of Flame, Horazon's journal), and a lever opens the way to the Pit.
- **The Pit** is Belzebub's `pit`. Blacktongue waits in its inner hall; his death opens the way to the great hall. Belzebub shut that hall off with secret
  doors, which are plain ones here (one north, one south).
- **Horazon's Great Hall**, from the same kit, its two long arms three tiles shorter to fit Diablo's 40 by 40. The haven in its corner is shut, and
  its door says so (lines 100 to 102). The Book of Names calls Grimspike up in the stone circle (lines 5 and 6).
- **Done** when both demons are dead, for everyone who has been in (line 57). The haven opens: Horazon's body, and a chest.
- **Reward**, once for a character in each difficulty: The Arcane Torc and the Devastator on Hell, as the quest was given; they want character levels 70 and
  69, so Normal and Nightmare give two uniques at random of the Butcher's hoard for that difficulty instead (Claude's proposal; owner: "yes", 2026-12-29).
- The lever and Blacktongue stay done for a character: his next game has those ways open. The demons are back in every game.
- The three places are played as dungeon level 8 on the Cathedral's tiles. The demons are Diablo's own rows at that depth (`tools/old_butcher.py` DEMONS):
  Blacktongue level 19 with 2.5 times his life, Grimspike level 21 with 1.25.
- **Chosen by Claude while building:** how the pieces are joined, where the books, lever and exits are, which monsters stand where, the demons' numbers. The
  Tome of Knowledge gives its line and no Golem.

## Lights in the Wood (built 2026-12-29; in since the owner saw it: "yes", 2026-12-29, the reward's rule with it)

- **Start:** once the character has seen dungeon level 11, Gillian tells of the vanished men (bmaid21). In the log as "Lights in the Wood"; while it is
  open she presses again (bmaid22) and seven others have a line (bsmith06, drunk06, healer04, pegboy06, storyt06, tavown04, witch06).
- **The way down:** a crack glowing red opens in the northwest of town, across the footbridge near Wirt, "Down to Underground Passage" (the town's
  exit 7; `tools/d1_levels.py` WOOD_CRACK). The design (2026-12-02) asked for Hellfire's crack at the Hive, but that is painted into the riverbank;
  this is Diablo's own, of the warp to Hell, laid by a square set of the town's.
- **The Underground Passage** is Belzebub's `tunnelo48x48`, a cave mouth at each end: 7 succubi, 9 Hell Stones, 6 Poison Spitters.
- **Forest's Edge** is his `forest48x48` under his forest palette, at night with a little moonlight. One comes out of a heap of rocks at its east edge, opened as
  Diablo opens the town's way to the Caves. Andariel stands in the clearing by the old gate, across the river, with four succubi and the missing men dead
  about her; 8 more succubi, 12 Glooms and 9 Horned Demons are in the woods.
- **There is no separate lair:** Belzebub has her in the forest, and his places hold. The red portal and the lair of our design are left out.
- **Andariel** is the Succubus (Adria's witch06), a third bigger and crimson, level 23, with 2.5 times the life her row had (`tools/old_butcher.py` andariel).
- **Done** when she is dead, for everyone who has been in the woods in that game (line 84). Gillian thanks him (bmaid23).
- **Reward**, once a difficulty: the Pendant of Truth on Hell, as it wants character level 70; before that a unique at random of the difficulty's, as in
  Horazon's Sanctum.
- Both are played as dungeon level 11. The automap shows the woods' rocks, water and walls as dots: Diablo has no map for the town's tiles.
- **Chosen by Claude while building:** the crack's place, the heap that opens, Andariel's place, look and life, which monsters and how many.

## The Island of the Sunless Sea (built 2026-12-30; in since the owner saw it, its cave mouth mended: "continue", 2026-12-30)

- **Start:** once the character has seen dungeon level 11, Farnham tells of the island where angels watch (drunk22). In the log; until it is done he and seven
  others have a line (bmaid14, bsmith15, healer14, pegboy15, storyt16, tavown14, witch16). The stones start it too.
- **The chamber** is Belzebub's `iossent`, on dungeon level 12, set in open floor as Diablo sets the Anvil (`drlg_l3.cpp` DRLG_L3Chamber). A level whose
  lava has run through it, or whose stairs, stones or cave mouth can't be reached, is made again.
- **The cave mouth** in his map is two pieces of wall alone on open floor, with no rock behind ("this cave entrance is sideways, you need to be on the lookout
  for such graphical bugs", owner, 2026-12-30). `tools/belzebub_maps.py` (chamber) sets it in the face of a hill of rock joined to the chamber, wall on
  both sides, 10 megatiles by 10 in all, and stops if any of the Caves maps has two walls side by side that don't join (open_joins).
- **The four stones** are Diablo II's own Cairn Stone, under the name "Standing Stone". The three together, "a trinity of rocks", light up when touched;
  all three lit, the cave mouth beside them is open, for good for that character. The one apart brings two Storm Riders, once a game.
- **The island** is his `iossisl`, its lava under Diablo's palette of the cleansed Poisoned Water, open water all round. The player says he has never been
  there (90). On the great ring in the north stand Diablo's unused angel statues, a Blood Fountain and a Purifying Spring, and no monster; on the spits of
  land before it, 10 Frost Chargers, 9 Storm Riders and 9 Cave Vipers.
- **Done** when the chest on the ring is opened, for whoever opens it.
- **Reward**, once a difficulty: Wellspring on Hell, as it wants character level 61; before that a unique at random of the difficulty's.
- Played as dungeon level 12. The automap leaves out the outermost edges: the island is bigger than Diablo's 40 by 40.
- **Chosen by Claude while building:** which stones, the false one's demons, the monsters, where the angels, fountains and chest stand.

## Shadowfang (built 2026-12-30; in since the owner saw it: "continue", 2026-12-30)

- **Tremain**, Diablo I's cut priest in his own cut sprite, stands by the church. Once the character has seen dungeon level 12 he tells of the demon he drove out
  of a man (priest05); in the log, and eight others have a line (bmaid15, bsmith16, drunk16, healer15, pegboy16, storyt17, tavown15, witch17). Before and after
  that he only prays (priest00).
- **Fleshdoom** stands on dungeon level 13 in every game, alone, well away from the stairs: Hellfire's unused Flesh Thing, a fifth bigger and raw red, a third
  quicker to strike, and he runs (`tools/old_butcher.py` fleshdoom; the mind is a Blood Knight's). Twice the life his row had.
- **The sword** falls for everyone who has been on the level and hasn't ended the quest. It has a base of its own (`dsf`), so that no other sword counts for it, and is
  worth nothing to a shop. The loose Shadowfang that any monster could drop is gone from this pack. The player says 86 on taking it. It can be kept.
- **Without it** Tremain urges the player on (priest06); **with it** he takes it to end it and burns (priest07), and the sword stays with the player. His burnt
  body lies there for that game; in later games he is gone.
- **The way** is on dungeon level 14, in Belzebub's room of the lever (`hfent`, the 8 by 11 of it that aren't plain floor, set in the first room as Diablo sets the
  Warlord's): three standing stones light up when touched, and then, once Tremain is dead, the lever opens a red portal in the room's court. It stays open for
  that character.
- **The River of Flame** is his `rofo96x96` under his Hellforge palette, played as dungeon level 14: 16 Hell Stones, 16 Doom Fires, 12 Soul Burners, 6 Vortex Lords,
  and four Balrogs before the forge's pen. The map is 96 megatiles across where Diablo's levels are 40, so this level alone is 176 squares each way
  (`DUN_MOST`, native/CHANGES.md). The automap has all of it, but only its first 40 by 40 megatiles are remembered when the game is left.
- **The Hellforge** is Diablo II's own. The sword cast in, the quest is done. The player says 93 on the way there.
- **Reward**, once a difficulty: The Glimmering Blade on Nightmare and Hell, as it wants character level 43; on Normal a unique at random of the difficulty's.
- **Chosen by Claude while building:** what the stones and the lever do, Tremain's and Fleshdoom's places, his look and numbers, the monsters, and that Diablo II's Act IV
  forge is left alone.

## The Fallen Angel (built 2026-12-30; in since the owner saw it: "Continue", 2026-12-30)

- **Gillian** passes on what Farnham mumbled, once the character has seen dungeon level 14 (bmaid24); in the log, and seven others have a line (bsmith09, drunk09,
  healer07, pegboy09, storyt09, tavown07, witch09).
- **The barrels:** eight stand in a ring on dungeon level 15. After the first is broken Gillian thinks again: the barrel was the key (bmaid25). With all eight broken a
  red portal opens in their midst, and it stays open for that character. The place is searched for on the finished level; of 2,000 level 15s none is without one.
- **The Temple of the Damned** is Belzebub's `temple1`, under Diablo's `l4_4` palette. 12 Blood Knights, 9 Cabalists, 12 Hell Spawn and 9 Soul Burners.
- **Izual** waits on the pentagram: Diablo's Balrog a quarter bigger and ashen blue, with a Balrog's mind and fire (his fire burns as his blow strikes) and two and a
  half times the life his row had (`tools/old_butcher.py` izual). He speaks his own cut line on sight (izual01).
- **Reward**, for everyone who has been there, once a difficulty: Azurewrath on Hell, Diablo II's own, as it wants character level 75; on Normal and Nightmare a unique at
  random of the difficulty's. Azurewrath is left out of the old Butcher's hoard. Gillian closes the tale (bmaid26).
- **Chosen by Claude while building:** the ring and its number of barrels, that they open a portal, the monsters, Izual's look and numbers.

## The Strange Map (built 2026-12-30; in since the owner saw it: "Continue", 2026-12-30)

- **The map** lies in the great chest at the Unholy Altar, Lazarus's lair, which is there only in a pack with the quest (`data/darkening/strange_map.txt`). It is Diablo's own unused
  Map of the Stars (`dsm`). The chest gives it to a character who hasn't begun the quest and for whom Diablo still lives in that difficulty.
- **Cain** reads it (storyt22: who he is, and that Diablo will be all but invincible when its two stars align); it is in the log from then. Six others have a line (bmaid20, bsmith20,
  healer19, pegboy20, tavown20, witch21); the words are Diablo's own text table's.
- **The hour** runs from Lazarus's death, or from finding the map if he is dead already: 60 minutes of play in that difficulty, counted by the game's frames, so not while paused
  (Iblis-Engine 0648, 0651), and kept with the character. The map, used, shows its stars that far on: Diablo's 31 unused pictures, two minutes each. Cain urges haste once
  (storyt23).
- **Diablo dead within the hour:** the quest is done, and he was met before his full power.
- **The hour gone:** the film Diablo never played (`gendata\doom.smk`), Cain's last word on it (storyt24), the map's red picture, and Diablo is "The Dark Lord (2)": a quarter more
  life and damage (the owner's, 2026-12-01).
- **The map never found**, Lazarus dead: Cain has a topic on Diablo, his unused storyt00 (the owner's, 2026-12-02).
- **Chosen by Claude while building:** he stays at full power until he is dead in that difficulty, not for one game only, or leaving the game would undo the lost hour; the hour runs whether
  or not Cain has read the map.

## Tremain's Charge (built 2026-12-30; in since the owner saw it: "Continue", 2026-12-30)

The pack with it has `data/darkening/tremain.txt`.

- **It runs beside Lazarus's quest**, which stays as Diablo has it. Once Cain has sent the player after Lazarus, Tremain asks for a champion (priest01); in the log. Until Lazarus is
  dead he urges haste (priest02), turn about with Fleshdoom when both quests are open. Cain has a topic on it, his unused storyt03.
- **Lazarus dead**, Tremain gives **Lightforge** (priest03), once a difficulty, also to one who never took the charge. At the next talk, told of the boy on the altar, he fears for Albrecht
  (priest04). After that he only prays.
- **If he burns with Shadowfang first**, the mace lies by his body and the charge is over (the owner, 2026-12-02).
- **The mace:** on Nightmare and Hell the one that also drops (character level 69). On Normal one of its own, "Lightforge (Normal)", with the same powers on that difficulty's mace
  (level 29), which drops nowhere. Unidentified, as Diablo's own quest uniques are.
- **Gossip:** the townspeople's eight unused lines about him are among their gossip while he lives. Their words are a machine's hearing, not yet checked by ear; two misheard names are
  mended in the pack.
- **Chosen by Claude while building:** the mace of Normal, the turns between his two quests, the gift for one who never took the charge.

## Errands, the first six (built 2026-12-30; in since the owner saw them: "Yes continue", 2026-12-30)

The pack with them has `data/darkening/errands.txt` (tools/errands.py): which are in, and what they may ask for.

- **How they come:** once dungeon level 2 has been seen, the first talk of a visit to town may open with a favour, one visit in three. One is open for each person at a time; the
  next is another than the last. It is in the quest log with what is wanted, and the person has a topic of its name. The topic's box shows what is wanted and what the player has,
  takes it, says the reminder again, or lets the errand go. Kept per difficulty.
- **Griswold's Caravan:** three kinds of weapon or armour, plain or magic, never rarer. He pays twice what the shops would.
- **Griswold's Weapon, Griswold's Armor:** one of a named kind, of any quality but elite, comes back a tier up and whole, its powers kept (Iblis-Engine 0652).
- **Griswold's Study:** a magic item with a named low enchantment comes back with that enchantment at its highest roll.
- **Wirt's List:** three to five potions, scrolls and one plain weapon or armour, for a rare item, one time in ten a unique, unidentified at the player's feet.
- **Wirt's Bargain:** 1,000 gold for an unidentified item: 30 in 100 plain, 45 magic, 20 rare, 5 unique.
- **Chosen by Claude while building:** one visit in three; a kind counts in any of its three tiers; at least 50 gold for each level of the area from the caravan, or a
  beginner's three were worth almost nothing; the odds of the bargain; nothing on Wirt's list dearer than 1,000 gold.

## Errands, the next four: into the dungeon (built 2026-12-30; in since the owner saw them: "Continue", 2026-12-30)

"Errands (2)" in tools/engine_pack.py. They come, show and end as the first six do.

- **Gillian's Dream:** she names a family of monsters met about as deep as the player has been. One of them slain with no weapon in the hands bursts into a rare item, two magic ones
  and three heaps of gold. At the next talk she tells of the dream again, and it is over. A skill or a pet of the player's counts too, so long as his hands are empty.
- **Ogden's Bounty:** a unique monster of Diablo's, named with its level, for gold (150 for each level of the area). It is one that this game has on a level the player hasn't entered in
  it, and in every later game it is on its level until the bounty ends, put among the level's monsters as Diablo puts its quests' own. It drops the Beast's Horn, the proof.
- **Pepin's Reagents** and **Adria's Reagents:** three to five Vials of Reagents each, which one monster in twelve drops while they are wanted. Pepin gives a magic item. Adria
  gives three of **Adria's Potion** (Diablo's unused picture 16; all life and mana back), and from the next visit to town always sells it, for that difficulty.
- **Chosen by Claude while building:** the chances, counts and sums; the potion's price, 1,000 gold; "Vial" for the design's Bundle of Reagents, as the unused picture shows a vial.

## Errands, the next three: lost things (built 2026-12-30; in since the owner saw them: "continue", 2026-12-30)

"Errands (3)" in tools/engine_pack.py. They come, show and end as the first ones do. Each names a dungeon level from four above to one below the deepest the player has been
to (15 at the most); what is looked for lies there in every game until it is found.

- **Griswold's Figurine:** the Iron Figurine lies on the named level. Griswold takes it, then names a base; an item of that base is joined with the metal: it can't break, and
  has 5, 10 or 15 more of each attribute for a normal, exceptional or elite base, its own powers kept (Iblis-Engine 0653).
- **Pepin's Clearwater:** he gives three empty flasks, and new ones for any lost. The Pool of Clearwater on the named level fills them. He gives an elixir for the three.
- **The Wanderer's Chest:** Ogden tells of a key on one level; once it is found the quest log names the chest's level, another one. The chest opens to the key alone: a unique
  item (a rare one where there is none to give) and three heaps of gold. Ogden has a line for the key when it is shown to him on the way.
- **Chosen by Claude while building:** the levels, the numbers, the reward; the pool is Diablo's Purifying Spring and the chest one of its chests; the figurine is Diablo II's
  jade figurine in iron grey, the key Diablo II's own, the full flask Diablo's in blue (Diablo's unused pictures for the first two show an amulet and a spearhead).

## Errands, four of the last five (built 2026-12-30; in since the owner saw them: "continue", 2026-12-30)

"Errands (4)" in tools/engine_pack.py. They come, show and end as the first ones do. Pepin's demon, the eighteenth errand, is still to be built: it needs a house of its own.

- **Wirt's Strange Book:** two potions or scrolls and a weapon or armor for a book nobody can read. A Crystal Eyepiece lies on the dungeon level named; with both his, the book can be
  read, for a skill point. A lost book Wirt gives again. Once a character in each difficulty.
- **Adria's Scrolls:** three to five scrolls of one spell (never Identify or Town Portal), for a skill point. Once a character in each difficulty.
- **Adria's Device:** the Strange Device lies on the level named. She has its crystal out, and wants a War Staff, plain or magic, of any tier: it becomes the Crystal-Bound Staff.
- **Ogden's Traveller:** he lies dead on one of the first four levels, his unique axe by him. Shown the axe, Ogden tells of the blood it wants: a Balrog's (any of the four kinds). One
  slain with the axe in the hand, it becomes the Bloodsworn Axe there (Iblis-Engine 0654). As many games have no Balrog, Blackskull and his kind are on level 13 in every
  game begun while the axe waits (as Ogden's bounties are kept there), and in the one it is found in if level 13 has not been entered.
- **Chosen by Claude while building:** the design's spellbooks are skill points, as this pack has none (docs/CLASS_TREES.md); the counts and levels; the level required of both uniques,
  30 where the tables' rule gave 46 and 42, and 45% less strength and dexterity for the Bloodsworn Axe, so that it can be used when it is won; its picture, the traveller's in red.

## Errands, the last: Pepin's Demon (built 2026-12-30; in since the owner saw it: "continue", 2026-12-30)

"Errands (5)" in tools/engine_pack.py. Pepin fled a demon in a sick villager's house and left its door open. The house is the one east of his with a barrel by its door (the town's exit 8, open
while the errand is). One demon is in it: a unique of Diablo's of the demons' kind, from up to three levels above the deepest the player has been to. Told that it is dead, Pepin
pays 200 gold for each level of the area. A game's house is filled once, so he asks it once a game at the most.

- **The house** is a map of our own, two rooms of the Cathedral's pieces (`tools/d1_duns.py` HOUSE): Belzebub has none for this, as the errands aren't among its quests. It is played as the
  dungeon level its demon is of, for what falls there; the dungeon's quests take no notice of it.
- **Chosen by Claude while building:** the house, its rooms and what stands in them, which demons, the gold.
- With it, what the errands lay on a dungeon level is laid on that level alone: a quest's own place played as the same level (the Lair of the Worms as 9) could have got it before.

## The Wandering Trader (in, 2026-12-30: the owner's "Update the repo", after his film and the question whether to put him in)

Hellfire's pedlar: his pictures (standing and walking), his number and an empty line of text are in its files, and no code. In `rules/darkening/cut_quests.json` (`Q_TRADER`).

- **When he comes:** the player is back in Old Tristram from a dungeon level deeper than any he had entered in that difficulty (levels 1 to 16 and 17 to 24 counted apart; the
  quests' own places don't count). He comes from out of sight, as the player walks off from where he came in.
- **What he does:** he walks the town's paths, the only one of its people who does, towards a player who is out of his sight, rests near him, and stands while he is talked to.
- **The trade:** a ditty asks for a plain helm, shield or sword, one of the three at random. The box lists the plain ones the player carries (normal and superior, at most five). For one of them
  he gives a magic one of its kind, identified, of the depth the player has seen, on a base no lesser than the plain one's: where nothing that good comes from that depth, his magic is on the plain one's
  own base. No room in the inventory: it lies at the player's feet. Then he walks out of sight and is gone.
- **When he doesn't trade:** he goes when the player next goes down. A new deepest level brings him again.
- **With Hellfire's switch:** off without it, like Hellfire's other townsfolk.
- **Ours:** the ditties' words, as Hellfire shipped none, and he is silent, as his recording (TRADER1.wav) isn't in its files.

`native/src/trader.h`; `tools/trader.py` lists the helms, shields and swords (`data/darkening/trader.txt`); `tools/monster_pack.py` makes his pictures, his shadow turned from the file's last colour to
black. He thinks with a mind of ours (`dktrader`), which needs Iblis-Engine 0655. The paths are worked out from the town's solid squares, with the way between two points straight and clear.

**Checked** in the Linux test build (Normal, one player, test shortcuts for the levels and the plain things): he comes on entering the game with a visit due, and on coming back up from a level entered for
the first time; not after one already seen; he goes when the player goes down; each of the three trades; nothing plain to give; a magic one not offered; a full inventory; a plain thing better than the depth gives;
his leaving. The pack without him is the same as before. Not checked: Nightmare and Hell, a game with others, a Windows build.

## A new game counts afresh

A character's next game can have the last one's seed, and the native library counts a level's dead by seed: a cellar half cleared in one game
finished early in the next, as did the Poisoned Water in 1.0. The counts are cleared when a new game starts (2026-12-29).

## Also in The Darkening 2

- Diablo's chests are no longer called "Locked Chest" by Diablo II's rule: they always opened without a key.
- Stairs and doors show their names over them (Iblis-Engine 0646): Diablo's info box named them, and The Darkening 2 has Diablo II's panel.
