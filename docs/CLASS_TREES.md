# The Diablo classes as Diablo II classes

The owner, 2026-12-22: "I'd like to get started on integrating my plan for iblis the darkening where the d1 classes function
as d2 classes." The plan is the design's hybrid model (`IBLIS_CLASS_SKILLS.md` section 8, `Darkening and Scions - 2026-11-20.md`,
`rules/darkening/classes.json`): two skill trees a class, raised with skill points, and Diablo's spellbook as the third page,
raised only by reading books. This is version 2.0's work; 1.0 stays as it is.

## Building it

    python3 tools/engine_pack.py ... --classes diablo2

It is a switch on the 1.0 pack (Claude, 2026-12-22), not `--layer full`: that layer lacks what 1.0 has gained since 2026-12-06
(Diablo's HUD, voices, quest log and stores, town speeds). Without the switch the pack is 1.0's, byte for byte. It needs
Iblis-Engine 0284 (`"bookPage"`) and 0285. There is no pack for players yet: `convert/` doesn't make the tree pages.

A character made in 1.0 and one made here aren't the same (skills, life, mana, experience): keep them in separate profiles.

## What changes against 1.0

| | 1.0 | `--classes diablo2` |
|---|---|---|
| Skill panel | Diablo's spellbook | Two trees and the book page (tools/tree_art.py draws the pages from the player's Diablo II) |
| Class spells (30) | From books | Skill points, with the design's levels and prerequisites; no books of them drop |
| Book spells (14) | From books | The same, on page 3 |
| Skill points | None | Diablo II's |
| Life and mana a point | Diablo's | The design's, on Diablo II's scale (mod/excel/charstats.d2.txt, the numbers before 9dd272c) |
| Mana costs | Diablo's | The design's, on Diablo II's scale (mod/excel/skills.d2.txt, the numbers before 3a37a03) |
| Experience | Diablo's table, to 50 | Diablo II's, to 99 |
| To-hit, block, melee damage in Diablo's places | Diablo's | Diablo II's (the places' `hitRule` is left out) |
| Right-hand picker | Diablo's spell list | Diablo II's |

Kept from 1.0: Diablo's HUD, character sheet and inventory, voices, town speeds, no dual wielding, bows without arrows, and
Hellfire's rune items and Diablo's scrolls (each casts a copy of its spell that belongs to no class).

On the trees now: Warrior 5 (Rage, Berserk; Item Repair, Reflect, Guardian), Rogue 10 (all of Traps but Sprung; Infravision),
Sorcerer 8 (Mana Shield, Staff Recharge, Phasing, Teleport, Warp; Stone Curse, Elemental, Golem), Monk 7 (Search, Healing,
Heal Other, Holy Bolt, Mana, the Magi; Flash). A skill added to the pack gets its square and arrows by itself.

## Still to do

1. **Native code** (native/src/darkening_spells.cpp), found by reading it:
   - Spells' damage still comes from Diablo's formulas (`SpellDamage`), not the tables' Diablo II-scale numbers, so the
     descriptions don't show damage yet.
   - `LayRune` asks the rune items' Magic of the Rogue's rune skills too (Rune of Stone 25, Nova and Immolation 42): it
     should ask it of the items' copies only.
2. **A Windows build** of the engine and the native code, and a playthrough in Diablo's places: books read and dropped, runes
   and scrolls cast, Adria's books.
3. **The skills not built:** the design's new, monster and inspired ones, and the spells held back (Etherealize, Identify,
   Resurrect, Doom Serpents), one at a time.
4. **Balance** of the four against Diablo's monsters, which keep Diablo's own numbers.
5. **The converter's recipe** for the tree pages, for a pack players can use.
