# milestone.sh NAME: keeps the current programs together with everything needed to rebuild them, never overwrites
set -e; cd "$(dirname "$0")"; d=milestones/$(date +%Y-%m-%d_%H%M)_$1; [ -e "$d" ] && { echo "$d exists already"; exit 1; }
mkdir -p $d/source/exe $d/source/music; cp exe/drive.exe $d/drive_$1.exe; cp exe/autobahn.exe $d/test_version.exe
cp -r tunnel.frag isoform $d/source/; cp exe/{*.py,*.glsl,*.c,*.h,names.txt,build.sh} $d/source/exe/; cp music/{song.py,song.yml} $d/source/music/; ls -la $d/*.exe
