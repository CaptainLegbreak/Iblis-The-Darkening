#!/usr/bin/env python3
"""Machine transcription of the player's own recordings (the cut lines' words were never written into Diablo I's
text table). Runs faster-whisper's small.en on the CPU with Diablo's names as a prompt, resumable: files already in
the output are skipped, and it stops after --limit seconds so it fits a time-limited shell.

    pip install faster-whisper
    python tools/transcribe.py --list files.txt --out out/transcripts/asr.tsv [--limit 150]

The output (file <TAB> words) is the game's words: it stays in out/ or the owner's work folder, never the repo.
A person checks it; the owner's sheet marks each line's source (owner or machine).
"""
import argparse
import os
import sys
import time

NAMES = ("Tristram, Izual, Azurewrath, Farnham, Gillian, Griswold, Pepin, Ogden, Adria, Wirt, Cain, Tremain, Lazarus, "
         "Albrecht, Leoric, Fleshdoom, Shadowfang, Horazon, Andariel, Inaius, Roof, Dica, Hellforge, Labyrinth, Lightforge, "
         "Lachdanan, Grimspike, Blacktongue, Warmaggot, Cinadide, Diablo, Baal, Mephisto, Azmodan, Belial, Arkaine, Butcher.")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--list", required=True, help="a text file of WAV paths, one per line")
    ap.add_argument("--out", required=True)
    ap.add_argument("--limit", type=float, default=1e9, help="stop after this many seconds")
    ap.add_argument("--model", default="small.en")
    a = ap.parse_args()
    t0 = time.time()
    from faster_whisper import WhisperModel
    done = {l.split("\t")[0] for l in open(a.out, encoding="utf-8")} if os.path.exists(a.out) else set()
    todo = [l.strip() for l in open(a.list, encoding="utf-8") if l.strip() and os.path.basename(l.strip()) not in done]
    if not todo:
        print("all done")
        return
    model = WhisperModel(a.model, device="cpu", compute_type="int8")
    n = 0
    for f in todo:
        if time.time() - t0 > a.limit:
            break
        segs, _info = model.transcribe(f, language="en", initial_prompt=NAMES, beam_size=5)
        with open(a.out, "a", encoding="utf-8") as o:
            o.write("%s\t%s\n" % (os.path.basename(f), " ".join(s.text.strip() for s in segs)))
        n += 1
    print("%d transcribed, %d left" % (n, len(todo) - n))


if __name__ == "__main__":
    sys.exit(main())
