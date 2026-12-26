"""Compares the program's own music with a recording, for example from an earlier version or from Sointu's player.

build/drive_test.exe song build/song.raw, then: python tests/compare_song.py build/song.raw REFERENCE.wav|REFERENCE.raw
"""

import sys
import wave

import numpy as np


def load(path):
    if path.endswith(".wav"):
        with wave.open(path) as file:
            return np.frombuffer(file.readframes(file.getnframes()), "<i2").reshape(-1, 2) / 32768.0
    return np.fromfile(path, "<f4").reshape(-1, 2)


def loudness(samples):
    return 20 * np.log10(np.sqrt((samples**2).mean()) + 1e-9)


song, reference = load(sys.argv[1]), load(sys.argv[2])
length = min(len(song), len(reference))
song, reference = song[:length], reference[:length]
print(f"{length / 44100:.1f} s, peak {abs(song).max():.2f}, invalid values {np.isnan(song).sum()}")
print(
    f"song {loudness(song):.1f} dB, reference {loudness(reference):.1f} dB, difference {loudness(song - reference):.1f} dB"
)
assert not np.isnan(song).any() and loudness(song - reference) < loudness(reference) - 40, "the songs differ"
