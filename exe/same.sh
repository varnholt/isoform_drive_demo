# same.sh OLD.exe NEW.exe: do both draw exactly the same pictures? fixed resolution, 12 places around the lap
cd "$(dirname "$0")"; export SCALE=.6; d=$(mktemp -d); o=$(realpath "$1"); n=$(realpath "$2")
for t in 0 1.4 2.8 4.2 5.5 6.8 8.0 9.5 11.2 12.6 14 15.3; do for v in o n; do "${!v}" film $t $(python -c "print($t+.05)") 60 1280 720 $(cygpath -m $d)/$v$t 2>/dev/null; done
  python - $(cygpath -m $d) $t <<'P'
import sys,numpy as np
a,b=[np.fromfile(sys.argv[1]+'/'+v+sys.argv[2],'u1').astype(int) for v in 'on'];e=abs(a-b)
print('%5s s: %d pictures, %.4f%% of values differ, largest difference %d of 255'%(sys.argv[2],a.size//(1280*720*3),100*(e>0).mean(),e.max()))
P
done; rm -r $d
