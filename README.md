# Iblis: The Darkening

Diablo and Hellfire, played inside Diablo II.

Step through a red portal in the Rogue Encampment and you're in Old Tristram. From there it's down through the
Cathedral, the Catacombs, the Caves and Hell to Diablo, and with Hellfire, into the Hive and the Crypt. Play the
Warrior, Rogue or Sorcerer, or the Monk if you have Hellfire, with Diablo's spells, items, shops and quests. Or bring a
Diablo II character along.

It's a mod for [Iblis Engine](https://github.com/CaptainLegbreak/Iblis-Engine).

**v0.1.0, public beta.** Expect bugs, and please report them.

## What you need

- 64-bit Windows
- Diablo II: Lord of Destruction, patched to 1.14d
- Diablo (`DIABDAT.MPQ`)
- Hellfire's archives (`hellfire.mpq`, `hfmonk.mpq`, `hfmusic.mpq`, `hfvoice.mpq`), if you want Hellfire

## Playing it

1. Download the beta from this repository's Releases page and unzip it into your Diablo II folder. It holds Iblis
   Engine and the mod.
2. Start `IblisEngine64.exe`.

The first start builds the mod's art and sound from your own Diablo files, which takes under a minute. It looks in
your Diablo II folder, a `hellfire` folder inside it, and GOG's install of Diablo.

Without Hellfire's archives, Hellfire switches itself off. With them, you can still turn it off on the Mods screen
(main menu, **Mods**).

## What's in the beta

The goal for 1.0 is Diablo and Hellfire as they were, played in Diablo II. The game itself is in the beta: the four
classes, Diablo's spells, items, monsters, levels, quests, shops and shrines. It hasn't been played start to finish
yet, so some quests may break.

Not in it:
- Diablo's title and character screens, gold box, item boxes and ground labels (Diablo II's are used)
- Diablo's cut quests and the Uber bosses
- Resurrect, since Diablo II's death rules leave no one to raise
- Linux and Mac

## The second version

Being built here now, and not in the beta: The Darkening 2, where the Warrior, Rogue, Sorcerer and Monk are Diablo II classes, with three skill trees of
ten each, class items and new uniques, in Diablo's world. [What it is and how far it is](docs/CLASS_TREES.md). The class skills are in, and so are Diablo's [cut quests](docs/CUT_QUESTS.md), eighteen
errands from the townsfolk and Hellfire's unused Wandering Trader among them. The Black Reliquary and the Uber bosses are still to come.

## What's here

Code and tables only. The art, sound and video come from your own copy of the games, and none of it is in this repo.

- `mod/`: the tables, strings and manifest
- `native/`: the mod's game code, Devilution's under the Sustainable Use License (`native/LICENSE.md`)
- `convert/`: the converter that builds the art on first start
- `rules/`, `tools/`: how the tables and the pack are made
- `tools/playtest/`: scripts for playing the Windows build under Wine
- `docs/`: [decisions](docs/DECISIONS.md), [building](docs/BUILDING.md), [current state](docs/HANDOFF.md),
  [differences from Diablo](docs/AUDIT.md)
