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

SMALL="-Oz -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -mno-stack-arg-probe -fomit-frame-pointer"
clang -m32 -msse2 -ffp-contract=off -Isrc -Ibuild -Wall -Wno-deprecated-declarations -Wno-logical-op-parentheses \
   $SMALL -ffunction-sections -fdata-sections -DCRINKLER -c src/drive.c -o build/drive_crinkler.obj

MSYS2_ARG_CONV_EXCL="*" "$CRINKLER" /CRINKLER /SUBSYSTEM:WINDOWS /ENTRY:start /NODEFAULTLIB /UNSAFEIMPORT \
   /COMPMODE:${COMPMODE:-SLOW} /ORDERTRIES:${ORDERTRIES:-1000} /HASHTRIES:100 /UNALIGNCODE /PRINT:IMPORTS \
   /LIBPATH:"$SDK_LIBS" /REPORT:build/crinkler_report.html /OUT:build/drive_crinkler.exe \
   build/drive_crinkler.obj build/song_whole.obj \
   kernel32.lib user32.lib gdi32.lib opengl32.lib winmm.lib dwmapi.lib
echo "build/drive_crinkler.exe: $(stat -c %s build/drive_crinkler.exe) bytes"
