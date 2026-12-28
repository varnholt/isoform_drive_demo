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

# Several compilers and settings; the smallest result wins. Microsoft's compiler takes part if it is on the path.
WARN="-Wall -Wno-deprecated-declarations -Wno-logical-op-parentheses"
BASE="-m32 -ffp-contract=off -Isrc -Ibuild $WARN -DCRINKLER -fno-builtin -fno-stack-protector"
BASE="$BASE -fno-asynchronous-unwind-tables -mno-stack-arg-probe -fomit-frame-pointer -ffunction-sections -fdata-sections"
cc(){ name=$1; shift; clang $BASE "$@" -c src/drive.c -o build/v_$name.obj || echo "$name does not compile"; }
rm -f build/v_*
cc os -Os -msse2
cc oz -Oz -msse2
cc os_x87 -Os -mno-sse
cc os_fast -Os -msse2 -ffast-math
cc os_386 -Os -msse2 -march=i386 -msse2
cc os_frame -Os -msse2 -fno-omit-frame-pointer
cc os_noinline -Os -msse2 -fno-inline
cc os_novec -Os -msse2 -fno-vectorize -fno-slp-vectorize -fno-unroll-loops
cc os_sse42 -Os -msse4.2
cc o1 -O1 -msse2
if [ -n "$MS_CL" ]; then
   ms(){ name=$1; shift; MSYS2_ARG_CONV_EXCL="*" "$MS_CL" /nologo /c /DCRINKLER /Isrc /Ibuild /GS- /Gs9999999 /fp:fast /Zl /TC \
      "$@" src/drive.c /Fobuild/v_$name.obj || echo "$name does not compile"; }
   ms ms_x87 /O1 /Oi /arch:IA32 /QIfist
   ms ms_sse /O1 /Oi /arch:SSE2
   ms ms_stdcall /O1 /Oi /arch:IA32 /QIfist /Gz
   ms ms_os /O1 /Os /Oi- /arch:SSE2
   head -c 4 build/v_ms_x87.obj | od -An -tx1
fi

link(){ # OBJECT NAME MODE TRIES [more options]
   object=$1; name=$2; mode=$3; tries=$4; shift 4
   MSYS2_ARG_CONV_EXCL="*" "$CRINKLER" /CRINKLER /SUBSYSTEM:WINDOWS /ENTRY:start /NODEFAULTLIB /UNSAFEIMPORT \
      /COMPMODE:$mode /ORDERTRIES:$tries /HASHTRIES:100 /UNALIGNCODE /PRINT:IMPORTS /LIBPATH:"$SDK_LIBS" "$@" \
      /REPORT:build/$name.html /OUT:build/$name.exe build/v_$object.obj build/song_whole.obj \
      kernel32.lib user32.lib gdi32.lib opengl32.lib winmm.lib dwmapi.lib > build/$name.log 2>&1 ||
      { echo "$name failed: $(grep -i error build/$name.log | head -3 | tr '\n' ' ')"; return 0; }
   echo "$(stat -c %s build/$name.exe) $name $(grep -E "Ideal compressed size" build/$name.log | tail -3 | grep -oE "(Code|Data|Text): [0-9]+" | tr '\n' ' ')"
}
best(){ grep -E "^[0-9]" build/sizes.txt | sort -n | head -1 | cut -d' ' -f2; }
for object in build/v_*.obj; do name=$(basename $object .obj); link ${name#v_} ${name#v_} FAST 200; done | tee build/sizes.txt
winner=$(best); echo "best compiler setting: $winner"
{
   link $winner c_slow SLOW 3000
   link $winner c_calls SLOW 3000 /TRANSFORM:CALLS
   link $winner c_saturate SLOW 3000 /SATURATE
   link $winner c_onepart SLOW 3000 /TEXTPART:NO
   link $winner c_range SLOW 3000 /RANGE:opengl32
   link $winner c_veryslow VERYSLOW 10000
} | tee -a build/sizes.txt
final=$(best)
cp build/$final.exe build/drive_crinkler.exe; cp build/$final.html build/crinkler_report.html
echo "build/drive_crinkler.exe: $(stat -c %s build/drive_crinkler.exe) bytes, from $final, compiler setting $winner"
