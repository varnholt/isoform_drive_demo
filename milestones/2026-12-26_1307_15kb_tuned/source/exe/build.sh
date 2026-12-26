# builds, next to this file: autobahn.exe, with a window mode and tests, and tunnel.exe, the small one to hand out
set -e; cd "$(dirname "$0")"; python gen.py
(cd ../music && python song.py && ../tools/sointu/sointu-Windows/sointu-compile.exe -arch=386 -o song song.yml) && python songdata.py
clang -O3 -ffp-contract=off pack.c -Wno-deprecated-declarations -o pack.exe
clang -O3 -ffp-contract=off -march=native -DSLOT_BITS=18 pack.c -Wno-deprecated-declarations -o search.exe   # a little less exact but much faster
 ./pack.exe tunnel.min packed.h ../music/songdata.bin
LIBS="-lopengl32 -lgdi32 -luser32 -ldwmapi -lwinmm -lkernel32"; WARN="-Wall -Wno-deprecated-declarations -Wno-logical-op-parentheses -Wno-unused-variable -Wno-unused-but-set-variable"
clang -m32 -msse2 -O2 -ffp-contract=off $WARN main.c ../music/song.obj -o autobahn.exe $LIBS ${1:--Wl,/subsystem:windows,/entry:mainCRTStartup} & test=$!
clang -m32 -msse2 -Oz -ffp-contract=off $WARN -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -mno-stack-arg-probe -fomit-frame-pointer -nostdlib tunnel.c ../music/song.obj -o tunnel.exe $LIBS -fuse-ld=lld -Wl,/safeseh:no,/subsystem:windows,/entry:start,/nodefaultlib,/opt:ref,/opt:icf,/merge:.rdata=.text,/ignore:4254,/map:tunnel.map,/dynamicbase:no,/fixed
wait $test; ls -l autobahn.exe tunnel.exe
