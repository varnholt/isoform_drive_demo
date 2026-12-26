#!/bin/bash
# still.sh TIME OUT.png [WIDTH HEIGHT]: one picture of the scene. With INTRO=1 also logo and title.
# Runs half a second up to TIME first, so that everything has settled.
set -e -o pipefail
out=$(realpath -m "$2"); width=${3:-1920}; height=${4:-1080}
cd "$(dirname "$0")/.."
from=$(python -c "print(max(0, $1 - .5))"); to=$(python -c "print(max(0, $1 - .5) + .5)")
mkdir -p "$(dirname "$out")"
build/drive_test.exe film $from $to 60 $width $height stdout |
   tail -c $((width * height * 3)) |
   ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s ${width}x$height -i - "$(cygpath -m "$out")"
