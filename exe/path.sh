# path.sh: small film of the whole path plus an overview of the two transitions
cd "$(dirname "$0")"; ./autobahn.exe film 0 16 30 960 540 p.raw 2>&1 | tail -1
ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s 960x540 -r 30 -i p.raw -vf "select='between(t,3.2,8.8)+between(t,11.2,16)',setpts=N/30/TB,fps=30,select='not(mod(n,15))',scale=480:270,tile=4x5" -fps_mode vfr -frames:v 1 ref/path.png; rm p.raw
