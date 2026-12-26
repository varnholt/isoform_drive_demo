#!/bin/bash
# build.sh: makes build/drive.exe, the small program to hand out, and build/drive_test.exe, the same with a window
# mode, a film mode and measurements.
set -e
cd "$(dirname "$0")"
mkdir -p build

# picture code: car, driver and renderer in one text, shortened
python tools/generate_shader.py

# music: Sointu turns the song into a small synthesizer plus notes; the notes are taken out so they can be packed
OUT=build/song python music/song.py
(cd build && ../third_party/sointu/sointu-Windows/sointu-compile.exe -arch=386 -o song song.yml)
python tools/extract_song_data.py

# pack both texts. "search" is a less exact but much faster packer, for finding better settings and names
PACKER_FLAGS="-O3 -ffp-contract=off -Isrc -Wno-deprecated-declarations"
clang $PACKER_FLAGS tools/pack.c -o build/pack.exe
clang $PACKER_FLAGS -march=native -DSLOT_BITS=18 tools/pack.c -o build/search.exe
(cd build && ./pack.exe demo.min packed.h songdata.bin)

COMMON="-m32 -msse2 -ffp-contract=off -Isrc -Ibuild -Wall -Wno-deprecated-declarations -Wno-logical-op-parentheses"
LIBS="-lopengl32 -lgdi32 -luser32 -ldwmapi -lwinmm -lkernel32"
clang $COMMON -O2 src/drive_test.c build/song.obj -o build/drive_test.exe $LIBS \
   -Wl,/subsystem:windows,/entry:mainCRTStartup &
test_build=$!

# the small one: no standard library, no fixed-up addresses, everything in as few sections as possible
SMALL="-Oz -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -mno-stack-arg-probe -fomit-frame-pointer"
LINK="/subsystem:windows,/entry:start,/nodefaultlib,/safeseh:no,/dynamicbase:no,/fixed"
LINK="$LINK,/opt:ref,/opt:icf,/merge:.rdata=.text,/ignore:4254,/map:build/drive.map"
clang $COMMON $SMALL -nostdlib src/drive.c build/song.obj -o build/drive.exe $LIBS -fuse-ld=lld -Wl,$LINK
wait $test_build

size=$(stat -c %s build/drive.exe)
echo "build/drive.exe: $size bytes, limit 16384"
[ "$size" -le 16384 ] || { echo "TOO LARGE"; exit 1; }
