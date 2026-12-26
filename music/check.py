"""Measures the second round of a recorded song: loudness, balance, ducking, join. Draws build/song.png.

python music/check.py FILE.wav      (16 bit, 128 s)
"""

import numpy as np, wave, sys
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

w = wave.open(sys.argv[1])
n = w.getnframes()
a = np.frombuffer(w.readframes(n), "<i2").reshape(-1, 2) / 32768.0
L = 64 * 44100
print("length", n / 44100, "s; first round peak", abs(a[:L]).max())
b = a[L : 2 * L]
m = b.mean(1)
bar = L // 24
print("peak %.3f  clipped samples %d  average offset %.4f" % (abs(b).max(), (abs(b) > 0.999).sum(), m.mean()))
S = np.abs(np.fft.rfft(m * np.hanning(L))) ** 2
f = np.fft.rfftfreq(L, 1 / 44100)
E = lambda lo, hi: S[(f >= lo) & (f < hi)].sum()
t = E(20, 20000)
print(
    "share in dB:",
    {
        k: round(10 * np.log10(E(*v) / t), 1)
        for k, v in {
            "sub 20-60": (20, 60),
            "bass 60-150": (60, 150),
            "low mid 150-500": (150, 500),
            "mid 500-2k": (500, 2000),
            "high 2-6k": (2000, 6000),
            "air 6-16k": (6000, 16000),
        }.items()
    },
)
print(
    "loudness per bar dB:",
    [round(20 * np.log10(np.sqrt((m[i * bar : (i + 1) * bar] ** 2).mean())), 1) for i in range(24)],
)
print(
    "stereo side/mid dB: %.1f" % (10 * np.log10(((b[:, 0] - b[:, 1]) ** 2).mean() / ((b[:, 0] + b[:, 1]) ** 2).mean()))
)
print("join: step %.4f, usual step %.4f" % (abs(m[0] - m[-1]), np.abs(np.diff(m)).mean()))
fig, x = plt.subplots(3, 1, figsize=(16, 11))
x[0].plot(np.arange(L)[::40] / 44100, m[::40], lw=0.3)
x[0].set_xlim(0, 64)
x[1].specgram(m, 4096, 44100, noverlap=2048, vmin=-130, vmax=-40)
x[1].set_yscale("symlog", linthresh=200)
x[1].set_ylim(30, 18000)
z = m[16 * bar : 18 * bar]
x[2].plot(np.arange(len(z)) / 44100, z, lw=0.4)
x[2].set_xlim(0, len(z) / 44100)
plt.tight_layout()
plt.savefig("build/song.png", dpi=70)
