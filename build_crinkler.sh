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
clang $BASE -Oz -msse2 -c src/drive.c -o build/v_clang_sse.obj
clang $BASE -Oz -mno-sse -c src/drive.c -o build/v_clang_x87.obj
clang $BASE -Oz -msse2 -mno-push-args -c src/drive.c -o build/v_clang_nopush.obj
clang $BASE -Os -msse2 -c src/drive.c -o build/v_clang_os.obj
if command -v cl >/dev/null; then
   MS="/nologo /c /DCRINKLER /Isrc /Ibuild /GS- /Gs9999999 /fp:fast /Zl /Gy /Gw /TC src/drive.c"
   export MSYS2_ARG_CONV_EXCL="*"
   cl $MS /O1 /Oi /arch:IA32 /QIfist /Fobuild/v_ms_x87.obj
   cl $MS /O1 /Oi /arch:SSE2 /Fobuild/v_ms_sse.obj
   cl $MS /O1 /Oi /arch:IA32 /QIfist /Gz /Fobuild/v_ms_stdcall.obj
fi

link(){ # NAME MODE
   MSYS2_ARG_CONV_EXCL="*" "$CRINKLER" /CRINKLER /SUBSYSTEM:WINDOWS /ENTRY:start /NODEFAULTLIB /UNSAFEIMPORT \
      /COMPMODE:$2 /ORDERTRIES:$3 /HASHTRIES:100 /UNALIGNCODE /PRINT:IMPORTS /LIBPATH:"$SDK_LIBS" \
      /REPORT:build/$1.html /OUT:build/$1.exe build/$1.obj build/song_whole.obj \
      kernel32.lib user32.lib gdi32.lib opengl32.lib winmm.lib dwmapi.lib > build/$1.log 2>&1 ||
      { echo "$1 failed:"; tail -8 build/$1.log; return 0; }
   echo "$(stat -c %s build/$1.exe) $1 $(grep -E "Ideal compressed size" build/$1.log | grep -oE "(Code|Data|Text): [0-9]+" | tr '\n' ' ')"
}
for object in build/v_*.obj; do name=$(basename $object .obj); link $name FAST 200; done | tee build/sizes.txt
best=$(grep -E "^[0-9]" build/sizes.txt | sort -n | head -1 | cut -d' ' -f2)
link $best ${COMPMODE:-SLOW} ${ORDERTRIES:-3000}
cp build/$best.exe build/drive_crinkler.exe; cp build/$best.html build/crinkler_report.html; cat build/$best.log | grep -v "^ *$" | head -70
echo "build/drive_crinkler.exe: $(stat -c %s build/drive_crinkler.exe) bytes, from $best"
