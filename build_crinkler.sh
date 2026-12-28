#!/bin/bash
# build_crinkler.sh: makes build/drive_crinkler.exe, the same demo as build.sh but linked by Crinkler, which packs the
# whole program and not only the picture code. Needs CRINKLER (path of Crinkler.exe) and SDK_LIBS (the folder with the
# 32-bit kernel32.lib of the Windows SDK). COMPMODE and ORDERTRIES trade time for size.
set -e
cd "$(dirname "$0")"
mkdir -p build
python tools/generate_shader.py
python tools/text_to_c.py build/demo.min build/picture_code.h

OUT=build/song python music/song.py
(cd build && ../third_party/sointu/sointu-Windows/sointu-compile.exe -arch=386 -o song song.yml &&
   ../third_party/nasm/nasm-2.16.03/nasm.exe -f win32 song.asm -o song_whole.obj)
python tools/extract_song_data.py
clang -O3 -ffp-contract=off -Isrc -Wno-deprecated-declarations tools/pack.c -o build/pack.exe
(cd build && ./pack.exe demo.min packed.h songdata.bin)

# Several compilers and settings; the smallest result wins. Microsoft's compiler takes part if it is on the path.
WARN="-Wall -Wno-deprecated-declarations -Wno-logical-op-parentheses"
BASE="-m32 -ffp-contract=off -Isrc -Ibuild $WARN -fno-builtin -fno-stack-protector"
BASE="$BASE -fno-asynchronous-unwind-tables -mno-stack-arg-probe -fomit-frame-pointer -ffunction-sections -fdata-sections"
cc(){ name=$1; shift; clang $BASE "$@" -c src/drive.c -o build/v_$name.obj || echo "$name does not compile"; }
rm -f build/v_*
cc plain -O1 -msse2 -DPLAIN_TEXT # Crinkler packs the picture code and the notes
cc plain_oz -Oz -msse2 -DPLAIN_TEXT
cc own -O1 -msse2 # our own packer does, and Crinkler packs our unpacker
cc own_oz -Oz -msse2
for old in plain plain_oz; do cp build/song_whole.obj build/song_$old.obj; done
for new in own own_oz; do cp build/song.obj build/song_$new.obj; done

link(){ # OBJECT NAME MODE TRIES [more options]
   object=$1; name=$2; mode=$3; tries=$4; shift 4
   MSYS2_ARG_CONV_EXCL="*" "$CRINKLER" /CRINKLER /SUBSYSTEM:WINDOWS /ENTRY:start /NODEFAULTLIB /UNSAFEIMPORT \
      /COMPMODE:$mode /ORDERTRIES:$tries /HASHTRIES:100 /UNALIGNCODE /PRINT:IMPORTS /LIBPATH:"$SDK_LIBS" "$@" \
      /REPORT:build/$name.html /OUT:build/$name.exe build/v_$object.obj build/song_$object.obj \
      kernel32.lib user32.lib gdi32.lib opengl32.lib winmm.lib dwmapi.lib > build/$name.log 2>&1 ||
      { echo "$name failed: $(grep -i error build/$name.log | head -3 | tr '\n' ' ')"; return 0; }
   echo "$(stat -c %s build/$name.exe) $name $(grep -E "Ideal compressed size" build/$name.log | tail -3 | grep -oE "(Code|Data|Text): [0-9]+" | tr '\n' ' ')"
}
best(){ grep -E "^[0-9]" build/sizes.txt | sort -n | head -1 | cut -d' ' -f2; }
for object in build/v_*.obj; do name=$(basename $object .obj); link ${name#v_} ${name#v_} FAST 200; done | tee build/sizes.txt
for object in plain plain_oz own own_oz; do link $object slow_$object SLOW 2000 /SATURATE; done | tee -a build/sizes.txt
final=$(best)
cp build/$final.exe build/drive_crinkler.exe; cp build/$final.html build/crinkler_report.html
echo "build/drive_crinkler.exe: $(stat -c %s build/drive_crinkler.exe) bytes, from $final"
