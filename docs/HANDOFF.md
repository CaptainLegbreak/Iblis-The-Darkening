# Handoff: Iblis: The Darkening (updated 2026-12-27)

For the next session, wherever it runs. Read `CLAUDE.md` (the rules), `README.md` (what the mod is), `docs/DECISIONS.md`
(the owner's rulings) and this file. Earlier handoffs are in this file's git history.


**Playtests load only The Darkening** (owner, 2026-12-17: "non darkening mods should not be getting used in your
playtests"): a profile with `iblis-darkening` alone. Other mods' art and faults (Scions' Huntress holds her bow upside down)
are their own projects' to fix.

**Swept for lost work** (owner, 2026-12-17: "make sure no fixes from the past got left behind"): every branch, unmerged PR
and merge of this repo and Iblis-Engine, every engine patch line against the built source, the tables' history, and the
pack against main's tools. Found: the cropped item pictures (restored the same day) and half of Iblis-Engine #605 (landed
as #664). The raw sprites, reconverted from the owner's Diablo and Hellfire files, match the pack. Not covered: Iblis-64
and Iblis-Codex, the PNG-made interface art, sounds and videos against their originals.

## 2026-12-26: where The Darkening 2 stands

The work since 2026-12-22 is the second version: Diablo's four classes made into Diablo II classes, built from this same repository with
`tools/engine_pack.py --classes diablo2`. Without that switch the pack is 1.0, which must go on playing as it did. docs/CLASS_TREES.md has all of
it: the owner's decisions, each skill's numbers, what was checked and what wasn't, and "Still to do".

**In:** Diablo II's strength for monsters and items, the cut monster families, the class items, the shops, stash and gambling, the uniques, and these skills:

| Class | Skills |
|---|---|
| Rogue, Warrior, Sorcerer | the design's, done on 2026-12-23, 24 and 25 |
| Monk, Fists | Open Hand, Sweeping Palm, Storm Palm, Gloom Rush, Acid Touch, Cyclone Palm, Bursting Palm, Spirit of the Order, Staff Sweep, Epiphany |
| Monk, Prayer | Serenity, Resurrect, Bell of Light |
| Monk, Shrines | Weird, Gloomy, Quiet, Holy, Cryptic and Spooky Blessing, Hidden Paths, Murphy's Curse: the Monk is complete (2026-12-28) |

**Waiting for the owner:** the fourth group of errands, "Errands (4)" (2026-12-30: Wirt's book, Adria's scrolls and device, Ogden's traveller). A cut quest he hasn't seen goes in `CUT_QUESTS_WAITING` in tools/engine_pack.py. A skill whose preview is with him goes in `WAITING` in tools/spell_pack.py, so that only a pack made with
`--preview-skills` has it; when he says yes, it comes out of there and its notes in docs/CLASS_TREES.md change.

**Next, in the owner's order:**
1. The other classes' skills marked "New." in "Three trees each": done (the Rogue's last, Thousand Cuts, 2026-12-29).
2. The eleven cut quests, one at a time (docs/CUT_QUESTS.md; begun 2026-12-29: Lair of the Worms is in; so is the Butcher's Old Chamber, with a stronger Butcher; Horazon's Sanctum is in; so is Lights in the Wood, Andariel's; so is the Island of the Sunless Sea; so is Shadowfang; so is The Fallen Angel; so is The Strange Map; so is Tremain's Charge; the first six of the eighteen Errands are in, native/src/errands.h, four more are in too; three more are in; four wait for his word; Pepin's demon is the last; the places are Belzebub's, that page's table), then the Black Reliquary in place of the open portal, then the Uber bosses.

**How the skills are done:** one at a time. One with something to see is shown to the owner from every direction, beside what it is modelled on, before it goes
into his game; a passive goes straight in. Its art must not cover the character (owner, 2026-12-26, of Bursting Palm's blood): draw it under everyone. **Cut graphics first**
(owner, 2026-12-28): an invented skill's picture is looked for among those Diablo II has and never uses, before one is drawn (docs/CUT_GRAPHICS.md lists them, `tools/cut_graphics.py` finds them again).

**The engine side:** Iblis-Engine's patches 0600 to 0647, all on its main and in its docs/DIFFERENCES.md. The next free number in this work's block is 0648.
(The engine asked at most 16 worn behaviours until 0627; now 64.)

**On the owner's PC** (`D:\Diablo II`, md5s read there 2026-12-26): `IblisEngine64-Darkening2.exe` 604f500a89ce0b06293571e3a9931ba8 and
`Mods\iblis-darkening-2.zip` 7b33a0bc4d8d7d533b7e7ba4309462c3, played with `Profiles\darkening2.txt`. They hold everything above but Staff Sweep. Each one
replaced is in `_old\DATE-darkening2-before-SKILL`. Other sessions install there too: compare the md5s first, and if they differ look at main before
putting anything over them. 1.0's own copy there hasn't been updated by this work.

**Building and testing it in the cloud:** tools/playtest/README.md, with the scripts themselves. Since 2026-12-27 also on the Linux build, which needs no Wine or MSVC: its section there.

**Never checked:** several players, bosses, sounds by ear, the first ranks in real play, a run from start to finish, and these builds on real Windows by a session.

## 2026-12-25: three trees of ten for each class (Darkening 2)

The owner said yes to a new layout of all four classes' trees. docs/CLASS_TREES.md, "Three trees each", has where each of the 120 skills stands and
what the 27 new ones do; mod/excel/skilldesc.d2.txt has all their squares, the unbuilt ones' too. Building a planned or new skill needs no
square chosen: fill in its text there and it takes its place.

## 2026-12-22: the classes as Diablo II classes, begun

`tools/engine_pack.py --classes diablo2` (docs/CLASS_TREES.md: what it changes and what is left). Tested only on the Linux
engine. The native code runs there since 2026-12-22: `native/linux/build.sh ENGINE/engine/include OUT` makes
`darkening.so` and `darkening_diablo.so`, to stand beside the DLLs in the pack's `native/` (Iblis-Engine 0500's loader). On
2026-12-23: Diablo II's strength and the cut monsters (docs/CLASS_TREES.md, "The strength"). The same day the owner had the Windows build set up in the cloud
(msvc-wine, MSVC 14.44.35207, Windows SDK 26100, Wine 11): the native code and Iblis Engine build there, and both versions run. A
character with the new version's items doesn't load in 1.0: it goes back to the menu. The art
pack's zips on the PC (`work\out\pack\*.zip`, 2026-12-13) are older than the folder: the 225 newer files were copied through
`D:\Diablo II\_old\2026-12-22-art-transfer.zip`.

## 1.0's line: 2026-12-18

**Where it stands: v0.1.0, a public beta** (owner, 2026-12-18: "its version v0.1", "this is a public beta release";
docs/DECISIONS.md, "Versions"). Every system of 1.0 is built: the classes, spells, levels, quests, stores, shrines and
the converter. What keeps it a beta: no one has played it through without test shortcuts, and most quests have only
been run with their states set by hand (docs/PLAYTHROUGH.md). A tester preview went to the owner first (below).

**Built on 2026-12-18**, each checked under Wine with The Darkening alone (the PR says how):
- **The player's converter** (docs/CONVERTER.md, #257 to #262; Iblis-Engine PR 673, the manifest's `"convert"`): the mod is code and
  tables only. At the first start, `darkening_convert.dll` makes every picture, sound and video from the player's own
  DIABDAT.MPQ, Hellfire's archives and Diablo II's d2data.mpq, into a cache under
  `%LOCALAPPDATA%\IblisEngine\Converted`. Its output matches the Python pack byte for byte.
- **The Hellfire switch**, D10 (#263, #264; Iblis-Engine 0435, 0437): docs/DECISIONS.md, "What is in this repository". Also
  Hellfire 1.01's town-warp rule: with Hellfire on, each warp also opens at character level 10, 15 or 20.
- **Shrines are Diablo's only** (#265; docs/AUDIT.md 3.2): no Diablo II overlay above them, Diablo II classes refused,
  goat shrines and cauldrons work.
- **Diablo's icons** for the skills of no class (scrolls, the invalid icon) on a Diablo class's skill picker (#266;
  Iblis-Engine 0438, the class's `"sharedSkillIcons"` art).
- **Scrolls:** Identify and Town Portal read with a right click (#266), and every Diablo scroll and Hellfire rune reads
  from the inventory and the belt (#268; Iblis-Engine 0440, manifest `"readScrolls"`). A targeted scroll waits for a
  left click to cast, and a right click cancels it; in town only skills.txt's InTown scrolls read.
- **Town speeds:** Diablo's classes walk and run at Old Tristram's speed in Diablo II's towns too (#267;
  Iblis-Engine 0439, class keys `"townWalkStep"` 400 and `"townRunStep"` 200).
- **The way in:** drawn as Diablo's red portal, and Diablo's Town Portal opens Diablo's portals (#255; Iblis-Engine
  0433). It stands in an empty corner of the Rogue Encampment, one spot per camp map (#256; Iblis-Engine 0434).
- **Engine fixes for the owner's report of 2026-12-17:**
  - Diablo's control panel no longer takes clicks on the character screen after a game, so OK and Delete Character
    work (Iblis-Engine 0431, PR 669).
  - At 640x480, the inventory, character sheet and spellbook fit above the control panel (Iblis-Engine 0432,
    PR 670).
  - The crash on leaving a game is fixed in Iblis-64's 0064 (Iblis-Engine PR 668). The owner's crash on repeated
    joins was never reproduced here.
  - The off-centre item pictures were a stale art pack (#254), and the converter now makes them.
- A test switch no longer casts for a dead player (Iblis-Engine 0436).

**The tester preview** (2026-12-18): `D:\Diablo II\_releases\IblisDarkening-Preview1.zip` (md5
b078cce22e310aa79e9680e2610b7908). It holds IblisEngine64.exe, an IblisEngine.ini (`-sdl -hud -profile darkening`),
`Profiles\darkening.txt`, `Mods\iblis-darkening.zip` (code and tables only) and README-Darkening.txt. It is not on
GitHub: this session's tag pushes and release calls get HTTP 403. The owner was given the tag commands:
`preview-1` here at b716fff, `darkening-preview-1` in Iblis-Engine at 08a3f65.

**The public beta download** (2026-12-18): `D:\Diablo II\_releases\IblisDarkening-0.1.0-beta.zip` (md5
2bc479d55bb5748ca7353bbb30b8980c), the preview's layout, unzipped straight into the Diablo II folder:
- `IblisEngine64.exe` (Iblis Engine 0.1.0, byte for byte its release) with its `LICENSE`, `NOTICE-*.txt` and
  `README-IblisEngine.txt`.
- `IblisEngine.ini` (`-sdl -hud -profile darkening`), `Profiles\darkening.txt` and `Mods\iblis-darkening.zip`: the
  preview's pack, built at b716fff. Only comments have changed in the tools since, nothing in `native/`, `convert/`,
  `mod/` or `rules/`.
- `LICENSE-Darkening-native.md` (native/LICENSE.md) and `README-Darkening.txt` (the preview's, as a beta, with the
  licences).
Checked under Wine in a folder holding only the game's archives, with the converter's cache moved aside:
- The first start converted 6821 files in about a minute.
- A new Warrior made from the Classes list, then the Rogue Encampment with Diablo's control panel.
- No errors in ModLog.txt.
Not published: the owner runs `gh release create` here (this session's release calls get HTTP 403).

**Iblis Engine 0.1.0** (2026-12-18, Iblis-Engine PRs 687 and 688, docs/RELEASES.md there): the engine alone, for
Windows x64 and Linux x64, in `D:\Diablo II\_releases\`. It has every patch the Darkening needs (through 0440).
For the Darkening this means:
- The engine checks for Diablo II's ten required MPQs at start, and names any that are missing.
- Zipped mods now unpack on Linux, but the Darkening still doesn't run there: its native code (`darkening_diablo.dll`,
  `darkening_convert.dll`) is Windows DLLs only, so the engine stops with "its converter ... didn't load".
- Not published yet: the owner runs the tag and `gh release` commands.

**Open from 2026-12-18:**
- The engine's start-up check doesn't cover `D2.LNG`. Without it, 1.14d stops entering a game with "Unable to start
  LNG manager" (found testing the beta in a folder of archives only). Every Diablo II folder has the file, but
  Iblis Engine 0.1.0's Linux readme says to copy only the .mpq files. That is a fix for Iblis-Engine.
- The player's pack holds 1212 COF files and two DS1s (Old Tristram's and the dungeons'). CLAUDE.md names COF and
  tiles among what never goes public. These are generated: the COFs are layer lists, frame counts and boxes from the
  pack tools, and the DS1s are blank floor grids (`write_ds1`). The converter plan put them in the player's pack
  (docs/CONVERTER.md, step 5). They are in the public beta: the owner's call.
- Once, the first right click on a Scroll of Nova did nothing. The same steps worked every time after, and it was
  never reproduced.
- Waiting on the owner: whether to delete `work\out` and `work\src` in the PC's `IBLIS_DARKENING_D1` folder (not
  deleted). The converter no longer needs them, but they are the reference it was checked against.
- `D:\Diablo II\README.txt` still says the zips hold converted art; offered, not asked for.
- #264 opened Hellfire's warps by character level, checked by the exits' state, the log and screenshots. Walking
  through an opened warp was not checked.

## Where it stands

**Version 1.0** is Diablo I and Hellfire as they were, played in Diablo II (docs/DECISIONS.md, "The base build", owner
2026-12-06). It runs on Iblis Engine (github.com/CaptainLegbreak/Iblis-Engine) as the mod `iblis-darkening`.

**Working, each checked in game under Wine** (docs/DECISIONS.md describes each, and the PRs say how they were checked):
- **Classes:** the four (Warrior, Rogue, Sorcerer, Monk), drawn from Diablo's own figures. The create screen's
  "Classes" list picks them (Iblis-Engine 0071).
- **Spells:** learned from books the Diablo way, with Diablo's Magic requirement shown and enforced. Runes and spell
  scrolls work.
- **Class skills:** each class's own (Repair, Trap Disarm, Recharge, Search) with Diablo's formulas. Repair and
  Recharge work on worn items too. Search is also a book spell ("Search Spell", shown as "Search").
- **Menus:** Diablo's spellbook (T) and character sheet (C) for the four.
- **Levels:** Diablo's 16 and Hellfire's 8, made by Devilution's own generators for the game's seed, with Diablo's
  monsters, AI, spells and missiles. Every level plays (`docs/PLAYTHROUGH.md`).

**The engine framework** (Iblis-Engine `docs/DARKENING.md`, steps D1 to D10):
- D1 to D7 are done.
- **D8, quests,** is built, from its plan in Iblis-Engine `docs/QUESTS.md`. How it went:
  - Q1, per-character mod state (engine/patches/0072);
  - Q2, quest events (0117);
  - Q3, exits and ways in (0118) and quest things: drops, monsters, sounds (0121);
  - Q6's talk: a talk event, `QuestTalkTaken`, `QuestText` in the talk box (0130), and Diablo's own quest box in
    the Darkening's places (0131; manifest `"uiArt"` `"questTextBox"`, `"questTextFont"`, `"questTextFontTable"`).
  - Q4, Diablo's quest log in the Darkening's places (0139): the QUESTS button opens it; the native code sends its
    lines on joining a game and after each change (`SendLog`).
- **The Darkening's quest code** is `native/src/darkening_quests.cpp` (`darkening.quests`). So far it opens Diablo's
  town warps (2026-12-08):
  - Coming into dungeon level 5, 9 or 13 sets the character's `pTownWarps` bit, kept in his state.
  - With Hellfire on, each warp also opens once the character is level 10, 15 or 20, as Hellfire 1.01's single-player
    InitTownTriggers does (2026-12-18, the owner's request); the bits stay the levels'.
  - Each time he comes into a Darkening place, his warps open: the level's stairs up (exit 2) and the town's warp
    down (Old Tristram's exits 1 to 3) as a pair.
  - Where it differs from Diablo is recorded in the file.
- **The Butcher** (2026-12-08): the Wounded Townsman lies by the Cathedral's stairs (24,32; `darkening.town`, Old
  Tristram's `level.populate`). The first talk shows TEXT_BUTCH9 with its speech in Diablo's quest box, at its
  speed (`QuestMessage`, with Devilution's `txtspd`), and makes the quest active; later
  talks give the player's own line; the Butcher's death ends it, and the state is kept with the character. His "fresh
  meat" is his monsounds row's Init, played as he comes into view. It shows in Diablo's quest log while active. Once it has
  begun, the townsman is the "Slain Townsman", lying still (Iblis-Engine 0140's QuestMonsterSwap, for the game).
- **Weather** (owner, 2026-12-08): Diablo II's rain stays in Old Tristram; the dungeons have none.
- **Diablo's stairs** (owner, 2026-12-08: the Cathedral's opening is Diablo's entrance, not a portal): every place has
  `"exitsAs": "stairs"` (Iblis-Engine 0134). Its exits' portals are not drawn, and walking into the doorway or onto
  the stairs takes the player through, as in Diablo. With the cursor on a stair (2026-12-08, Iblis-Engine 0144), Diablo's
  info box names it ("Down to dungeon", "Up to level %i"...) and a click walks there, from devilution trigs.cpp's piece
  lists, texts and checks, as `tools/d1_levels.py` `stair_labels` writes them into each exit. As Hellfire has it, the
  Hive's stairs down read "Down to level" with its level less 15. Not yet seen in a game: any level past Cathedral 1.
- **Hellfire's town, the Hive's and the Crypt's ways in** (2026-12-08): Old Tristram is built from Hellfire's town
  tiles (`nlevels\towndata`: Diablo's every pillar and frame unchanged, the Hive's and the Crypt's added;
  `tools/convert_levels.py`, so the art pack needs `tools/build.py` again), with the Hive and the Crypt closed in the
  map as Hellfire starts them (TownCloseHive, TownCloseGrave). Their open looks and the three town warps' are square
  sets (Iblis-Engine 0148) that `darkening.quests` puts in (TownLook): a warp's once its pTownWarps bit is set, as
  T_Pass3. The Hive and the Crypt are entered by Diablo's stairs, the town's exits 4 (80,62, "Down to Hive") and 5
  (36,24, "Down to Crypt"), linked to their first level's way up to town; the red portals are gone. Difference from
  Hellfire, until their quests are built: both are open from the start, as their ways in were (Hellfire: the Farmer's
  or Jersey's quest done; the grave's quest done or level 21 visited). Diablo's one-square ways (the Hive's bridge,
  the gravestones' gaps) are walkable since Iblis-Engine 0149.
- **Archbishop Lazarus, begun** (2026-12-08): level 15's Vile Stand (OperateLazStand) gives the Staff of Lazarus,
  and Cain takes it as TalkToTowner does (PlrHasItem, RemoveInvItem; Iblis-Engine 0155): TEXT_VILE1, the quest
  active with var1 2 and in the log, the store not opened that time. With the quest done (var1 7) his next talk gives
  TEXT_VILE3 and puts Diablo's quest in the log. The townsfolk's Lazarus lines
  (TEXT_VILE2 and the rest) show under "Talk to" while it is active.
- **Lazarus's lair** (2026-12-09): once Cain has the staff (var1 2 or more), level 15's exit 3 opens at Diablo's red
  portal square (2 * `_qtx` + 16, from DRLG_L4's pentagram) as a red portal among the level's stairs (Iblis-Engine
  0158, `"as": "portal"`), named "The Unholy Altar" as Diablo's CheckRportal names it. It leads to "Lazarus' Lair",
  Diablo's set level SL_VILEBETRAYER made by `darkening.dungeon` from the param "set:5" as LoadSetMap makes it (Vile1
  and Vile2 at 35,36, AddL1Objs, AddVileObjs; its items and shrines of dungeon level 15). Lazarus, Red Vex and BlackJade
  stand where Diablo's SetMapMonsters puts them. Killing Lazarus marks the quest done (var1 7) and Diablo's active. Differences from
  Diablo: the way back is a red portal at 35,32 from the start (Diablo opens it when Lazarus dies, M_StartKill), the
  player comes in on it (Diablo: 35,36) and goes back onto the portal on level 15 (Diablo: one square off it,
  `ReturnLvlX/Y`), and the portal back is named "Hell Level 3" (Diablo: "level 15").
- **Lazarus's altar room opens** (2026-12-30, both versions): until then the lair's two Books of Vileness did nothing, so its altar room stayed shut
  and Lazarus, and with him Diablo, could not be reached on foot. As in Diablo now (`LairEvent`): each book opens its half and takes the reader to the cell
  above; both read, the middle circle (35,36) opens the altar room and takes him before the altar; Lazarus's film (`fprst3.smk`), his speech (TEXT_VILE13),
  the south opens, and he, Red Vex and BlackJade fight (their minds waited for `_qvar1` 6). Needs Iblis-Engine 0649 (the circle; without it the second book
  does its work) and 0650 (the floor opened can be walked on). Differences from Diablo: a book counts from wherever it can be read, not only from its
  circle, and he fights as his speech starts, as the Warlord does.
- **Level 15's way down** (2026-12-09): level 15 is made with the pentagram closed (L4PENTA, Diablo's quest not active)
  and its exit 1 on the open pentagram's piece 370 (InitL4Triggers), closed in the manifest. When Lazarus dies, and
  whenever the player comes into level 15 or the lair after that, `darkening.quests` makes level 15 again for the
  game's seed (`DarkeningOpenPentagram`), puts L4PENTA2's pieces on the pentagram's 32 squares (Iblis-Engine 0161,
  `QuestLevelSquare`), and with Lazarus's quest done opens exit 1 to level 16 ("Down to Diablo" under the cursor, as
  trigs.cpp). Differences from Diablo: Diablo makes level 15 again with the open pentagram when the player next comes
  in; here the pentagram opens where the level stands, at once. A remote client would not see it (it draws the
  engine's copy of the level).
- **Level 16's skull levers** (2026-12-09): the levers (OBJ_LEVER) and level 16's skull switches (OBJ_SWITCHSKL) run
  Diablo's OperateLever on the level's objects as the players left them: once every switch of a group (_oVar8) is
  thrown, ObjChangeMap puts pdungeon's megatiles (DRLG_LoadDiabQuads' "b" quads) over its range, and each changed
  square goes to the engine (ObjectSetSquare, Iblis-Engine 0107), opening the way into that quarter of Diablo's
  level. The native `ObjIndex` was a stub returning 0, so AddDiabObjs' `SetObjMapRange` wrote every switch's group
  and range on object 0; it is setmaps.cpp's now. Since 2026-12-09 a thrown switch shows its next frame, as
  OperateLever's `_oAnimFrame++` (tools/object_pack.py gives the skull switch the step its name hid), and plays IS_LEVER.
- **Objects' sounds** (2026-12-09): devilution's `PlaySfxLoc` asks Iblis-Engine's `ObjectSound` (0175) for the sound's
  row, named by its file (sgSFX, `native/devilution/Source/effects_sfx.cpp`). Doors and levers get theirs from
  Devilution's own code. Barrels (Hellfire's pods and urns in the Hive and Crypt), chests, sarcophagi, skeleton books,
  bookcases and shrines get theirs from the Darkening's rewrites, placed as Diablo places them. A shrine uses IS_MAGIC,
  as OperateObject passes it. Checked: the skull lever's (ModLog, with a sound device). The others not yet heard.
- **Diablo's death** (2026-12-09): killing the Dark Lord marks Diablo's quest done in the character's state (Diablo's
  pDiabloKillLevel is the difficulty's block), then plays DoEnding's movies for the class (Warrior DiabVic2, Rogue
  DiabVic3, Sorcerer and Monk DiabVic1, then Diabend; manifest "cinematics", Iblis-Engine 0169) and the player leaves
  the game for the menu. The movies play since Iblis-64 #81 (merged into Iblis-Engine by #381): its x64/video reads
  Smacker, frame- and sample-exact with FFmpeg. Since 2026-12-09 the movies wait for Diablo's death as Diablo plays it
  (Iblis-Engine 0174, `QuestEnding`): every other monster of Hell 4 dies, the player's keys and clicks stop, his view
  goes to Diablo one square a tick, and after 140 ticks (seven seconds) the movies play. Not as Diablo: only monsters
  in rooms in play die, the player isn't made invulnerable meanwhile, and Diablo's light at his body isn't added.
- **The Cinematics screen's Diablo tab** (2026-12-09, the owner's request): the main menu's Cinematics screen has a
  second tab, "Diablo" (manifest "cinematicsTab", Iblis-Engine 0171), with Diablo's intro (diablo1.smk), Hellfire's
  (hellfire.smk) and the three victories (DiabVic2, DiabVic3, DiabVic1, each then Diabend), all open from the start.
  Differences from Diablo: M_DiabloDeath's slow fall and the other monsters on the level dying with him are not
  done (the movies start when he dies); loopdend.smk, which DoEnding loops under the music until a key, is left
  out. Not looked at yet: whether it opens the next difficulty, as Diablo's pDiabloKillLevel does.
- **Townsfolk** (2026-12-08; the owner's order: townsfolk before Lazarus, as Cain starts his quest): Old Tristram's
  people stand where InitTowners puts them (`darkening.town`): Griswold, Pepin, Ogden, Cain, Farnham, Adria,
  Gillian, Wirt, the three cows facing TownCowDir's ways, and Hellfire's Lester; Diablo's AnimOrder sequences are laid
  out as their frames (`mod/darkening/towner_anim.txt`, the exe's array, Griswold's 15, 5, 1 kept). A click walks to
  them and Diablo II's talk is kept from starting. Talking (2026-12-08, Iblis-Engine 0154's store box): each plays
  his greeting and opens his menu as TalkToTowner and StartStore do; "Talk to ..." lists his lines for the active
  quests in the log, "Gossip" and "Back", and Gossip scrolls one of his gossip texts, the same one until the player
  next comes into town (his _tSeed). Buying Griswold's basic items (2026-12-09, Iblis-Engine 0180 and 0181): each
  player's stock is made by Devilution's own `items.cpp` when he comes into town (SetupTownStores), and the list,
  its slider, the confirmation and the no-money screen are stores.cpp's; Yes gives the item identified and takes its
  price (native/CHANGES.md says what differs). Griswold's premium items too (2026-12-09, Iblis-Engine 0187: the item
  whole), magic items with the numbers Diablo drew, and Adria's items (2026-12-09; her staves' charges shown since
  Iblis-Engine 0191). Selling to Griswold and Adria (2026-12-09, Iblis-Engine 0198): each item made again as Diablo's to
  price it. Griswold's repairs, Adria's recharges and Cain's identifying (2026-12-09, Iblis-Engine 0301),
  Pepin's potions and Wirt's offer (2026-12-09): all of Diablo's stores are built. Not yet: Diablo's first-talk quest messages, which come with each quest (Ogden's TEXT_INTRO can't show in
  Diablo: the player has always been in town, `_pLvlVisited[0]`). Pepin heals the player as his menu opens, as
  Hellfire's S_StartHealer does, with IS_CAST8 when he was hurt (2026-12-09, through Iblis-Engine 0176). A click on a
  cow plays CowSFX's moos and, from the eighth click, the player's own lines; a click while the last one still plays
  does nothing (its length read from the .wav), and talking to a townsperson starts the count again, as TownerTalk
  does. Pepin's menu is Hellfire's (no "Receive healing"). Not placed: the
  Complete Nut and Celia (Hellfire places them only with its UseCowFarmer and UseTheoQuest settings, off by default).
- **Sprite tokens** (2026-12-08): Diablo II's sprite cache keys a sprite by its tokens and not its unit type, so a
  monster's token is never an object's (Diablo II's or the Darkening's). The townsman first had XN, also Diablo II's
  RockPIle object's token, and was drawn only now and then; with his own art under another token (V7, or for the
  test Q0 and XM) he was drawn every frame. Which unit shared his cache entry was not found. `tools/monster_pack.py`
  and `tools/object_pack.py` now keep their tokens apart (monster tokens also run on past J, to Z, V, K, W, Y, U).
- **D9, Diablo's screens:** talk and all the stores are built, as above. Skipped for now (owner, 2026-12-15): the gold
  box, item boxes and ground labels. **D10 (the Hellfire switch)** is built (2026-12-18, above).

**The quests:** every quest Diablo has, and Hellfire's that its default turns on, are built, with the four set levels, the stairs from
15 to 16 and the Hive's and the Crypt's ways in (docs/AUDIT.md 3.1: each one, and where it differs). Not done yet: playing them
through without test shortcuts; docs/PLAYTHROUGH.md records what has been seen in game.

## Building first, testing after (owner, 2026-12-13)

The owner's call on 2026-12-13: finish building the mod, then test it all; and (same day) 1.0 is Diablo's behaviour
1:1, so every gap gets closed, engine work included. That day's work (the Farmer's Orchard, the Defiler, Grave Matters,
Ogden's Sign, the Black Mushroom, Na-Krul, the Cornerstone, Diablo's first-visit lines and his spell list) and its engine patches,
Iblis-Engine 0337 to 0349, are all on main in both repositories.

**Test pass, 2026-12-13 (under Wine here, the art pack copied from the PC):**
- Works: the game starts with the Darkening; a Warrior made from the Classes list; the red portal to Old Tristram;
  Diablo's control panel; Diablo's spell list (fixed in game: Diablo II's base skills and empty scroll skills left
  out, no doubled "Scroll of"); its hover frames and info box lines; the Cathedral Map's picture (fixed in game: its
  event type clashed with the Herald line's 116, now 117) closing on a click; the first-visit line on Cathedral 1
  (logged); the light radius in Cathedral 1; the Rune Bomb on the Hive's square (used up, the Hive's way opens).
- Fixed on the way: `tools/engine_pack.py` copied the art pack's old `data\local` string tables (no CRC), and 1.14d
  halted at start (STRTABLE_LoadTblFile); QuestMissile now sends to every client.
- Fixed after (owner's request, 2026-12-13): the Classes button (Iblis-Engine 0350: a click opens the list and it
  stays); the braziers' flames sit on their stands as in Diablo (`tools/object_pack.py` moves every object's frames 24
  pixels down: Diablo's square corner against an object's sub-tile point, 16, plus the 8 Diablo II draws units above
  the floor's reckoning, PLAYER_GetScreenOffsetY; monsters, players and missiles stand mid-sub-tile and need 16;
  checked against the owner's Diablo screenshot; doors not yet looked at since).
- Fixed: the Rune Bomb's explosions weren't drawn. `tools/missile_pack.py` gave d1_hive_exp SrcTown and CltSrcTown
  1, but those are the frame a missile jumps to when its source is in town (a spell fizzling there), so each ended on
  its next frame; now 0, and its light is Hellfire's radius 8. Seen in game with the explosions made beside the
  Warrior (a TEST ONLY build, now removed): both drawn, lasting their 19 frames. Not yet seen at the Hive itself, which
  `-testsquare` can't reach from the red portal. (The stock fireball tried earlier was in town, where it is not
  allowed: removed on arrival, as Diablo II does.)
- The explosions looked dim in the town: the screenshots had caught their last frames, which in Diablo's own art cool to
  dark red (each frame's colours compared with Diablo's town palette). Missiles are now drawn at their art's own
  brightness in every place, as Diablo draws them (Iblis-Engine 0352, `"unlitMissiles"`): in Cathedral 1 the
  explosions show bright where Diablo II's light dimmed them.
- The black beside Diablo's panels (with the inventory or character sheet open, the rest of that half of the view):
  Diablo II's rules, the owner on 2026-12-14 (docs/DECISIONS.md, "The interface by place"); no change.
- Walls (2026-12-13, the owner: "the walls in the dungeon are all see through and look wrong", with a Diablo
  screenshot of the Butcher's room): the far walls were drawn but black, Diablo II's light stopping at walls; now lit
  by distance as Diablo lights (Iblis-Engine 0353, `"lightThroughWalls"`). The see-through walls follow Diablo's rule
  (Iblis-Engine 0173): a wall or column with the see-through flag in a region the player sees, so the near walls of a
  room in view and the columns of the player's own region are meshed, the far walls solid.
- Doors (2026-12-13, since the objects moved 24 pixels down): Cathedral 1's doors at 38,31 and 37,32 sit in their
  wall's arches, and one opens on a click; seen only drawn see-through, with no Diablo picture of a door to compare.
- Quests run (quest states set by hand in the character's state file):
  - Ogden's Sign at var1 3: level 4's 52 squares change. Diablo adds no door or light pieces at stages 2 and 3 (its
    duplicates there are invisible).
  - The Black Mushroom: the Fungal Tome is made on Diablo's square on level 9 once its room loads.
  - Na-Krul done: his door opens on entry.
  - The Cornerstone: an item put down beside the stone is kept between games and laid back by the stone in the next
    game; picking it up clears it. Fixed on the way, Iblis-Engine 0351: a pickup into the inventory sent no event, and
    Diablo II lays the item on the nearest free sub-tile (here four squares off the stone), so it is now known by its
    unit (QuestItemLaid).
  - Grave Matters: the Cathedral Map put down on the Crypt's entrance (37,22) is used up, the quest is done, the
    Crypt's entrance opens in place and its stairs lead down to Crypt 1. Fixed on the way: the art pack's town
    (`work\out\d2\levels\town` and the pack made from it, 2026-11-30) predated `tools/convert_levels.py`'s
    Hellfire town tiles and open looks, so no warp, Hive or Crypt ever changed look; the town was converted again
    from the extracted Hellfire and Diablo files and put into `work\out\pack\darkening\...\levels\town` on the
    owner's PC (the old one in `levels\_old\town`). `work\out\d2\levels` there still holds the old town: run
    `tools/convert_levels.py` again before the next pack build (`tools/d1_levels.py` now warns about a town without
    `square_sets`).

Owner, 2026-12-13: Diablo's game menu and options aren't needed (Diablo II's stay); test now, before building more.

The test pass needs the art pack on the container (the PC's Cowork disk was full on 2026-12-13) or a session on the
PC; `tools/engine_pack.py` now also packs MapOfDoom.dc6 (MapZtown.CEL) and SpellPickerFrames.dc6 (spelicon.cel).

**Test pass, 2026-12-15 (under Wine here, after the owner's "finish the spells ... item light ... scrambled colors"):**
- Reflect: with a zombie made beside the Warrior and left free to attack (a TEST ONLY engine build, now removed), each
  blow spends one charge and sends 20 to 29 percent back (logged: 103 of 432, 145 of 661, 192 of 741 in 256ths).
- Infravision: a zombie standing in the dark in Cathedral 1 is drawn dim without the state and bright red at full light
  with it. Engine 0380 alone never fired (1.14d keeps the light in the colour's low byte); Iblis-Engine 0382 fixes it.
- Palettes: Cathedral 1 and Cathedral 4 with the same seed get different palettes (Diablo's l1_3 and l1_1 for that seed).
- Load time: 1.1 to 1.5 seconds a game, seven games in a row, with Iblis-Engine 0375 (it was 3 to 53 and growing).
- Not yet seen in a game: Telekinesis on a chest or an item, the braziers' new light, a trap hitting a monster.
- Found on the way: every run today with the test character made the same Cathedral 1 (seed 1639697300 in the last
  run's log); whether each new single-player game should get a new seed here is not yet checked.

## What's next, in order

**2026-12-15, the owner's "Skip 3 4, do the rest"** of that day's list:
- Done: wall traps aimed as Diablo's (Iblis-Engine 0386); the nine held-back uniques (0387 to 0390: all 111 in);
  Berserk's exceptions (0393), Reflect's charges saved (0392), Diablo's four fountains; and, found while testing,
  monsters' fire, lightning and magic damage, which had done nothing (0391, every Darkening monster being NoRatio).
- Skipped by the owner: Diablo's title and character screens (3), and the gold box, item boxes and ground labels (4).
- Still open from it: the quest playthrough without shortcuts (only a real play-through can do it); in-game checks
  of Telekinesis on a chest or item, the braziers' light, a trap's shot hitting a monster, Golem's charges from the
  Rod of Onan, the demon armour bonus and the monster hit sounds; the fountains in a game (none came up in the levels
  searched); the transfer rings' text on the item.
- Checked under Wine on 2026-12-17 (test switches, The Darkening alone):
  - Bone Chain Armor's text reads "extra AC vs undead", as Hellfire's. The transfer rings' and amulet's strings
    ("%d%% Health moved to Mana", "%d%% Mana moved to Health", Hellfire's) and "extra AC vs demons" are in the
    pack. `-testunique` picks among a base item's uniques at random, so the rings never came up to be seen.
  - The four fountains (objects 642, 652, 657, 658) are placed and drawn; their effects were not seen.
  - Telekinesis cast at a test dummy shows its flash; on a chest it was not seen (the click went to a monster).
    Golem was cast, but no golem could be told apart in the shots.
  - Not checkable here: the hit sounds (no audio under Xvfb), a trap hitting a monster (no switch places one), the
    braziers' light and the player's light against Diablo's (no Diablo picture to compare with; in code the player's
    light is Diablo's radius 10, dark at 11).

The audit of 2026-12-10 (docs/AUDIT.md) lists every difference from Diablo found so far, and what the owner has to
decide (its section 4); its suggested order comes first.

1. **The quests in game:** each played through as a player would, without test shortcuts, and recorded in
   `docs/PLAYTHROUGH.md`. The quest code itself is built.
2. **Problems found** (docs/PLAYTHROUGH.md):
   - Fixed 2026-12-08: the square floor tiles the owner saw (the light stepping at the squares' edges). Iblis-Engine
     0137 blends each square's light from its corners (the owner's choice: keep Diablo II's lighting).
   - Catacombs 1 to 4 show flat blue-grey bands outside the walled rooms, where Diablo has solid rock (2026-12-07).
     Since the levels went dark (2026-12-09) the space outside is black; seen 2026-12-10 in Catacombs 1 only a
     checkered grey area outside a wall, likely the see-through walls (Iblis-Engine 0173), to compare with Diablo.
   - Hive 1 (2026-12-08): two screenshots seemed to show floor only and no player. Looked into the same day: Hive 1's
     grid (dumped by a test-only build) drawn the way Diablo draws it, whole pillars back to front, gives the same
     picture. The honeycomb is the Hive's walls (blocking pillars 4 to 6 blocks high) and the player stood just
     behind one, hidden from the waist down. L6's SOL has no see-through bits, so Hellfire doesn't fade these walls
     either. Not a fault.
   - Lazarus's lair (2026-12-09): the player is hidden wherever raised rock stands in front of him, as in the lair's
     courtyard where he comes in (35,32 and 35,36). The dumped grid drawn the way Diablo draws it gives the same
     picture. Diablo shows him through those pillars: their SOL has the see-through bit (8), and the lair's
     transparency regions come from Vile1.DUN (`DRLG_SetMapTrans`; an earlier note here said every square was region
     0, which was wrong: region 0 never fades). Fixed 2026-12-09: Iblis-Engine 0173 draws Diablo I's see-through
     walls, and the Darkening gives it every level's regions, the lair's from Vile1.DUN as Diablo does. Seen in the
     lair's courtyard and in Cathedral 1: the rock and walls in front of the player are checkered, and he shows
     through.
   - Every Darkening level shows Diablo II's "Entering Tristram" when the player comes in (seen 2026-12-09 on Hell 3
     and Hell 4): the levels' rows have `EntryFile` A1L39, Diablo II's Tristram's. Diablo shows no such line.
     Fixed 2026-12-09: the rows name no `EntryFile` (`tools/d1_levels.py`), so the engine draws none. Seen on the
     stairs from Cathedral 1 to 2: no picture, where the old rows put "Entering Tristram" up for two seconds.
   - Catacombs 3's grid differed when entered directly and when made beside Catacombs 4 ("quests here: Blind" only
     one way). Settled 2026-12-17: the same seed gives the same grid (07F286A3) and the Blind quest both ways
     (docs/PLAYTHROUGH.md).
   - Diablo's text in the store box, the quest box and the quest log went up and down letter by letter (the owner,
     2026-12-09, at 1920 x 1080). The fonts' letters had been cut to their own rows and packed with no height above
     the line. Fixed the same day: `tools/engine_pack.py` keeps each letter's offset (SmalText.CEL, MedTextS.CEL).
   - Diablo's items showed in wrong colours in the inventory and sat off their squares (the owner, 2026-12-09, at 1920
     x 1080 on his PC). The pictures and drop animations kept Diablo's colour numbers, drawn in Diablo II's palette, and
     were cut to their pixels, where Diablo II draws a grid item's picture from its cells' top left corner. Fixed the
     same day: the pictures are cut at Diablo's full size (`tools/translate_items.py`, from the rows' invwidth and
     invheight) and the pack gives them Diablo II's nearest colours (`tools/engine_pack.py`). Thirteen uniques' own
     pictures are bigger than their base's squares (Spinecutter's is 2 squares wide on a 1-wide Long Sword) and spill
     over the next square, as Diablo II's slot is the base's.
   - The Cathedral wasn't dark (the owner, 2026-12-09): the dungeon levels' rows gave no colour (Red, Green, Blue 0),
     so Diablo II lit them with the act's outdoor light (D2Client SCMD_GetRoomLight). Fixed the same day: they give
     white at intensity 0, as Diablo II's own inside levels do (`tools/d1_levels.py`), so only the lights show (the
     player's radius, torches, missiles). Seen in Cathedral 1 at 1920 x 1080: black beyond the player's light. Not
     compared yet: the light's radius against Diablo's 10 squares.
   - Blue sigils in the Cathedral (the owner, 2026-12-09): every floor brazier (Diablo's OBJ_L1LIGHT) came out as
     Diablo II's "arcane thing" from the Arcane Sanctuary. 1.14d's objects.txt has an "Expansion" line that is no
     row, so its rows end at 572 and the 9 placeholder rows put the Darkening's first row, the brazier, at 582: the
     arcane symbol's spawner. Fixed the same day: 10 placeholders (`tools/object_pack.py`), so the Darkening's rows
     start at 583; `tools/install_pack.sh` installs `data/global/excel` (objtype.txt) too, which must match. Seen in
     Cathedral 1: the stands show their flames, logged as row 583. Not fixed: each flame floats about two squares
     above its stand's bowl (Diablo puts it in the bowl).
   - Running in Old Tristram showed Diablo's dungeon walk (the owner, 2026-12-09: in a town the player uses his town
     walk). Diablo has no run; Diablo II's RN is drawn with the dungeon walk. Since 2026-12-10 the classes say
     `"townWalk": true` (`tools/engine_pack.py`; Iblis-Engine 0308): in a town a run is the town walk (TW).
   - The player didn't show his weapon (the owner, 2026-12-09): every Darkening weapon row had no `component`, and
     Diablo II takes the weapon class only from an item drawn in a hand (5 or 6; D2Common
     COMPOSIT_GetWeaponClassCode), so a Warrior with a short sword and buckler was drawn with empty hands (`lis...hth`).
     Fixed 2026-12-10: `tools/engine_pack.py` gives weapons 5, bows 6, as Diablo II's own rows. Seen in Cathedral 1:
     the Warrior's files are now `lis...1hs`, his sword drawn.
   - Diablo's automap in its levels (the owner, 2026-12-09). Since 2026-12-10 the dungeon levels name
     `"automap": "darkening.automap"` (`tools/d1_levels.py`; Iblis-Engine 0309): Tab shows Diablo's map (its AMP's
     wall shapes, doors, stairs, dirt; the orange arrow), learned as the player sees, kept per level for the game.
     Since 2026-12-15 kept between games (owner: "save the auto map"; `<name>.iblis-darkening.automap` beside the save,
     Iblis-Engine 0385) and Old Tristram has one (DevilutionX's). Not yet: scrolling and zoom.
   - With the levels dark, every level but Cathedral 1 was black, the player's light lighting nothing (found
     2026-12-10): Diablo II's light keeps positions signed 16-bit, and the places lay past 32768 subtiles (6553 tiles).
     Fixed the same day: `tools/d1_levels.py` lays them 100 tiles apart from X 5300, 12 to a row, all below it. Seen:
     Cathedral 2, Catacombs 1 and two later levels lit around the player.
   - No Diablo sounds (the owner, 2026-12-09; 2026-12-10: "no d1 noises", object breaking heard). Two causes, found
     2026-12-10 with a test-only log of D2Client's SOUNDINST_PlaySound and a recording of the game's output:
     - 1,125 of Diablo's sounds are 8-bit and a few are at 11,025 or 44,100 Hz; Diablo II plays only 16-bit 22,050 Hz
       WAVs (D2Client SOUNDINST_ReadWaveFormat marks any other failed, so it never plays). Fixed: `tools/d2_wav.py`
       rewrites them, same waveform and length (`tools/engine_pack.py` runs it on the pack's sounds and Diablo's
       media; `tools/install_pack.sh` installs `data/global/sfx`). 1,133 rewritten; all 1,408 are now 16-bit 22,050 Hz.
     - The monsters had no sounds: their rows named no monsounds set (held until now). Since 2026-12-10 each names its
       kind's set (`tools/translate_sounds.py`'s, `mod/excel/monsounds.txt`) through `monster_pack.sound_rows`: the
       attack sound on the hit frame, every time (Devilution M_DoAttack, M_DoRAttack), as Diablo II's weapon sound
       (Weapon1/2, delayed by Wea1Del animation frames, so on the hit frame at any speed; Attack1 would play only on a
       chance), the hit and death sounds, the special one in S1, and the Butcher's "fresh meat" as before. A set whose
       monsters strike on different frames gets a row each (57 rows for 242 monsters).
     - Seen and heard (2026-12-10, Cathedral 1, recorded): the Fallen's attack sounds, 14 times as they struck, each
       matching Diablo's falla1/falla2.wav at 0.95 to 1.00. Since heard (2026-12-10): the Fallen's death (falld1.wav
       at 1.00, falld2.wav at 0.85) and Pepin's greeting (healer37.wav, streamed). Not heard yet: the hit and special
       sounds.
     - Diablo's music (2026-12-10): the places had Diablo II's Tristram environment (`SoundEnv` 3: Act I's Tristram
       song, birds, rain and wind) everywhere. Each place now names a sound environment of the Darkening's whose song is
       Diablo's track for it (`tools/d1_levels.py` MUSIC, as Devilution's LoadGameLevel picks it: DTowne in Old
       Tristram, DLvlA to DLvlD, Hellfire's hive DLvlF and crypt DLvlE, Lazarus's lair DLvlA), with no ambience
       (Iblis-Engine 0310; `tools/engine_pack.py` music_environs). The tracks moved to `data/global/sfx/darkening/music`,
       where Diablo II reads a sounds.txt row's file. Heard (recorded): DTowne in Old Tristram, DLvlA in Cathedral 1.
     - The classes spoke and stepped as their Diablo II bases (the Warrior grunted as the Barbarian, HeavyDirt
       footsteps). Since 2026-12-10 each class has a `soundPrefix` (d1war, d1rog, d1sor, d1mon; Iblis-Engine 0009 and
       #461) and `tools/engine_pack.py` voice_rows gives a row for every one of its base's sounds and every footstep:
       Diablo's line where Diablo has one for the event (mod/darkening/class_sounds.txt; hurt now has both takes,
       69 and 69B, as RndSFX picks), the rest silent (Volume 0), and Diablo's Walk1.wav for the footsteps, which Diablo
       1.09 plays as a player walks (Hellfire plays none; best judgement, Claude, 2026-12-10, as the voices are
       Diablo's). Heard (recorded, Cathedral 1): the Warrior's warior69/wario69b as the Fallen struck him, Walk1 as he
       walked.
   - Found buying Griswold's premium items (2026-12-09), not fixed yet:
     - Diablo II gives the bases things Diablo's don't have: every staff a staff skill (a Garnet War Staff had "+2 to
       Inferno (Sorceress Only)") and the staves' and maces' +50% damage to undead. These come from the bases' rows, so
       the drop has them too. (The Short Bow's "Two-Hand Damage: 0 to 1" was fixed 2026-12-11: the bows' damage is in
       the two-hand columns, and the Diablo classes' bows need no arrows, Iblis-Engine 0324.)
     - The drop's items could still be made ethereal or socketed (Iblis-Engine 0187 did this only for a bought item).
       Fixed 2026-12-11: Iblis-Engine 0326 makes a mod's drop as named, and neither it nor a bought item gets a Diablo
       II staff skill.
     - With the inventory open, a square of scrambled colours shows at the bottom right of the screen, right of the
       control panel's spell button (seen with and without a bought item).
     - A staff whose spell's skill waits on the engine would come without its charges (none seen in Adria's stock).
     - Every magic row is in: Jester's, devastation, peril, Doppelganger's and decay since 2026-12-14 (Iblis-Engine
       0359 to 0362). Plentiful, Bountiful, corruption, Angel's, Arch-Angel's and thieves
       are in since 2026-12-10 (docs/AUDIT.md 3).
3. **Diablo's objects** (docs/AUDIT.md 2.1): steps 1 to 3 done, and step 4's barrels, chests and sarcophagi (Diablo's
   own code through Iblis-Engine's `object.operate`, 0103). Books, racks, doors and step 5 (`InitItems`) done too. Every shrine single player can meet is
   done, and the traps and levers (docs/AUDIT.md 3.2).
4. **Diablo's spell list** as the right-hand picker: done 2026-12-13 (`docs/SPELL_LIST.md`).
5. **Open questions to the owner** (2026-12-07), not answered yet:
   - One plans document per mod, from the rulings made in chat: in the repos, or on his Drive?

## What you need from the owner's PC

These are never in a repo.
- **Diablo and Hellfire** (his GOG copy): the extracted archives and the converted output live in
  `C:\Users\Capta\Desktop\Diablo Mod\IBLIS_DARKENING_D1\`:
  - `extracted\`: diabdat, hellfire, hfmonk;
  - `work\out\`: the layer-1 tables in `tables\`, layer 2 in `d2\`, the art pack in `pack\`, the listfile.
  - The converter's input: the GOG copy under `C:\Program Files (x86)\GOG Galaxy\Games\Diablo` (DIABDAT.MPQ md5
    011bc6518e6166206231080a4440b373; Hellfire's archives in its `hellfire` folder). Connected to sessions read-only.
  - The art pack in `work\out\pack\darkening` is now only the reference the converter is checked against
    (docs/CONVERTER.md, "Building and checking it"), and what `tools/convert_recipe.py` reads. Players never get it.
  - The art pack was stale until 2026-12-18 (found by a session after the owner saw items off-centre): its
    `art\data\inv\classic\` panels were the old expanded ones (gloves, boots, belt), and 201 of its item pictures
    in `data\global\items\darkening\inv` were cropped short of whole 28-pixel squares, which stops a full build.
    Both were remade: the panels by `tools/classic_inventory.py` (layout `diablo`, Diablo's own panel), the pictures
    by `tools/translate_items.py` and `write_pictures` at mod/excel's invwidth and invheight. The old ones are in
    `work\out\pack\_old\2026-12-18-*`. Build with `--art` every time: a tables-only build leaves out the music rows
    and fails on soundenviron.txt.
  - A session without that folder can't rerun `tools/darkening.py` or the translators. It can only edit their
    outputs in `mod/` by hand, and must say so.
- **Diablo II 1.14d:** `D:\Diablo II` (the MPQs, `Patch_D2.mpq`, the palette at `data/global/palette/act1/pal.dat`
  inside `d2data.mpq`).
- **The stock 1.14d Game.exe** for the replay check (md5 `2b3600c1…`).
- **The one engine** (owner, 2026-12-16: no launchers, no exe per mod): `D:\Diablo II\IblisEngine64.exe`, built from
  Iblis-Engine's main. Never install `IblisEngine64-<mod>.exe` or a `.bat`. Each mod is `Mods\<id>.zip` (or a folder),
  picked on the engine's Mods screen, which shows its manifest's name, author and description; the choice is kept as
  `Profiles\<name>.txt` and `IblisEngine.ini`'s `-profile`. What an install replaces goes to `_old\<date>-<why>\`. An
  exe there may be another session's: find what it was built from before replacing it.
- **What is installed there** (looked at 2026-12-18, evening):
  - `IblisEngine64.exe` is Iblis-Engine main 08a3f65 (md5 f1475f4b3a2407c73da0fcd9ed25f442). It predates 0.1.0, so
    it lacks the missing-files check and the Linux zip fix, neither of which the Darkening needs on Windows.
  - `Mods\iblis-darkening.zip` is code and tables only, built at b716fff (md5 d5e866dbb08752147f203d2e5ea74f0e).
    Also in Mods: `iblis-resurrected.zip`, and the `iblis-scions` and `iblis-mounts` folders.
  - `IblisEngine.ini` is `-sdl -hud -profile iblis`. The profile `iblis` now loads `iblis-darkening` alone, and so
    does `darkening`.
  - `_old\2026-12-18-before-*` holds what each of that day's installs replaced.
  - `IblisCrash.txt` holds that day's runs, all ending in ExitProcess(0): no crash since the install.

## Building

- **The engine:** Iblis-Engine `docs/PORT_COMPILE.md` and `docs/X64_LINK.md`. Off Windows, MSVC runs under
  msvc-wine: set `WINEPREFIX` to its prefix and put its `bin/x64` on `PATH`. Then
  `python3 tools/x64_apply.py && ninja -C build`. `x64_apply.py` re-applies the whole tree and wipes edits in
  `x64/tree`, so keep tree edits in a script.
- **The native code:** `native/README.md`, "Building" (cmake against Iblis-Engine's `engine/include`).
- **The pack for players** (what the PC has; code and tables, no art):

      python3 tools/engine_pack.py --out <out> --art <work/out/pack/darkening> --d2-pal <act1 pal.dat> \
          --native native/build --d2-data <Diablo II folder> --convert convert/build
      python3 tools/zip_pack.py <out> <Mods>/iblis-darkening.zip

  `--art` is still given: the pack's tables are checked against it, and the recipe leaves out every file the converter
  makes (docs/CONVERTER.md). `native/build` must hold both `darkening_diablo.dll` and `darkening_convert.dll`. Replace
  a PC install by moving the old zip to `_old\<date>-<why>\` first.
- **The full pack, art included** (`tools/install_pack.sh`, below), is the reference build: the converter is checked
  against it, and it is quicker for testing art changes. Never give it to players.
- **The full pack, installed into a game folder:**
  `ZIP=1 ART=<work/out/pack/darkening> D2PAL=<act1 pal.dat> GAME=<Diablo II folder> tools/install_pack.sh`: the whole
  pack as one `Mods/iblis-darkening.zip`, the owner's install since 2026-12-15 (needs Iblis-Engine with the zip mod's
  native folder unpacked whole, for `darkening_diablo.dll`). Without `ZIP=1` it installs the folder; add `FULL=1`
  the first time, so the art goes in too. Beware: a folder install without `FULL=1` keeps the art already there, so art
  rebuilt since (the classic inventory panels of 2026-12-15) never reached it; the zip always carries the whole pack.

## Testing

- **Driving the game** (Iblis-Engine `tools/x64_drive.py`, `docs/X64_RUN.md`): it runs the built engine under Wine in
  Xvfb `:77` at 1024x768. Its steps are `wait:S`, `click:X,Y`, `rclick`, `move`, `key:NAME`, `shot:NAME` (to
  `/tmp/drive_NAME.png`), all in the 1024x768 frame, where the 800x600 game sits at (112,96).
- **Into a game:** `wait:60 click:512,405 wait:6 click:560,230 wait:1 key:Return` (Single Player, the first
  character, OK). Save and Exit is `key:Escape wait:2 click:512,357`.
  - Create New is `click:230,597`. The Classes list is `click:208,610`, and its Monk row `click:208,470`.
  - Give the first wait 60 seconds, or 85 after a fresh start of Wine: shorter, and the game may still be on the
    title screen.
  - Set `WINEPREFIX` to the game's 64-bit prefix (here `/root/.wine-game`, where the test profiles are) and
    `WINEARCH=win64`. Without it, Wine says "Bad EXE format" and the game never starts.
- **Test switches** (Iblis-Engine `docs/MODDING.md`, "Test switches"):
  - `-testlevel N`: the Darkening's places are 137 (Old Tristram), 138 to 153 (Cathedral 1 to Hell 4) and 154 to 161
    (Hive 1 to Crypt 4).
  - `-testdummy`, `-testuse` (a skill id is its `patches/base/skills.patch.txt` line plus 355), `-testitem`, and
    `-teststat` (e.g. `7,256000,6,256000` for 1000 life).
  - Add `-modlog` for the log.
- **Test profiles:** under the Wine prefix's `Saved Games\Diablo II\Profiles\`, each with a `Profiles/<name>.txt`
  beside the exe that is a copy of `darkening.txt`.
  - `darkening`: a Warrior, "spritewar" and a Monk.
  - `darkworn`: a Warrior wearing a cap, for worn-item tests.
  - `darklevels`: a Warrior for level checks.
  - A death is saved, so level checks use `darklevels`. A dead save is repaired with
    `-teststat 6,18944 -testlevel 1` and Save and Exit.
- **When a drive run takes no screenshot:** run it without redirecting its output to see Python's error. A stale
  Xvfb lock (`/tmp/.X77-lock`, `/tmp/.X11-unix/X77`) stops it; remove both.
- **When the game stops:**
  - `IblisCrash.txt` in the game folder has the stack. Map its `Game64.exe+0x...` offsets with the engine's
    `build/Game.map`.
  - `BlizzardError/<time>/Crash.txt` has the assert's line number.
  - Two traps found so far: sprite frames over 256 pixels stop the game (`tools/missile_pack.py` fits them), and a
    unit's position is 16-bit, so places must stay below subtile X 65536 (`tools/d1_levels.py` lays them out in rows).
- **The replay check** (Iblis-Engine `docs/X64_REPLAY.md`) after every engine change: all 15 cases identical against
  stock 1.14d.
- **Sounds under Wine:** with no audio device, Diablo II loads no sounds at all, so a sound row's use can't be logged.
  A null ALSA device (`pcm.!default { type null }` in `/root/.asoundrc`) gives it one.
