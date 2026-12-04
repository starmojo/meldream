#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Add Meldream's CC0 samples, preserving the six FMEL-1 v1.3 banks.

Run with Python + NumPy: python tools/gen_meldream_tapes.py
Sources are pinned and cached in tapes/meldream; builds use the checked-in header.
"""
import re
import urllib.parse
import urllib.request
import wave
from pathlib import Path

import numpy as np
import gen_tapes as g

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "tapes" / "meldream"
BASE = "AntonioAltea/fmel-1/cb21b680568a1239c0705c5e6b33730241c50d97"
VCSL = "sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e"
VSCO = "sgossner/VSCO-2-CE/440300901dfe9275fd84e0b7763af1f8443ae62e"


def fetch(repo, path):
    dest = CACHE / repo.split("/")[1] / path
    if not dest.exists():
        url = "https://raw.githubusercontent.com/" + repo + "/" + urllib.parse.quote(path)
        data = urllib.request.urlopen(url, timeout=90).read()
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)
    return dest


def read_source(repo, path):
    with wave.open(str(fetch(repo, path))) as w:
        width, channels, rate = w.getsampwidth(), w.getnchannels(), w.getframerate()
        raw = w.readframes(w.getnframes())
    if width == 3:
        b = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3).astype(np.int32)
        x = (b[:, 0] | b[:, 1] << 8 | b[:, 2] << 16)
        x = ((x << 8) >> 8).astype(np.float64) / 8388608
    elif width in (2, 4):
        x = np.frombuffer(raw, dtype=f"<i{width}").astype(np.float64) / (1 << (width * 8 - 1))
    else:
        raise ValueError(f"unsupported PCM width: {path}: {width}")
    x = x.reshape(-1, channels).mean(axis=1)
    if rate != 44100:
        if rate > 44100:
            x = np.convolve(x, g.lowpass(0.45 * 44100 / rate), mode="same")
        x = np.interp(np.arange(int(len(x) * 44100 / rate)) * rate / 44100, np.arange(len(x)), x)
    if not len(x) or not np.isfinite(x).all() or np.max(np.abs(x)) < 1e-5:
        raise ValueError(f"empty or silent sample: {path}")
    return x


def save_wav(folder, note, x):
    path = CACHE / "wav" / folder / (note + ".wav")
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as w:
        w.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
        w.writeframes(np.clip(x * 32767, -32767, 32767).astype("<i2").tobytes())


def load_base(text):
    def body(name):
        m = re.search(r"\b" + name + r"\[[^;]*?=\s*\{(.*?)\};", text, re.S)
        if not m:
            raise ValueError(f"base header missing {name}")
        return re.sub(r"/\*.*?\*/", "", m[1], flags=re.S)

    def nums(name):
        return [int(v.rstrip("uU"), 0) for v in re.findall(r"-?(?:0x[0-9a-fA-F]+|\d+)[uU]?", body(name))]

    names = re.findall(r'"([A-Z]+)"', body("MEL_SET_NAME"))
    if names != ["FLUTE", "CHOIR", "CELLO", "VIBES", "SAX", "PIANO"]:
        raise ValueError("expected the original six FMEL-1 v1.3 banks")
    keys = "off n ls ck root lo hi sh kind gain lidx dk d1k pk lpred".split()
    zones = []
    for row in re.findall(r"\{([^{}]+)\}", body("MEL_ZONE")):
        vals = [int(v.strip().rstrip("u"), 0) for v in row.split(",")]
        if len(vals) != len(keys):
            raise ValueError("base zone layout changed")
        zones.append(dict(zip(keys, vals)))
    play = nums("MEL_SET_PLAY")
    return dict(sets=list(zip(names, nums("MEL_SET_Z0"), nums("MEL_SET_NZ"), nums("MEL_SET_STRUCK"))),
                zones=zones, data=bytearray(nums("MEL_DATA")), ck=[(v & 65535, v >> 16) for v in nums("MEL_CKS")],
                play=[tuple(play[i:i + 4]) for i in range(0, len(play), 4)], upcut=nums("MEL_SET_UPCUT"))


def main():
    for note in ("C3", "C4", "C5"):
        save_wav("Kawai", note, read_source(VCSL, f"Chordophones/Zithers/Grand Piano, Kawai/Sustains/GPiano_sus_{note}_v3_rr1_Player.wav"))
    # Knight's library has C# roots; retain their recorded pitches.
    for note in ("C#3", "C#4", "C#5"):
        save_wav("Knight", note, read_source(VCSL, f"Chordophones/Zithers/Upright Piano, Knight/Sustains/Player_vl2_rr1_{note}.wav"))
    for note in ("G3", "C4", "G4"):
        save_wav("Violin", note, read_source(VSCO, f"Strings/Solo Violin/Arco Vib/LLVln_ArcoVib_{note}_f.wav"))
    for note in ("C3", "C4", "C5"):
        save_wav("Organ", note, read_source(VCSL, f"Aerophones/Edge-blown Aerophones/Pipe Organ/Quiet/NT5_Man3Quiet_{note}_rr1.wav"))
    for note, string_note, brass_note in (("G3", "F#3", "G3"), ("C4", "C4", "D4"), ("G4", "G4", "F4")):
        strings = read_source(VSCO, f"Strings/Violin Section/susVib/VlnEns_susVib_{string_note}_v2.wav")
        brass = read_source(VSCO, f"Brass/Trumpet/sus/Sum_SHTrumpet_sus_{brass_note}_v3_rr1.wav")
        layers = []
        for x, root in ((strings, string_note), (brass, brass_note)):
            ratio = 2 ** ((g.midi_of(note) - g.midi_of(root)) / 12)
            x = np.interp(np.arange(0, len(x) - 1, ratio), np.arange(len(x)), x)
            x = x[max(0, g.onset(x) - 176):]
            layers.append(x / max(g.rms(x), 1e-6))
        n = min(map(len, layers))
        mix = layers[0][:n] * 0.65 + layers[1][:n] * 0.35
        save_wav("Orchestra", note, mix * 0.9 / np.max(np.abs(mix)))

    which = ["Kawai", "Knight", "Violin", "Organ", "Orchestra"]
    for name in which:
        # shortcut: 0.7 s at 5512 Hz fits the FM-1; raise this when the sample budget grows.
        g.FIXED_LEN[name] = 0.7
        g.SHIFT[name] = 2
    for name in ("Kawai", "Knight"):
        g.DECAYS[name] = 0
        g.DARKEN.add(name)
        g.STRUCK.add(name)
        g.OCTAVE[name] = 1  # match the inherited Steinway's octave-up keyboard mapping
        g.PLAY[name] = (100, 0, 0, 31)
    extra = dict(sets=[], zones=[], data=bytearray(), ck=[], play=[], upcut=[])
    for name in which:
        g.TARGET_RMS = 0.055 if name in ("Kawai", "Knight") else 0.13
        bank, per = g.build(CACHE / "wav", 0, 12, 22050, [name])
        for zone in bank["zones"]:
            zone["off"] += len(extra["data"])
            zone["ck"] += len(extra["ck"])
        bank["sets"] = [(n, z + len(extra["zones"]), c, s) for n, z, c, s in bank["sets"]]
        for key in extra:
            extra[key] += bank[key]
    base = load_base(fetch(BASE, "firmware/gen/mel_tapes.h").read_text())
    old_data, old_ck = base["data"], base["ck"]
    base["data"], base["ck"] = bytearray(), []
    for i, zone in enumerate(base["zones"]):
        end = base["zones"][i + 1]["off"] if i + 1 < len(base["zones"]) else len(old_data)
        ck_end = base["zones"][i + 1]["ck"] if i + 1 < len(base["zones"]) else len(old_ck)
        data, checkpoints = old_data[zone["off"]:end], old_ck[zone["ck"]:ck_end]
        if zone["kind"] == 2:
            pcm = np.asarray(g.unpack8(data, zone["n"]), dtype=np.float64) / 128
            pcm, zone["ls"] = g.loop(pcm, 11025, g.CK)
            data, checkpoints = g.blk_encode(np.clip(pcm * 32768, -32768, 32767).astype(np.int16))
            zone["kind"] = 0
        zone["off"], zone["ck"] = len(base["data"]), len(base["ck"])
        base["data"] += data
        base["ck"] += checkpoints
    # Bind appended offsets once; the playback engine keeps one sample bank.
    nz, nd, nc = len(base["zones"]), len(base["data"]), len(base["ck"])
    for zone in extra["zones"]:
        zone["off"] += nd
        zone["ck"] += nc
    extra["sets"] = [(name, start + nz, count, struck) for name, start, count, struck in extra["sets"]]
    for key in base:
        base[key] += extra[key]
    g.write(base, ROOT / "firmware/gen/mel_tapes.h", 22050, per)
    print(f"Meldream: {len(base['sets'])} banks, {len(base['data']) + 4 * len(base['ck'])} sample bytes")


if __name__ == "__main__":
    main()
