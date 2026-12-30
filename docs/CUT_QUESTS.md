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
| Horazon's Sanctum | a telepad on dungeon level 8, then the Sanctum, then The Pit and back | `arcportal`, `voidpieces`, `pit` | dungeon level 14, our own rooms |
| Lights in the Wood (Andariel) | an entrance in the northwest of town, the Underground Passage, Forest's Edge; told of after dungeon level 11 | `tunnelc48x48` or `tunnelo48x48`, `forest48x48` | our own passage, woods and lair; after level 9 |
| Island of the Sunless Sea | four stones in a chamber on dungeon level 12, then the island | `iossent`, `iossisl` | rocks on level 11, our own island |
| Shadowfang (Fleshdoom) | Fleshdoom on dungeon level 13; a room with a lever and three stones on 14, then the River of Flame and its Hellforge | `hfent`, `rofc96x96`, `rofo96x96` | Fleshdoom on level 11, Act IV's Hellforge |
| The Fallen Angel (Izual) | a room of barrels on dungeon level 15, then the Temple of the Damned | `temple1`, `temple2` | the Black Pit |
| The Strange Map | the great chest at the Unholy Altar, from level 16 | Diablo's | the same |

Tremain's Charge follows Lazarus's quest; the errands, the Wandering Trader and the Uber bosses are not in Belzebub's list and stay as designed.

Still open: Belzebub also has Wirt's Lost Treasure as a quest (the Secret Tunnel and the Soulstone Chamber: the `tunnel` maps, `soul1`, `soul2`). Ours was
folded into Grave Matters (2026-12-02) and stays so until the owner says otherwise. Which `tunnel` map is Andariel's passage and where exactly in the
northwest of town it opens are found when that quest is built.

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
- **Reward:** the chest in the nest holds the Heartsblood Pendant, once for a character in each difficulty. After that it is a chest like any other.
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

## A new game counts afresh

A character's next game can have the last one's seed, and the native library counts a level's dead by seed: a cellar half cleared in one game
finished early in the next, as did the Poisoned Water in 1.0. The counts are cleared when a new game starts (2026-12-29).

## Also in The Darkening 2

- Diablo's chests are no longer called "Locked Chest" by Diablo II's rule: they always opened without a key.
- Stairs and doors show their names over them (Iblis-Engine 0646): Diablo's info box named them, and The Darkening 2 has Diablo II's panel.
