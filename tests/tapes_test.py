#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Local FLAC/WAV validation, compact bank layout and reproducible generation."""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import numpy as np
import soundfile as sf

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import gen_meldream_tapes as m


class TapesTest(unittest.TestCase):
    def test_local_banks_and_checked_in_header(self):
        out, per = m.build()
        self.assertEqual(list(m.BANKS), ["Flute", "Choir", "Cello", "Orchestra", "Organ", "Pipe Organ", "Strings", "Vibes"])
        self.assertEqual(len(out["sets"]), 8)
        self.assertEqual(len(out["zones"]), 48)
        self.assertLessEqual(len(out["data"]) + 4 * len(out["ck"]), m.BUDGET)
        for i, (name, start, count, struck) in enumerate(out["sets"]):
            self.assertEqual(name, list(m.BANKS.values())[i])
            self.assertEqual(count, 6)
            self.assertFalse(struck)
            zones = out["zones"][start:start + count]
            self.assertEqual([z["root"] for z in zones], list(range(46, 77, 6)))
            self.assertEqual((zones[0]["lo"], zones[-1]["hi"]), (0, 127))
            for z in zones:
                self.assertEqual((z["kind"], z["sh"]), (0, 1))
                self.assertLess(z["ls"], z["n"])
                self.assertEqual(z["ls"] % m.g.CK, 0)
        with tempfile.TemporaryDirectory() as temp:
            header = Path(temp) / "mel_tapes.h"
            m.g.write(out, header, 22050, per)
            self.assertEqual(header.read_bytes(), (m.ROOT / "firmware/gen/mel_tapes.h").read_bytes())

    def test_source_validation_and_flat_alias(self):
        with tempfile.TemporaryDirectory() as temp, patch.dict(m.BANKS, {"Test": "TEST"}, clear=True):
            root = Path(temp)
            source = root / "source"
            bank = source / "Test"
            bank.mkdir(parents=True)
            dest = root / "wav"

            def convert():
                with tempfile.TemporaryDirectory(dir=root) as folder:
                    m.convert(source, Path(folder))

            with self.assertRaisesRegex(ValueError, "expected every note"):
                convert()
            notes = list(m.g.NOTE)
            tone = np.sin(np.arange(4410) * 2 * np.pi * 440 / 44100) * 0.1
            for midi in range(43, 78):
                note = notes[midi % 12] + str(midi // 12 - 1)
                sf.write(bank / (note + ".flac"), tone, 44100)
            (bank / "Bb2.flac").write_bytes(b"not an extra root")
            dest.mkdir()
            m.convert(source, dest)
            self.assertEqual(len(list((dest / "Test").glob("*.wav"))), 35)
            sf.write(bank / "G2.wav", tone, 44100, subtype="PCM_16")
            with self.assertRaisesRegex(ValueError, "duplicate note"):
                convert()
            (bank / "G2.flac").unlink()
            convert()  # A bank may mix WAV and FLAC notes.
            (bank / "G2.wav").unlink()
            for audio, rate, message in ((tone, 22050, "expected mono"),
                                          (np.column_stack((tone, tone)), 44100, "expected mono"),
                                          (np.zeros(4410), 44100, "silent audio")):
                sf.write(bank / "G2.flac", audio, rate)
                with self.assertRaisesRegex(ValueError, message):
                    convert()
            (bank / "G2.flac").write_bytes(b"corrupt FLAC")
            with self.assertRaises(sf.LibsndfileError):
                convert()


if __name__ == "__main__":
    unittest.main()
