# The asset pipeline

How the player's Diablo I and Hellfire files become content Iblis Engine can load. Everything here runs on the
player's machine; nothing it produces is committed (README, "No game files").

## What becomes what

| Diablo I | Iblis Engine (Diablo II formats) | Notes |
|---|---|---|
| CEL / CL2 sprites, with TRN colour tables | DC6 (UI, items, inventory art) and DCC (animated units) | Decoding is direct. Animation timing must be retimed: Diablo I's game runs 20 ticks a second, Iblis Engine's fixed clock 25 (docs/ARCHITECTURE.md in Iblis-Engine). |
| PAL, one palette per dungeon level | D2 palettes | Diablo II has one palette per act; Diablo I changes palette per level (town, Cathedral, Catacombs, Caves, Hell, Hive, Crypt). Decision 3. |
| TIL (megatiles), MIN (pillars), SOL (solidity), AMP (automap) | DT1 floor and wall tiles | Decision 1. |
| DUN fixed layouts | DS1 maps | Old Tristram, the quest rooms (Butcher's room, King Leoric's tomb, Lazarus's lair...), the Hellfire set pieces. |
| Diablo I's level generators (code, not data) | Engine code (a level-type generator) | The random Cathedral, Catacombs, Caves and Hell dungeons are made by code, not files. They are ported as an Iblis Engine level generator, with DevilutionX as the reference for the algorithm. |
| Player sprites: one whole sprite per class x armour weight x weapon mix | Player animations | Decision 2. |
| WAV sounds and speech, SMK cinematics | WAV, SMK | Mostly direct (Iblis Engine keeps the Smacker player). |
| Fonts, UI art, text | DC6 fonts, string tables | Text is the player's own, read at conversion time. |
| Monster, item, spell and quest data (in Diablo I's code) | Diablo II .txt tables under the `darkening:` namespace | A design job as much as a conversion: the hybrid skill model (§6.2), spellbooks, pre-balanced classes. |

## Order of work

1. **Inventory** (`tools/inventory.py`): what the player's archives hold, by kind.
2. **Decoders to previews**: sprites, tiles and levels to PNG in `out/`, to prove the decoding before any
   conversion. First target: **Old Tristram rendered from the player's files to one picture.**
3. **Decisions 1 to 4** below, made by the owner.
4. **Converters**: to DC6/DCC, DT1, DS1 and the palettes.
5. **In the engine** (after Iblis Engine reaches 1.14d parity, per its architecture decision that registries come
   after parity): Old Tristram loaded as a real level behind the Black Reliquary portal
   (`BLACK_RELIQUARY_OLD_TRISTRAM_ROUTING_SPEC.md`), then the fixed quest levels, then the generators.

## Decisions for the owner

1. **The tile grid.** Diablo I's floor squares are 64x32; Diablo II's floor tiles are 160x80, five sub-tiles of
   32x16. A Diablo I square is two Diablo II sub-tiles wide, so 2.5 squares make one Diablo II tile and the art
   doesn't divide evenly. Either (a) re-cut Diablo I's rendered floors and walls into Diablo II tiles at
   conversion time (no engine change, but seams and walls need care), or (b) teach Iblis Engine a Diablo I tile
   grid for Darkening levels (faithful and simpler art, but engine work).
2. **Player graphics.** Diablo I has no layers: each class is drawn as full-body sprites, one set per armour weight
   (light, medium, heavy) and weapon mix, for every animation and direction. Diablo II layers head, torso, arms,
   legs and weapons. Either (a) a "whole-sprite player" mode in the engine that picks
   the sprite set from the worn gear, or (b) split Diablo I's sprites into layers at conversion time (hard,
   lossy).
3. **Palettes.** The owner remembers one palette for the whole game. The archives have a PAL file per tileset
   (and several for some), and Caves and Hell animate part of theirs. Step 2 settles it from the files: which
   colour ranges differ between the PALs and which are shared. Then: per-level palettes in the engine (faithful),
   or one palette per Darkening "act".
4. **Resolution: decided (owner, 2026-11-30).** Fixed and adjustable, as in DevilutionX and Iblis Engine: the
   player picks the resolution, as for the rest of the game.

## Open questions

- A Diablo I listfile for step 1: a community listfile, or one built from DevilutionX's references to asset
  paths. Licence of whatever is used to be checked before it is committed.
- Hellfire's archives may use a compression `tools/mpq.py` doesn't read yet (wave ADPCM); the inventory will
  show it.
