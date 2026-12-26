"""Does the scene join up when it repeats? Compares the pictures around the join with ordinary neighbours.

python tests/lap_join.py
"""

import os
import pathlib
import subprocess

import numpy as np

PROGRAM = pathlib.Path(__file__).parent.parent / "build/drive_test.exe"
WIDTH, HEIGHT, FPS, REPEATS_AFTER = 1280, 720, 60, 32


def film(start, count):
    command = [PROGRAM, "film", str(start), str(start + count / FPS), str(FPS), str(WIDTH), str(HEIGHT), "stdout"]
    raw = subprocess.run(command, env=dict(os.environ, SCALE=".6"), capture_output=True, check=True).stdout
    return np.frombuffer(raw, "u1").reshape(count, -1).astype(int)


def difference(a, b):
    return abs(a - b).mean()


end = film(REPEATS_AFTER - 4 / FPS, 4)
beginning = film(REPEATS_AFTER, 4)
one_round_later = film(2 * REPEATS_AFTER, 4)
usual = [difference(a, b) for part in (end, beginning) for a, b in zip(part, part[1:])]
join = difference(end[-1], beginning[0])
repeat = difference(beginning[0], one_round_later[0])
print(f"neighbours differ by {min(usual):.2f} to {max(usual):.2f}, across the join {join:.2f}")
print(f"same moment one round later differs by {repeat:.2f}")
assert join < 1.3 * max(usual) and repeat < 0.3 * min(usual), "the join is visible"
