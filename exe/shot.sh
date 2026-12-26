# shot.sh TIME OUT.png [W H]: one picture after a short run-up
cd "$(dirname "$0")"; W=${3:-1920};H=${4:-1080}
./autobahn.exe film $1 $(python -c "print($1+.5)") 60 $W $H $2.raw && python - $2 $W $H <<'P'
import sys;from PIL import Image;o,w,h=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
d=open(o+'.raw','rb');d.seek(-w*h*3,2);Image.frombytes('RGB',(w,h),d.read()).save(o)
P
rm -f $2.raw
