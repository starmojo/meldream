#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the local Plogue banks; requires NumPy and SoundFile, no downloads."""
import tempfile
from pathlib import Path

import numpy as np
import soundfile as sf
import gen_tapes as g

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "resources" / "Plogue"
BUDGET = 460_000
STEP = 6
BANKS = {
    "MkIIFlute": "MKII FLUTE", "CombinedChoir": "COMBINED CHOIR", "Cello": "CELLO",
    "GC3Brass": "GC3 BRASS", "MkIIBrass": "MKII BRASS", "MkIIViolins": "MKII VIOLINS",
    "StringSection": "STRING SECTION", "Woodwind2": "WOODWIND 2", "M300A": "M300 A", "M300B": "M300 B",
}


def convert(source, dest):
    for bank in BANKS:
        folder = dest / bank
        folder.mkdir()
        files = {g.midi_of(p.stem): p for p in (source / bank).glob("*.flac")
                 if g.midi_of(p.stem) is not None}
        if set(files) != set(range(43, 78)):
            raise ValueError(f"{bank}: expected every note G2..F5 (A#, not Bb)")
        for note, path in sorted(files.items()):
            x, rate = sf.read(path, dtype="float64", always_2d=True)
            if rate != 44100 or x.shape[1] != 1:
                raise ValueError(f"{path}: expected mono 44100 Hz")
            if not len(x) or not np.isfinite(x).all() or np.max(np.abs(x)) < 1e-5:
                raise ValueError(f"{path}: empty, invalid or silent audio")
            sf.write(folder / (path.stem + ".wav"), x, rate, subtype="PCM_16")


def build(source=SOURCE):
    # Each new bank uses the same tape processing, without inherited bank exceptions.
    for options in (g.DECAYS, g.STEP, g.FIXED_LEN, g.SHIFT, g.PLAY, g.OCTAVE):
        options.clear()
    for options in (g.SLOOP_PIANO, g.IMA, g.PCM8, g.DARKEN, g.STRUCK, g.UPCUT):
        options.clear()
    g.NAMES.update(BANKS)
    with tempfile.TemporaryDirectory(prefix="meldream-tapes-") as temp:
        wav = Path(temp)
        convert(source, wav)
        out, per = g.build(wav, BUDGET, STEP, 22050, list(BANKS))
    size = len(out["data"]) + 4 * len(out["ck"])
    if size > BUDGET:
        raise ValueError(f"samples exceed budget: {size} > {BUDGET}")
    return out, per


def main():
    out, per = build()
    g.write(out, ROOT / "firmware/gen/mel_tapes.h", 22050, per)
    print(f"Meldream: {len(out['sets'])} banks, {len(out['zones'])} zones, "
          f"{len(out['data']) + 4 * len(out['ck'])} sample bytes")


if __name__ == "__main__":
    main()
