# The cloud session's test helpers

What the sessions since 2026-12-23 build and play the Windows version with, under Wine in a Linux container, kept so that a new container can
start from them. They are written for one layout, `/home/claude`, and want this folder at `/home/claude/playtest`:

    cp -r tools/playtest /home/claude/playtest

| Path in /home/claude | What it is |
|---|---|
| `iblis-the-darkening`, `iblis-engine-dk` | the two repositories; the engine configured in `iblis-engine-dk/build` with msvc-wine |
| `wb/msvc`, `wb/dkbuild` | msvc-wine, and the build of `native/` (`ninja -C wb/dkbuild` before a pack) |
| `game`, `dkwin` | the owner's Diablo II, and a copy the test game runs in, with a profile `darkening2` that loads only this mod |
| `dkart/pack`, `dkart/pczip/native` | the converted art, and the converter's DLL |
| `D2PAL/pal.dat` | Diablo II's act 1 palette |
| `dkgame`, `rpdk` | the replay check's game and cases (Iblis-Engine docs/X64_REPLAY.md) |
| `savebak-monk`, `savebak-sorc` | level 90 test characters, copied in before each start |
| `dkout` | the packs |

None of the game's files, saves or pictures belong in the repository.

| Script | |
|---|---|
| `pack.sh` | makes a pack. `dkout/wtrees` with `--classes diablo2 --preview-skills` is the test one; without `--preview-skills` it is what is installed; the zip for the PC adds `--private --convert` and goes through `tools/zip_pack.py`; with no switch it is 1.0's |
| `inst.sh` | the last engine build and `dkout/wtrees` into the test game |
| `m1.sh`, `f1.sh` | the Monk or the Sorcerer into a level with a skill in hand: `ICON=457,443 bash m1.sh 147 -testskills 20`. Levels: 7 open ground, 141 Cathedral, 144 Catacombs, 147 Caves. `-testdummy 100` stands a mummy beside him (it resists 70 % of poison), and `-testuse ID` casts at it and logs what it loses |
| `svm20.sh`, `svs20.sh` | after a skill is added: gives the kept character its ranks |
| `wdo.sh` | clicks, keys and screenshots; `wlive.sh` starts and stops the game |
| `rec.sh`, `frames.py` | film the game, and lay the frames out |
| `wb.sh`, `mkpatch.sh`, `ed.py` | the engine: its Windows build, and a new patch from edits |
| `both.sh` | the engine's builds and replays, and its merge when all 30 are identical |
| `merge.sh` | opens and merges a PR, only while main has nothing the branch lacks |

Two traps: a test character needs experience as well as a level (`-teststat 13`), or his first kill makes him level 1; and the zip's pack
(`--private --convert`) asks for DIABDAT.MPQ, so it can't be the test one.
