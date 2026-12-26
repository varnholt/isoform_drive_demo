#!/bin/bash
# youtube.sh: renders the video for YouTube into video/drive_youtube.mp4, 3840x2160 at 60 pictures a second.
# The scene repeats after 32 s, so only the opening round and one ordinary round are drawn; the latter is used three
# times. Together that is one pass of the music, fading out. Takes about ten minutes and needs an NVIDIA card.
set -e -o pipefail
cd "$(dirname "$0")/.."
mkdir -p video
SIZE=3840x2160
COLOURS="-colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv"

render_round(){ # FROM TO FILE
   INTRO=1 SCALE=.6 build/drive_test.exe film $1 $2 60 ${SIZE/x/ } stdout |
      ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s $SIZE -r 60 -i - \
         -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" \
         -c:v h264_nvenc -preset p5 -rc constqp -qp 10 $COLOURS $3
}
render_round 0 32 video/opening.mp4
render_round 32 64 video/round.mp4
build/drive_test.exe song video/song.raw
printf "file opening.mp4\nfile round.mp4\nfile round.mp4\nfile round.mp4\n" > video/parts.txt

ffmpeg -y -loglevel error -f concat -i video/parts.txt -f f32le -ar 44100 -ac 2 -i video/song.raw -t 128 \
   -vf "fade=t=out:st=124:d=3.8" -af "volume=-3dB,afade=t=out:st=123:d=4.8,aresample=48000" \
   -c:v h264_nvenc -preset p7 -rc vbr -cq 17 -b:v 0 -maxrate 120M -bufsize 240M -bf 2 -g 30 $COLOURS \
   -c:a aac -b:a 384k -movflags +faststart video/drive_youtube.mp4
rm video/opening.mp4 video/round.mp4 video/parts.txt video/song.raw
ls -l video/drive_youtube.mp4
