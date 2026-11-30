# Handoff: Iblis: The Darkening, asset work (2026-11-30, 01:45 PT)

For the chat that picks this up on the owner's PC. Read `README.md` and `docs/PIPELINE.md` first.

## Where it stands

- Repo started 2026-11-30 (commit 0bc5b9f on `main`).
  - `tools/blast.py`: PKWARE explode, a port of zlib's blast.c; self-test passes.
  - `tools/mpq.py`: an MPQ reader for Diablo I and Hellfire archives. Its hash keys check out against the MPQ
    format's known constants, but **it has not yet read a real Diablo I archive.** Testing it on the owner's
    files is the first job.
  - `tools/inventory.py`: step 1, the archives listed by kind.
- **Rule:** no game files in the repo, converted or not. Everything the tools produce goes to `out/`, which git
  ignores along with every archive and asset extension.
- **The design** is on the owner's Drive: `IBLIS_MODS_DESIGN_r5.md` §6.2 (the Black Reliquary entry, the campaign,
  the four classes, the hybrid skill model, spellbooks) and `IBLIS_CLASS_SKILLS.md`, plus
  `Darkening and Scions - 2026-11-20.md`. The owner's Desktop "Diablo Mod" folder has more; read it first.

## The owner's answers so far (2026-11-30)

- **Players are full-body sprites,** with no layers: one set per class x armour weight x weapon mix. Recorded in
  PIPELINE.md decision 2.
- **Resolution: decided.** Fixed and adjustable, as in DevilutionX and Iblis Engine (decision 4).
- **Palette:** the owner remembers one palette for the whole game. The archives have a PAL file per tileset, and
  Caves and Hell cycle part of theirs. Settle it from the files (decision 3): compare the PALs, report which
  colour ranges are shared and which differ, and show the owner.

## Recommendation for the tile grid (decision 1, the owner asked)

**Give Iblis Engine a Diablo I tile layer for Darkening levels, rather than re-cutting the art into Diablo II
tiles.**

- **The geometry fits cleanly.** A Diablo I floor square is 64x32, exactly 2x2 Diablo II sub-tiles (32x16).
  Positions, collision (SOL) and pathing map one Diablo I square to 2x2 sub-tiles with no rounding. Only the
  drawing differs: Diablo I's pillars and megatiles (MIN/TIL) are drawn by a Diablo I tile layer instead of
  DT1/DS1.
- **The random dungeons need it anyway.** They are generated from megatiles by Diablo I's own generator, which
  gets ported as engine code. Re-cut Diablo II tiles (160x80, 2.5 squares wide) would break the megatiles apart,
  so generated levels couldn't be drawn from them without a huge set of unique tiles.
- **It's faithful.** Walls, pillar transparency and lighting come out as Diablo I draws them, and the converter
  stays simple (decode, no re-cutting).
- **It waits for parity.** It's engine work, so it comes after Iblis Engine reaches 1.14d parity (its
  architecture decision). The asset side runs now.

Ask the owner to confirm before recording it as decided.

## Next steps, in order

1. **Find the GOG install.** The owner gave the Start-menu folder
   `C:\ProgramData\Microsoft\Windows\Start Menu\Programs\Diablo [GOG.com]`. Its shortcuts point at the install,
   usually `C:\GOG Games\Diablo` or `C:\Program Files (x86)\GOG Galaxy\Games\Diablo`. Look for `DIABDAT.MPQ`
   and, for Hellfire, `hellfire.mpq`, `hfmonk.mpq`, `hfmusic.mpq` and `hfvoice.mpq`. The GOG release may bundle
   DevilutionX or Hellfire differently; list what is there.
2. **Read the Desktop "Diablo Mod" folder** for Darkening notes. Anything that changes PIPELINE.md goes there,
   with the date.
3. **Get a Diablo I listfile** (the archives carry none): a community listfile, or one built from the asset paths
   in DevilutionX's source. Check its licence before committing it; until then keep it in `out/`.
4. **Run step 1:**
   `python tools/inventory.py --listfile <listfile> <install>\DIABDAT.MPQ <install>\hellfire.mpq ...`
   - **If `mpq.py` fails, fix it there.** It's untested on real archives; wave compression (ADPCM, 0x40 and 0x80)
     isn't implemented yet and Hellfire's sound may need it.
   - Report the counts by kind to the owner.
5. **Step 2, decoders to PNG previews** in `out/`:
   - the PAL palettes (and the palette comparison for decision 3);
   - CEL and CL2 sprites (frames, directions, the TRN colour tables);
   - MIN, TIL and SOL tiles;
   - DUN layouts.
   - **First visible goal: Old Tristram rendered from the owner's own files as one picture** (the town's
     `levels\towndata` tiles and its layout).
   - DevilutionX's source is the format reference. Write the decoders from the formats, credit the reference,
     and copy no code without checking its licence.
6. Then the converters, after the owner settles decisions 1 to 3.

## Conventions

- Python tools under `tools/`, no dependencies beyond the standard library where practical (Pillow is fine for PNG
  output).
- Commit messages end with the Claude attribution the session gives. Push to `main` while the repo is new, or
  branch if the owner prefers PRs.
