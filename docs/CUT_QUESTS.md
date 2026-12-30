# The cut quests, as built (The Darkening 2)

The designs are `rules/darkening/cut_quests.json`'s, settled with the owner (docs/PIPELINE.md). This page says how each is built and which
choices were made while building. 1.0 has none of them. The code is `native/src/darkening_quests.cpp` (`CQ_...`, `kCutTalk`, `kCutLog`); a
quest is on when the pack has its level, and `tools/engine_pack.py`'s `CUT_QUESTS_WAITING` keeps one out of the pack until the owner has
seen its preview. A character's progress is `QuestState::aCut` (version 5 of the saved state; 1.0 goes on writing version 4, and either is
read).

## Lair of the Worms (built 2026-12-29; its preview is with the owner)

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

## Also in The Darkening 2

- Diablo's chests are no longer called "Locked Chest" by Diablo II's rule: they always opened without a key.
- Stairs and doors show their names over them (Iblis-Engine 0646): Diablo's info box named them, and The Darkening 2 has Diablo II's panel.
