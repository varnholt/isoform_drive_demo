#!/bin/bash
# same_pictures.sh OLD_TEST.exe [NEW_TEST.exe]: do both draw the same pictures? Fails if not.
# Compares three pictures at each of 12 places around the lap and 4 in the opening. Every milestone has its test_version.exe.
set -e
old=$(realpath "$1"); new=$(realpath "${2:-$(dirname "$0")/../build/drive_test.exe}")
work=$(mktemp -d); trap 'rm -r "$work"' EXIT
export SCALE=.6
timeout 20 "$new" film 0 .05 60 640 360 - 2>/dev/null || { echo "the new program does not run"; exit 1; }

compare(){ # TIME, with INTRO set for the opening
   to=$(python -c "print($1 + .05)")
   timeout 40 "$old" film $1 $to 60 1280 720 "$(cygpath -m $work)/old$1${INTRO:+ intro}" 2>/dev/null
   timeout 40 "$new" film $1 $to 60 1280 720 "$(cygpath -m $work)/new$1${INTRO:+ intro}" 2>/dev/null
   python - "$(cygpath -m $work)" "$1${INTRO:+ intro}" <<'P'
import sys
import numpy as np

folder, name = sys.argv[1:]
old, new = (np.fromfile(f"{folder}/{version}{name}", "u1").astype(int) for version in ("old", "new"))
assert len(old) == len(new) > 0, "missing pictures"
difference = abs(old - new)
print(f"{name:>10} {100 * (difference > 0).mean():.4f}% of values differ, by up to {difference.max()} of 255")
sys.exit(int(difference.max() > 0))
P
}
failed=0
for time in 0 1.4 2.8 4.2 5.5 6.8 8.0 9.5 11.2 12.6 14 15.3; do compare $time || failed=1; done
export INTRO=1
for time in 1.5 4 7.3 11; do compare $time || failed=1; done
[ $failed = 0 ] && echo "all the same" || { echo "DIFFERENT"; exit 1; }
