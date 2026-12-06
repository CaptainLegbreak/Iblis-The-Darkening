# What the Darkening took from Devilution, and what it changed

The Sustainable Use License (LICENSE.md) asks that modified copies say so. This folder's code is built on
Devilution (github.com/diasurgical/devilution, commit 3b861c2cb0e7dc0ec5dc789ec33e075aa0aeabd1, the source
reconstruction of Diablo 1.09 and Hellfire 1.01), Copyright its authors, under that licence.

## Copied unchanged

- `devilution/defs.h`, `enums.h`, `structs.h`, `LICENSE.md`
- `devilution/Source/drlg_l1.cpp`, `drlg_l2.cpp`, `drlg_l3.cpp`, `drlg_l4.cpp`, `gendung.cpp` and the headers beside
  them (`drlg_l*.h`, `gendung.h`, `engine.h`, `lighting.h`, `monster.h`, `objects.h`, `quests.h`, `setmaps.h`,
  `themes.h`, `trigs.h`). The five `.cpp` files are byte for byte Devilution's (SHA-256 checked when they were taken).

## Cut from a Devilution file

- `devilution/Source/quests_levels.cpp`: from `Source/quests.cpp`, the quest table, `InitQuests`, `QuestStatus`, the
  quest set pieces (`DrawButcher` ... `DrawBlood`) and `DRLG_CheckQuests`, as they are, with one change (below).
- `devilution/Source/trigs_levels.cpp`: from `Source/trigs.cpp`, the piece lists, the trigger table and
  `InitL1Triggers` to `InitL4Triggers`, as they are.

## Changed

- `quests_levels.cpp`, `InitQuests`: for the one game seed whose level-15 seed is 988045466, Diablo indexes
  `QuestGroup1[-2]` and writes to read-only memory; the Darkening marks nothing there (as DevilutionX does), drawing
  the same random number.

## Written for the Darkening (on Devilution's code)

- `src/all.h`: stands in for Devilution's `all.h`, with only what the generators use.
- `src/darkening_native.cpp`: what Diablo's game does around the generators for one level (multi.cpp's seeds,
  diablo.cpp's `LoadLvlGFX` and `CreateLevel`, engine.cpp's random numbers and `InitLevelType`, copied where they are
  Devilution's), the files read from the Darkening's converted ones, and the Iblis Engine behaviour.
- `test/`: the check against DevilutionX's level fixtures (README.md).
