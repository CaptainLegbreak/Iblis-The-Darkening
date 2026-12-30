# Playthrough checklist: how close 1.0 is to Diablo and Hellfire

The owner asked (2026-12-06) how close the Darkening's 1.0 is to 1:1 Diablo. This list is how that is measured: each
level and each quest, with what was seen in game, how, and when. "Not checked" means no one has looked yet, not that
it is wrong.

What the log gives for each level (`-modlog`): the generation line (`darkening.dungeon`: size, exits, grid hash), each
exit and the level it links to, and the monster types Diablo's own `GetLevelMTypes` chose for it (the `[iblis-darkening]
types:` line; "Golem" is always first, Diablo's slot for a player's golem). Every check below was with game seed
1094114360, normal difficulty.

How to reach a level for a check: `-testlevel N` (Iblis Engine, docs/MODDING.md "Test switches"). The Darkening's
places come after Diablo II's 136 levels, in the manifest's order: 137 is Old Tristram, 138 Cathedral 1, and so on to
161 Crypt 4. Use a copy of the test profile (the "darklevels" profile is one): a death there is saved.

## Levels

| Level | Diablo dungeon level | `-testlevel` | Seen in game |
|---|---|---|---|
| Old Tristram (the town) | 0 | 137 | 2026-12-07: the town's tiles; its exit to Cathedral 1 opens; three red portals stand side by side in the first view: the Hive's and the Crypt's ways in, which the engine opens on arrival with no condition (Hellfire opens the Hive with the Farmer's rune bomb or the Jersey quest, the Crypt with the Cathedral map or once Crypt 1 is visited: they wait on quests, D8), and the way back (hovered 2026-12-07: "Rogue Encampment", "Hive Level 1", "Crypt Level 1"). The Hive's and Crypt's labels ended in a stray "-n" ("Hive Level 1 -n"): fixed and seen 2026-12-07 ("Hive Level 1", "Crypt Level 1"); townsfolk and shops not checked yet |
| Cathedral 1 | 1 | 138 | 2026-12-07: the level is made (112 x 112 squares, 2 exits) with the Cathedral's tiles; 106 monsters placed; a level-1 Warrior was killed by a Skeleton Captain within 30 seconds, with the monsters on Diablo II's scale (Zombie level 11). After Diablo's own numbers (2026-12-07, tools/d1_monster_numbers.py: Zombie level 1, 2 to 3 life in single player, 2 to 5 damage), the same Warrior, with no test bonus to his life, stood among the Zombies, Skeletons and a Skeleton Captain for 70 seconds with his life orb nearly full |
| Cathedral 2 | 2 | 139 | 2026-12-07: made (112 x 112, 2 exits, linked to 138 and 140); 103 monsters; types Skeleton Captain, Plague Eater, Devil Kin (two kinds), Ghoul, Corpse Captain |
| Cathedral 3 | 3 | 140 | 2026-12-07: made (2 exits, linked to 139 and 141); 143 monsters; types Black Death, Horror, Devil Kin, Burning Dead, Carver, Plague Eater; Cathedral tiles |
| Cathedral 4 | 4 | 141 | 2026-12-07: made (2 exits, linked to 140 and 142); 152 monsters; types Flesh Clan, Dark One (two kinds), Horror, Burning Dead, Overlord; Cathedral tiles |
| Catacombs 1 | 5 | 142 | 2026-12-07: made (3 exits: linked to 141 and 143; the third, Diablo's stairs straight to town, stays closed: "level 0 is not a Diablo I place"); 84 monsters; types Overlord, Stone Clan (two kinds), Bone Gasher; wide flat blue-grey areas beside the walls, to compare with Diablo's Catacombs |
| Catacombs 2 | 6 | 143 | 2026-12-07: made (2 exits, linked to 142 and 144); 86 monsters; types Fire Clan, Stone Clan, Horror, Gloom, Familiar; the same blue-grey areas as Catacombs 1 |
| Catacombs 3 | 7 | 144 | 2026-12-07: made (2 exits, linked to 143 and 145); 122 monsters; types Night Clan (two kinds), Mud Man, Familiar, Illusion Weaver; Halls of the Blind's level. Entered directly its grid hash was AA5DAA1E, made beside Catacombs 4 C521A3C3 (with "quests here: Blind"), same seed. Settled 2026-12-17: with one character (game seed 1767753603) it comes out 07F286A3 with "quests here: Blind" both ways (`-testlevel 144` and `-testlevel 145`), since every quest is in every game. The blue-grey bands again, outside the walled rooms where Diablo has solid rock |
| Catacombs 4 | 8 | 145 | 2026-12-07: made (2 exits, linked to 144 and 146; the same grid hash, 14B3E997, on two runs); 87 monsters; types Counselor, Fire Clan, Familiar; the blue-grey bands |
| Caves 1 | 9 | 146 | 2026-12-07: made (3 exits: linked to 145 and 147; the third, the stairs to town, closed as Catacombs 1's); 85 monsters; types Lava Lord, Illusion Weaver, Poison Spitter; Caves tiles with lava |
| Caves 2 | 10 | 147 | 2026-12-07: made (2 exits, linked to 146 and 148); 107 monsters; types Blood Stone, Flayed One, Pit Beast, Night Clan, Obsidian Lord; a pack around a unique Obsidian Lord on arrival, lava |
| Caves 3 | 11 | 148 | 2026-12-07: made (2 exits, linked to 147 and 149); 88 monsters; types Frost Charger, Flayed One, Pit Beast; Caves tiles with lava |
| Caves 4 | 12 | 149 | 2026-12-07: made (2 exits, linked to 148 and 150); 98 monsters; types Maelstorm, Death Wing |
| Hell 1 | 13 | 150 | 2026-12-07: made (3 exits: linked to 149 and 151; the third, the stairs to town, closed as on dungeon levels 5 and 9); 117 monsters; types Balrog, Fire Drake; Hell's tiles |
| Hell 2 | 14 | 151 | 2026-12-07: made (2 exits, linked to 150 and 152); 109 monsters; types Blood Knight, Fire Drake |
| Hell 3 | 15 | 152 | 2026-12-07: made with 1 exit (up to 151); 109 monsters; types Azure Drake, Snow Witch, Soul Burner. It had no way down then; since 2026-12-09 the stairs to level 16 open once Lazarus is dead, as in Diablo (the quests below). Its log's "quests here" line names only seven quests (Butcher, Leoric, the Banner, Blind, Valor, Bone, Warlord), not Lazarus, so it being empty here says nothing |
| Hell 4 | 16 | 153 | 2026-12-07: made (1 exit, which stays closed: "level 152 is not a Diablo I place ... with an exit leading back"); 165 monsters; types Advocate, Blood Knight, The Dark Lord (Diablo), Black Knight. Reached then only with `-testlevel`; since 2026-12-09 from Hell 3 (above) |
| Hive 1 | 17 | 154 | 2026-12-07: the level is made (112 x 112 squares, 2 exits) with the Hive's tiles; 87 monsters placed; a level-1 Warrior was killed within 30 seconds |
| Hive 2 | 18 | 155 | 2026-12-07: made (2 exits, linked to 154 and 156); 79 monsters; types Hork Spawn, The Shredded, Psychorb, Hellboar, Felltwin |
| Hive 3 | 19 | 156 | 2026-12-07: made (2 exits, linked to 155 and 157); 79 monsters; types Hork Spawn, Hork Demon, Spider Lord, Torchant, Venomtail |
| Hive 4 | 20 | 157 | 2026-12-07: made (1 exit, linked to 156); 87 monsters; types Hell Bug, Venomtail, Necromorb, Lashworm, Spider Lord. The game stopped on arrival ("Unrecoverable internal error ... at (1420)"): the Necromorb's explosion, Diablo's ex_red3, has a frame 289 wide, and Diablo II's sprites stop at 256. Fixed 2026-12-07 (tools/missile_pack.py fits such frames; ex_blu3 too): the level plays, its Necromorbs firing |
| Crypt 1 | 21 | 158 | 2026-12-07: made (2 exits: down to 159; the second, the way up, closed as level 0 is not a Darkening place: the Crypt is entered from Old Tristram's portal); 113 monsters; types Tomb Rat, Skullwing, Firebat |
| Crypt 2 | 22 | 159 | 2026-12-07: made (2 exits, linked to 158 and 160); 113 monsters; types Tomb Rat, Lich, Satyr Lord, Devil Kin Brute, Firebat |
| Crypt 3 | 23 | 160 | 2026-12-07: made (2 exits); types Flesh Thing, Crypt Demon, Arch Lich, Reaper. The game stopped on arrival as Crypt 4 was filled beside it (UnitRoom.cpp line 46): Crypt 4 lay past subtile X 65535, and a unit's position is kept in 16 bits. Fixed 2026-12-07 (tools/d1_levels.py lays the places out in rows): it plays |
| Crypt 4 | 24 | 161 | 2026-12-07: made (1 exit) when Crypt 3 is entered; 111 monsters; types Arch Lich, Na-Krul, Hellbat, Flesh Thing; plays (2026-12-07, after the fix above): Crypt tiles, its monsters |

## Quests

Built since 2026-12-08 (docs/AUDIT.md 3.1 lists each quest, how it is made and where it differs): Diablo's quest log, talk
and stores, the four quests' set levels, the stairs from 15 to 16 and the stairs up to town. The Jersey's Jersey and the
Little Girl stay out, as Hellfire's default has them, and Hellfire 1.01 has no code for the Wandering Trader. No quest has yet been played from start to end without
test shortcuts. "Not checked" below is about this table: some parts were seen in the test pass of 2026-12-13
(docs/HANDOFF.md).

| Quest | Diablo dungeon level | Hellfire | Seen in game |
|---|---|---|---|
| The Butcher | 2 |  | 2026-12-08: the Wounded Townsman by the Cathedral talks (TEXT_BUTCH9 in Diablo's quest box) and starts the quest; killing him (a test stand-in of his row, `-testdummy`) ends it, kept across a save and reload |
| Poisoned Water Supply | 2 |  | Not checked |
| The Curse of King Leoric | 3 |  | Not checked |
| Gharbad The Weak | 4 |  | Not checked |
| Ogden's Sign | 4 |  | Not checked |
| The Magic Rock | 5 |  | Not checked |
| Valor | 5 |  | Not checked |
| The Chamber of Bone | 6 |  | Not checked |
| Halls of the Blind | 7 |  | Not checked |
| Zhar the Mad | 8 |  | 2026-12-12 (a Barbarian, profile darkening, game seed 216342387, `-testlevel 145 -testsquare 32,29`): he stood in his library at 34,28 as "Zhar the Mad (talking)"; the first click showed TEXT_ZHAR1 in Diablo's quest box, the quest in the log, and his book made beside him (ModLog: a book of Lightning); the second, TEXT_ZHAR2, and he became the fighting Zhar where he stood; killing him ended the quest, still done after Save and Exit and a new game (the log empty in Old Tristram). In a second game no second book. Not checked: the book seen on the ground, the player's line on his death heard |
| Black Mushroom | 9 |  | Not checked |
| Anvil of Fury | 10 |  | Not checked |
| Warlord of Blood | 13 |  | 2026-12-12 (the same Barbarian, `-testlevel 150`): the Steel Tome at 47,83 showed TEXT_BLOODWAR in the quest box and put the quest in the log, and its read opened 17 squares of the hall (ModLog); the Warlord stood in it as "Warlord of Blood (talking)" (`-testsquare 40,38`, the level's other monsters left out by a test-only change); a click gave TEXT_WARLRD9 and he fought; his death ended the quest, still done after Save and Exit and a new game. Not checked: walking into the opened hall from the tome in one game, his speech heard, the townsfolk's Warlord lines |
| Lachdanan | 14 |  | 2026-12-12 (the Barbarian, with Iblis-Engine 0335): on Hell 2 (`-testlevel 151 -testsquare 41,65`) "Lachdanan (talking)" stood at 39,64; a click scrolled TEXT_VEIL9 (screenshot). On Hell 3 the elixir's place was 75,62 (ModLog), and dropping a potion beside it made the Golden Elixir there (Alt label "Golden Elixir"), which was picked up. Back on Hell 2 a click: "Lachdanan takes the Golden Elixir", TEXT_VEIL11 scrolled, the Veil of Steel and his treasure on the ground (Alt labels), "lachdanan: 1 laid to rest", and the quest log empty. Not checked: TEXT_VEIL10, the player's line on the elixir's pickup heard, the townsfolk's Lachdanan lines, a later game with the quest done |
| Diablo | 15 |  | 2026-12-09, the way down only (game seed 638883476, profile questtest; Lazarus's death stood in for by a test-only hook): level 15 generated with the pentagram closed and its way down at 43,63 ("the pentagram: 32 squares to open"); after the kill's code its 32 squares took the open pentagram's pieces (ModLog), and on Hell 3 the pentagram showed open and red, "Down to Diablo" under the cursor on it, exit 1 opened, and a click took the player to Hell 4 (he stayed there once Iblis-Engine 0164 kept him from being taken straight back up). Not checked: a real kill of Lazarus, Diablo's quest itself on level 16  Level 16's skull levers (2026-12-09, Hell 4, `-testlevel 153`, with the level's monsters left out by a test-only change): the switches stand at 37,35 (group 1), 75,34 (group 2), 34,66 and 34,78 (group 3) (ModLog "quest object darkening:switchskl"); a click on group 1's threw it, "22 squares changed (the first at 80,26)", and the level's grid before and after, dumped by a test-only build and drawn the way Diablo draws it, showed a wall opened at squares 80 to 83, 26 to 31 (diab2b's quarter over diab2a's). The opened squares weren't looked at in the game itself; groups 2 and 3 not tried; Diablo not fought Diablo's death (2026-12-09, his kill stood in for by a test-only hook on coming into Hell 4 from the pentagram): "quests: dktest killed Diablo: Diablo done; the ending diablo-warrior", the ending's movies asked for (a Bink stand-in first, which played, then DiabVic2, skipped: Smacker isn't read yet), and the game ended to the main menu with the character saved and Diablo's quest done. Not checked: a real kill, the other classes' movies|
| Archbishop Lazarus | 15 |  | 2026-12-09 (game seed 638883476, profile questtest): Cain took the staff ("quests: dktest: Archbishop Lazarus now active 1, var1 2, log 1"; TEXT_VILE1 shown). After Save and Exit, Hell 3 (`-testlevel 152 -testsquare 42,62`) had its red portal on the pentagram ("level 152 exit 3 leads to level 162"), "Portal to / The Unholy Altar" under the cursor as Diablo's CheckRportal. A click took the player into the lair (`-testlevel 162` for it alone): Vile1 and Vile2 on the Cathedral's tiles in L1_2's colours, the portal back named "Portal to / Hell Level 3" (Diablo: "level 15"). Lazarus, Red Vex, BlackJade, Advocates and Hell Spawn were there, thinking with Diablo's AI (ModLog). In the lair's open courtyard the player was hidden by the raised rock in front of him, which Diablo's see-through walls would show through (HANDOFF, problems; fixed 2026-12-09 with Iblis-Engine 0173). Not checked then: Lazarus's talk and the fight, his death opening the way to 16, the return to level 15. 2026-12-30 (Linux, test shortcuts): both books, the circle, the altar room and the fight; his death made Diablo's quest active and opened the pentagram's way down; on level 16 all four skull levers opened their ways. The film and the voice not checked (Linux plays neither here) |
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
their own pull requests (DECISIONS.md, "The base build").
