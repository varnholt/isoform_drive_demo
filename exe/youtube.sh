#!/bin/bash
# youtube.sh: renders the video for YouTube, 3840x2160 at 60 pictures a second, into ../video/drive_youtube.mp4
# The opening half minute once, then the 32 s after which the scene repeats, three times; one pass of the music, fading out.
set -eo pipefail
cd "$(dirname "$0")"; V=../video; mkdir -p $V
CONV="scale=out_color_matrix=bt709:out_range=tv,format=yuv420p"; TAGS="-colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv"
part(){ INTRO=1 SCALE=.6 ./autobahn.exe film $1 $2 60 3840 2160 stdout | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s 3840x2160 -r 60 -i - \
  -vf "$CONV" -c:v h264_nvenc -preset p5 -rc constqp -qp 10 $TAGS $3; }
part 0 32 $V/part_a.mp4; part 32 64 $V/part_b.mp4
./autobahn.exe song $V/song.raw
printf "file part_a.mp4\nfile part_b.mp4\nfile part_b.mp4\nfile part_b.mp4\n" > $V/parts.txt
ffmpeg -y -loglevel error -f concat -i $V/parts.txt -f f32le -ar 44100 -ac 2 -i $V/song.raw -t 128 -vf "fade=t=out:st=124:d=3.8" -af "volume=-3dB,afade=t=out:st=123:d=4.8,aresample=48000" \
  -c:v h264_nvenc -preset p7 -rc vbr -cq 17 -b:v 0 -maxrate 120M -bufsize 240M -bf 2 -g 30 $TAGS -c:a aac -b:a 384k -movflags +faststart $V/drive_youtube.mp4
rm -f $V/part_a.mp4 $V/part_b.mp4 $V/parts.txt $V/song.raw
echo done
