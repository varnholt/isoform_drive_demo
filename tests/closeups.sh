#!/bin/bash
# closeups.sh NAME: the car from its five trickiest sides, into build/shots/NAME_*.png. Compare before and after a change.
# One after the other on purpose: several at once slow each other down, and the program answers with coarser pictures.
set -e
cd "$(dirname "$0")/.."
i=0
for time in 1 5.7 6.9 9.1 14.7; do
   i=$((i + 1))
   bash tests/still.sh $time build/shots/$1_$i.png 1920 1200 2>/dev/null
done
ls build/shots/$1_*.png
