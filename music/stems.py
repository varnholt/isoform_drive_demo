"""Renders every instrument alone and prints peak and loudness for bars 17-24, plus the level of the first section.

Run it inside music/. Needs sointu-play.exe from the Sointu 0.6.0 download, next to the included sointu-compile.exe.
"""

import subprocess, os, numpy as np, re
from concurrent.futures import ThreadPoolExecutor

names = re.findall(r"^inst\(\s*[\"'](.+?)[\"']", open("song.py").read(), re.M)
os.makedirs("../build/stems", exist_ok=True)


def go(n):
    e = dict(os.environ, SOLO=n, RAW="1", OUT="../build/stems/" + n.replace(" ", "_"))
    subprocess.run(["python", "song.py"], env=e, check=True)
    f = e["OUT"]
    subprocess.run(
        ["../third_party/sointu/sointu-Windows/sointu-play.exe", "-r", f + ".yml"], check=True, capture_output=True
    )
    w = os.path.basename(f) + ".raw"
    a = np.fromfile(w, "<f4").reshape(-1, 2)[: 64 * 44100]
    os.remove(w)
    os.remove(f + ".yml")
    m = a.mean(1)
    bar = 117600
    c = m[16 * bar : 23 * bar]
    S = np.abs(np.fft.rfft(c * np.hanning(len(c)))) ** 2
    q = np.fft.rfftfreq(len(c), 1 / 44100)
    r = lambda x: 20 * np.log10(np.sqrt((x**2).mean()) + 1e-9)
    return "%-9s peak %.2f  rms %.1f dB  first section %.1f  offset %.3f  centre %5.0f Hz  max bar %.1f" % (
        n,
        abs(a).max(),
        r(c),
        r(m[: 7 * bar]),
        c.mean(),
        (S * q).sum() / S.sum(),
        max(r(m[i * bar : i * bar + bar]) for i in range(24)),
    )


with ThreadPoolExecutor(6) as p:
    print("\n".join(p.map(go, names)))
