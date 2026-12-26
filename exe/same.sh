# same.sh OLD.exe NEW.exe: do both draw exactly the same pictures? fixed resolution, 12 places around the lap
cd "$(dirname "$0")"; export SCALE=.6; d=$(mktemp -d); o=$(realpath "$1"); n=$(realpath "$2")
timeout 20 "$n" film 0 .05 60 640 360 - || { echo "the new program does not run"; exit 1; }
one(){ for v in o n; do timeout 30 "${!v}" film $1 $(python -c "print($1+.05)") 60 1280 720 $(cygpath -m $d)/$v$1 2>/dev/null; done
  python - $(cygpath -m $d) $1 <<'P'
import sys,numpy as np
a,b=[np.fromfile(sys.argv[1]+'/'+v+sys.argv[2],'u1').astype(int) for v in 'on'];e=abs(a-b)
print('%5s s: %d pictures, %.4f%% of values differ, largest difference %d of 255'%(sys.argv[2],a.size//(1280*720*3),100*(e>0).mean(),e.max()))
P
}
for t in 0 1.4 2.8 4.2 5.5 6.8 8.0 9.5 11.2 12.6 14 15.3; do one $t & [ $(jobs -r | wc -l) -ge 6 ] && wait -n; done; wait; rm -r $d
