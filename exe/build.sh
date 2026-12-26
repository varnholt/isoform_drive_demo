# builds, next to this file: autobahn.exe, with a window mode and tests, and tunnel.exe, the small one to hand out
set -e; cd "$(dirname "$0")"; python gen.py
(cd ../music && python song.py && ../tools/sointu/sointu-Windows/sointu-compile.exe -arch=amd64 -o song song.yml && sed -i -E 's/^section \.\S+ code align=1/section .text code align=1/;s/^section \.\S+ data align=1/section .rdata rdata align=1/;s/^section \.synth_object/section .bss/' song.asm && ../tools/nasm/nasm-2.16.03/nasm.exe -f win64 song.asm -o song.obj)
LIBS="-lopengl32 -lgdi32 -luser32 -ldwmapi -lwinmm -lkernel32"; WARN="-Wall -Wno-deprecated-declarations -Wno-unused-variable -Wno-unused-but-set-variable"
clang -O2 $WARN main.c ../music/song.obj -o autobahn.exe $LIBS ${1:--Wl,/subsystem:windows,/entry:mainCRTStartup} &
clang -DTINY -Oz $WARN -ffast-math -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -mno-stack-arg-probe -nostdlib main.c ../music/song.obj -o tunnel.exe $LIBS -fuse-ld=lld -Wl,/subsystem:windows,/entry:start,/nodefaultlib,/opt:ref,/opt:icf,/merge:.rdata=.text,/ignore:4254
wait; ls -l autobahn.exe tunnel.exe
