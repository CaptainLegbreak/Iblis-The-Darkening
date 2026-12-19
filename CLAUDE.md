# Iblis: The Darkening: rules for sessions working here

Read `docs/HANDOFF.md` first: where the work stands, what's next, and how to build and test. The engine side is
Iblis-Engine (github.com/CaptainLegbreak/Iblis-Engine), whose own CLAUDE.md applies to work there.

- **Blizzard's data stays private.** No game files, art, sound, sprites, DCC/COF/DC6, tiles, palettes or renders
  made from them go into this repo, a commit message, a PR or anything public. Previews go only to the owner. The
  tables and text the mod itself defines may be committed (owner, 2026-12-03).
- **Scope:** version 1.0 is Diablo I and Hellfire as they were, played in Diablo II, with nothing new on top
  (docs/DECISIONS.md, "The base build"). Version 2.0's content waits. The owner wants Diablo's own menus and screens for the four
  Diablo classes.
- **Faithful to Diablo:** check behaviour against devilution (Devilution / DevilutionX), and say where it differs.
  `native/` is Devilution's code under its own licence (native/LICENSE.md, CHANGES.md).
- **Record decisions** in docs/DECISIONS.md or the doc they belong to, with the date and who made them.
- **On the owner's PC:** never delete anything (move stale files into an `_old` folder beside them), and never edit
  a `.cmd` or `.bat` that may be running.
- **Every screenshot is checked for anomalies** (black squares, stray pieces, wrong colours, cut-off text) before it
  is relied on or shown.
- **Test code is never committed.** Mark it `TEST ONLY`, grep for that before each commit, and rebuild clean after a
  traced build.
- **One PR per step,** each with a "What was checked" section that states only what was actually checked. Sessions
  merge their own PRs once the checks pass (owner, 2026-12-05). Never force-push.
- **Engine changes** go to Iblis-Engine as `engine/patches/NNNN-*.patch` (check the next free number on its
  origin/main right before opening and before merging), with the replay check (all 15 cases identical) and a row in
  its docs/DIFFERENCES.md.
