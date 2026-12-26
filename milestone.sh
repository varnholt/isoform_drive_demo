# milestone.sh NAME: keeps the current program together with everything needed to rebuild it, never overwrites
cd "$(dirname "$0")"; d=milestones/$(date +%Y-%m-%d_%H%M)_$1; [ -e "$d" ] && { echo "$d exists already"; exit 1; }
mkdir -p $d/source/{exe,music} && cp exe/autobahn.exe $d/autobahn_$1.exe && cp tunnel.frag $d/source/ && cp exe/{gen.py,realtime.glsl,main.c,build.sh} $d/source/exe/ && cp music/{song.py,song.yml} $d/source/music/ && ls -la $d/*.exe
