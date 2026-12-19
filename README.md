# Iblis: The Darkening

Diablo and Hellfire, played inside Diablo II.

Step through a red portal in the Rogue Encampment and you're in Old Tristram. From there it's down through the
Cathedral, the Catacombs, the Caves and Hell to Diablo, with Hellfire's Hive and Crypt on the side. Play the Warrior,
Rogue, Sorcerer or Monk with Diablo's spells, items, shops and quests, or bring a Diablo II character along.

It's a mod for [Iblis Engine](https://github.com/CaptainLegbreak/Iblis-Engine).

## What you need

- Diablo II: Lord of Destruction, patched to 1.14d
- Diablo (`DIABDAT.MPQ`), and Hellfire's archives if you want Hellfire
- Iblis Engine 0.1.0 or newer, on 64-bit Windows

## Playing it

1. Put `IblisEngine64.exe` in your Diablo II folder, and `iblis-darkening.zip` in a `Mods` folder beside it.
2. Start the engine, open **Mods** on the main menu and pick The Darkening.

The first start builds the mod's art and sound from your own Diablo files, which takes under a minute. It finds them
in your Diablo II folder, a `hellfire` folder inside it, or GOG's install of Diablo. Hellfire can be switched off on
the Mods screen.

## Where it stands

Version 1.0 is Diablo and Hellfire as they were, with nothing new added. Everything is built, but it hasn't been
played through end to end yet, so there's no public release. It runs on Windows only for now.

## What's here

Code and tables only. The art, sound and video come from your own copy of the games, and none of it is in this repo.

- `mod/`: the tables, strings and manifest
- `native/`: the mod's game code, Devilution's under the Sustainable Use License (`native/LICENSE.md`)
- `convert/`: the converter that builds the art on first start
- `rules/`, `tools/`: how the tables were made
- `docs/`: [decisions](docs/DECISIONS.md), [building](docs/BUILDING.md), [current state](docs/HANDOFF.md),
  [differences from Diablo](docs/AUDIT.md)
