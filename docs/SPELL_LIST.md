# Plan: Diablo's spell list as the four classes' right-hand skill picker (1.0)

Owner direction, 2026-12-06: use Diablo's own menus for the Darkening's four classes. The spellbook (T) and the
character sheet (C) already are Diablo's (Iblis Engine 0063/0064 and 0068). The right-hand skill picker (Diablo's
"S" menu, Diablo II's right skill button) is the next one.

## What Diablo does (devilution `Source/control.cpp`, DrawSpellList and SetSpell)

- **Order:** the list shows, in this order, the player's skill (the class's own), his spells (from books), his
  scrolls and his staff's charges. Each comes from its own mask (`_pAblSpells`, `_pMemSpells`, `_pScrlSpells`,
  `_pISpells`).
- **Layout:**
  - Icons are 56 × 56 (`SPLICONLENGTH`), ten to a row (`SPLROWICONLS`).
  - The first row starts at the right, 12 + 560 from the panel's left edge, with its bottom 17 pixels above the
    control panel.
  - Icons fill leftwards, and a full row moves up a row.
  - Each kind ends its row part-way, and the next kind starts after one empty square.
- **Colours** (SetSpellTrans): a spell at level 0 is drawn grey (unusable), and so is any spell in town that Diablo
  doesn't allow there.
- **Hover:**
  - The hovered icon gets its kind's frame: frames `SPLICONLAST + 1` to `+ 4` of spelicon.cel, for scroll, charges,
    skill and spell.
  - The panel's text says what it is:
    - "<Skill name> Skill"
    - "<Spell> Spell" and "Spell Level N", or "Spell Level 0 - Unusable"
    - "Scroll of <Spell>" and "N Scrolls"
    - "Staff of <Spell>" and "N Charges"
  - It also says "Spell Hot Key #F5" to "#F8" when the spell has one.
- **Click and hotkeys:**
  - A click makes it the right hand's spell (SetSpell).
  - F5 to F8 over an icon makes it that hotkey (SetSpeedSpell).

## What the Darkening's classes have now

Diablo II's right skill picker. It shows rows of 48 × 48 icons above the right skill button. It lists the skills the player has: his own skill, the book spells, the scroll skills (with their counts) and
the item's charged skills.

The four classes' icons are already Diablo's spell icons in Diablo's colours (tools/engine_pack.py, spell_icons):
- spells blue
- scrolls and runes red
- the classes' own skills as drawn

## The engine piece (the next patch number on origin/main at the time)

- **Manifest:** a class option, `"skillPicker": "diablo"`. Its art key is `skillPickerFrames`: Diablo's four kind
  frames from spelicon.cel, cut to the icon size by tools/engine_pack.py.
- **Layout:**
  - D2Client `SPELLSEL_BuildSkillRows`: for the right hand of a class with the option, the rows are laid out as
    Diablo's.
  - They are 48-pixel icons (the converted ones), ten to a row, from the right, rising.
  - Each skill is sorted into its kind: the class's own skill (manifest `ownSkill`), then spells, then scroll skills
    (`scroll` set), then charged skills. There is one empty square between kinds.
- **Same slots:** each icon is added with `SPELLSEL_AddSkillSlot`, as now. So Diablo II's own click (it becomes the
  right hand's skill) and its hotkeys keep working unchanged.
- **Drawing:**
  - A spell at base level 0 is drawn grey, as are spells Diablo doesn't allow in town (`d1TownSpell`).
  - The hovered icon gets its kind's frame.
  - The hover text is Diablo's lines in place of Diablo II's skill popup.
- **Left hand:** it keeps Diablo II's picker. Diablo has no left-hand skills: its left click is the attack. For 1.0,
  the left hand's list is the same as Diablo II's.
- **Default:** without the option, nothing changes.

## Open questions, decided by best judgement unless the owner says otherwise

- **Icon size:** 48 pixels, not Diablo's 56. The converted icons are 48 and fit Diablo II's 800-wide screen ten to a
  row (480 pixels). The layout keeps Diablo's order and rows.
- **Hotkeys:** Diablo has four (F5 to F8). Diablo II's are kept (up to 16, F1 to F8 and the rest). The hover text
  names the hotkey as Diablo's does.

## Built (2026-12-13, Claude)

- Iblis-Engine 0349 (`"skillPicker": "diablo"`, written by tools/engine_pack.py for the four classes): the right hand's
  list in Diablo's order and rows: the class's own skill, the spells, the scrolls, the charges, each kind in skill
  order, from the right of Diablo's 640-wide screen leftwards, ten to a row, one empty square between kinds, the first
  row 17 pixels above Diablo's control panel. Diablo II's slots, so clicks and hotkeys are as before.
- The hovered icon gets its kind's frame (class art `skillPickerFrames`, spelicon.cel's four, packed 48 x 48), and
  Diablo's lines go to the panel's info box in place of Diablo II's popup ("<name> Skill"; "<name> Spell" and "Spell
  Level N"; "Scroll of <name>" and "N Scrolls"; "Staff of <name>" and "N Charges").
- Grey: Diablo II's own unusable state (a skill not allowed in town is drawn dark); Diablo's level 0 can't occur.
- Not yet: Holy Bolt's "Damages undead only" line; the "Spell Hot Key #F5" line (Diablo II's hotkeys are kept).
- Seen in game 2026-12-13, with its hover frames and info box lines (docs/HANDOFF.md, the test pass of that day).

