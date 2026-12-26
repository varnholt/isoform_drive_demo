"""How evenly did the pictures come? First: TRACE=build/trace.txt build/drive_test.exe (runs 15 s, full screen)

python tests/frame_times.py build/trace.txt
"""

import sys

import numpy as np

LATE_MS = 20

time, since_last, step, sound_ahead, drawing, scale = np.loadtxt(sys.argv[1]).T
print("second  pictures  late  longest ms  sound ahead ms      scale")
for second in range(int(time.max()) + 1):
    now = time.astype(int) == second
    late = (since_last[now] > LATE_MS).sum()
    sound = f"{sound_ahead[now].min():6.1f} ..{sound_ahead[now].max():6.1f}"
    print(
        f"{second:6} {now.sum():9} {late:5} {since_last[now].max():11.1f}  {sound}  {scale[now].min():.2f} .. {scale[now].max():.2f}"
    )
print(f"late pictures: {(since_last > LATE_MS).sum()} of {len(time)}, longest {since_last.max():.1f} ms")
