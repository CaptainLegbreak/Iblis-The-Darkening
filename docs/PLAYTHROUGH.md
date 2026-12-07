# Playthrough checklist: how close 1.0 is to Diablo and Hellfire

The owner asked (2026-12-06) how close the Darkening's 1.0 is to 1:1 Diablo. This list is how that is measured: each
level and each quest, with what was seen in game, how, and when. "Not checked" means no one has looked yet, not that
it is wrong.

How to reach a level for a check: `-testlevel N` (Iblis Engine, docs/MODDING.md "Test switches"). The Darkening's
places come after Diablo II's 136 levels, in the manifest's order: 137 is Old Tristram, 138 Cathedral 1, and so on to
161 Crypt 4. Use a copy of the test profile (the "darklevels" profile is one): a death there is saved.

## Levels

| Level | Diablo dungeon level | `-testlevel` | Seen in game |
|---|---|---|---|
| Old Tristram (the town) | 0 | 137 | Not checked |
| Cathedral 1 | 1 | 138 | 2026-12-07: the level is made (112 x 112 squares, 2 exits) with the Cathedral's tiles; 106 monsters placed; a level-1 Warrior was killed by a Skeleton Captain within 30 seconds |
| Cathedral 2 | 2 | 139 | Not checked |
| Cathedral 3 | 3 | 140 | Not checked |
| Cathedral 4 | 4 | 141 | Not checked |
| Catacombs 1 | 5 | 142 | Not checked |
| Catacombs 2 | 6 | 143 | Not checked |
| Catacombs 3 | 7 | 144 | Not checked |
| Catacombs 4 | 8 | 145 | Not checked |
| Caves 1 | 9 | 146 | Not checked |
| Caves 2 | 10 | 147 | Not checked |
| Caves 3 | 11 | 148 | Not checked |
| Caves 4 | 12 | 149 | Not checked |
| Hell 1 | 13 | 150 | Not checked |
| Hell 2 | 14 | 151 | Not checked |
| Hell 3 | 15 | 152 | Not checked |
| Hell 4 | 16 | 153 | Not checked |
| Hive 1 | 17 | 154 | 2026-12-07: the level is made (112 x 112 squares, 2 exits) with the Hive's tiles; 87 monsters placed; a level-1 Warrior was killed within 30 seconds |
| Hive 2 | 18 | 155 | Not checked |
| Hive 3 | 19 | 156 | Not checked |
| Hive 4 | 20 | 157 | Not checked |
| Crypt 1 | 21 | 158 | Not checked |
| Crypt 2 | 22 | 159 | Not checked |
| Crypt 3 | 23 | 160 | Not checked |
| Crypt 4 | 24 | 161 | Not checked |

## Quests

| Quest | Diablo dungeon level | Hellfire | Seen in game |
|---|---|---|---|
| The Butcher | 2 |  | Not checked |
| Poisoned Water Supply | 2 |  | Not checked |
| The Curse of King Leoric | 3 |  | Not checked |
| Gharbad The Weak | 4 |  | Not checked |
| Ogden's Sign | 4 |  | Not checked |
| The Magic Rock | 5 |  | Not checked |
| Valor | 5 |  | Not checked |
| The Chamber of Bone | 6 |  | Not checked |
| Halls of the Blind | 7 |  | Not checked |
| Zhar the Mad | 8 |  | Not checked |
| Black Mushroom | 9 |  | Not checked |
| Anvil of Fury | 10 |  | Not checked |
| Warlord of Blood | 13 |  | Not checked |
| Lachdanan | 14 |  | Not checked |
| Diablo | 15 |  | Not checked |
| Archbishop Lazarus | 15 |  | Not checked |
| Farmer's Orchard | 9 | yes | Not checked |
| The Jersey's Jersey | 9 | yes | Not checked |
| Grave Matters | 17 | yes | Not checked |
| Little Girl | 17 | yes | Not checked |
| The Defiler | 17 | yes | Not checked |
| Wandering Trader | 19 | yes | Not checked |
| Na-Krul | 21 | yes | Not checked |
| Cornerstone of the World | 21 | yes | Not checked |

## Checked elsewhere

The classes' own skills, the spellbooks, runes and scrolls, the spellbook panel and the character sheet are checked in
their own pull requests (README, "The base build").
