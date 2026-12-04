#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the local sample banks; requires NumPy and SoundFile, no downloads."""
import tempfile
from pathlib import Path

import numpy as np
import soundfile as sf
import gen_tapes as g

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "resources" / "Samples"
BUDGET = 460_000
STEP = 6
BANKS = {
    "Flute": "FLUTE", "Choir": "CHOIR", "Cello": "CELLO", "Orchestra": "ORCHESTRA",
    "Organ": "ORGAN", "Pipe Organ": "PIPE ORGAN", "Strings": "STRINGS", "Vibes": "VIBES",
}


def convert(source, dest):
    for bank in BANKS:
        folder = dest / bank
        folder.mkdir()
        files = {}
        for path in sorted((source / bank).iterdir()):
            note = g.midi_of(path.stem)
            if path.suffix.lower() not in (".flac", ".wav") or note is None:
                continue
            if note in files:
                raise ValueError(f"{bank}: duplicate note {path.stem}")
            files[note] = path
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
    g.TARGET_RMS = 0.12  # Keep the Vibes transients below full scale at the common bank loudness.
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
