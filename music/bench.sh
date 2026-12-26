# bench.sh [instrument]: speed of the compiled synth for 2 bars of the last section
cd "$(dirname "$0")"; n=${1:-all}; d=stems/b_$(echo "$n" | md5sum | cut -c1-8); mkdir -p $d
[ "$n" = all ] && OUT=$d/bench_song python song.py || SOLO="$n" OUT=$d/bench_song python song.py
python - $d/bench_song.yml <<'P'
import yaml,sys
s=yaml.safe_load(open(sys.argv[1]));s['score']['length']=2
for t in s['score']['tracks']:t['order']=t['order'][16:18]
yaml.safe_dump(s,open(sys.argv[1],'w'))
P
../tools/sointu/sointu-Windows/sointu-compile.exe -arch=amd64 -o $d/bench_song $d/bench_song.yml && ../tools/nasm/nasm-2.16.03/nasm.exe -f win64 $d/bench_song.asm -o $d/bench_song.obj && clang -O2 -w -I$d bench.c $d/bench_song.obj -o $d/b.exe && printf "%s: " "$n" && timeout 25 $d/b.exe
