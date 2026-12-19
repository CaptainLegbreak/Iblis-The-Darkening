# Diablo's character sheet as the four classes' character panel (1.0)

Built 2026-12-07: Iblis-Engine 0068 (#232) and tools/engine_pack.py (art `Darkening\CharSheet`, `Darkening\CharButtons`).
What follows was the plan; as built, Diablo II's own boxes above and below the 352-high sheet are blanked, and the
damage is the right hand's, drawn by its skill's own damage function.

Owner direction, 2026-12-06: use Diablo's own menus for the Darkening's four classes. The skill panel already is
Diablo's spellbook (Iblis Engine 0063/0064). The character panel (C) follows the same way.

## What the panel shows now

Diablo II's own panel, filled from Diablo II's stats:
- name, class, level, experience and next level
- Strength, Dexterity, Vitality and Energy, with the stat-point buttons
- two attack lines (damage and rating)
- Defense, Stamina, Life and Mana
- four resistances (fire, cold, lightning, poison)

Seen under Wine for a level-1 Warrior on 2026-12-07. Nothing on it is Diablo's: Stamina and the cold and poison
resistances have no place in Diablo, and the layout and art are Diablo II's.

## What Diablo's sheet shows

`data\char.cel` is a 320×352 frame. The panel is drawn left-aligned, as DrawChr in control.cpp does. The positions
below are x, y and the right edge, from devilution's DrawChr; text is right-aligned in each box.

| Box | Diablo's value | The Darkening's value (Diablo II stat) |
|---|---|---|
| name (20, 32, 151), class (168, 32, 299) | name, class name | the same |
| Level (66, 69, 109) | `_pLevel` | level (12) |
| Experience (216, 69, 300) | `_pExperience` | experience (13) |
| Next level (216, 97, 300) | `_pNextExper`, "None" at the top | experience.txt's next level |
| Gold (216, 146, 300) | `_pGold` | gold (14) |
| Strength, Magic, Dexterity, Vitality: base (95, 155/183/211/239, 126) and now (143, …, 173) | base and with items | base and current of 0, 1, 2, 3 (Magic is Energy) |
| Points to distribute (95, 266, 126) | `_pStatPts`, red | statpts (4) |
| Life (95, 304, 126) and (143, 304, 174) | max, current | maxhp, hitpoints (7, 6) |
| Mana (95, 332, 126) and (143, 332, 174) | max, current | maxmana, mana (9, 8) |
| Armor class (258, 183, 301) | items' AC plus Dexterity/5 | Defense, as the D2 panel computes it |
| To hit (258, 211, 301) | Dexterity/2 + item bonus + 50, as a percentage | Attack Rating: Diablo's percentage only if the Darkening's combat uses it; until then the rating |
| Damage (258, 239, 301) | min-max | the right hand's damage, as the D2 panel's first attack line |
| Resist Magic, Fire, Lightning (257, 276/304/332, 300) | percentages, "MAX" at 75 | magic resist (37), fire (39), lightning (41); "MAX" at the cap |

Colours, as Diablo's:
- blue above base, red below base;
- gold for "MAX" and for the stat points;
- Life and Mana in red when below max.

The stat buttons are `data\charbut.cel`, drawn at (137, 159/187/216/244), 41 wide, pressed or not. A click spends a
point as Diablo II's button does (the same packet, 0x3A).

## The engine piece (next patch number on origin/main at the time)

It mirrors 0063/0064:
- **Manifest:** a class option `"characterPanel": "diablo"` and two art keys, `charSheet` and `charButtons` (DC6 converted from
  `char.cel` and `charbut.cel` by tools/engine_pack.py, palette remapped as the spellbook's). Mods.cpp
  validates both keys.
- **Drawing:** in D2Client's character panel draw (Unknown_004A6460.cpp, the loop over gaCharFields), a class with
  the option draws the sheet and the boxes above instead and returns. The panel's own frame and close button stay
  where Diablo II puts them, so the panel still closes with C and with Esc.
- **Clicks:** the four buttons spend a point (packet 0x3A with the stat). Nothing else on the sheet takes clicks.
- **Defaults:** every other class keeps Diablo II's panel. Nothing changes without the option, so all the replay
  cases stay identical.

## Open questions, decided by best judgement unless the owner says otherwise

- The four classes have no stat points of their own yet beyond Diablo II's 5 a level. Diablo gives 5 a level too,
  so the points box and the buttons stay.
- Diablo shows no cold or poison resistance. The Darkening's monsters may still deal those, so they are left off
  the sheet (as Diablo) and stay on the item tooltips.


## Where it shows (2026-12-07)

The owner's interface ruling (DECISIONS.md, "The interface by place") moved the sheet from the class to the place:
- In Old Tristram and its dungeons, every class sees it, Diablo II's included (Iblis-Engine 0075, the manifest's
  `"uiArt"` and each place's `"ui": "diablo"`).
- In Diablo II's acts, every class sees Diablo II's panel.
