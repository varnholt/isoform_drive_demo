# Drive

A fast orange car in an autobahn tunnel, in real time, with music, in less than 16 KB.

Press Esc to leave. Needs Windows and a fairly strong graphics card with OpenGL 4.3.

| Folder | What it holds |
| --- | --- |
| `tunnel.frag` | the car's shape, and the slow path-traced version it was designed in |
| `exe/` | the real-time program: `realtime.glsl` draws the picture, `main.c` opens the window and plays the music |
| `isoform/` | the scene for [isoform](https://github.com/varnholt/isoform) 0.5.0 or later. `drive.isoform` has the car in parts and the driver; the build reads the driver from it. `autobahn_tunnel.isoform` is the original tunnel scene |
| `music/` | `song.py` holds the song and its instruments |
| `milestones/` | a finished program for each step, with its sources |

## Building

Needs Git Bash, clang with its linker lld (Windows, able to build 32-bit programs) and Python with PyYAML. Two other people's programs are included with
their licences: [Sointu](https://github.com/vsariola/sointu) 0.6.0, which turns the song into code,
and [NASM](https://www.nasm.us) 2.16.03.

- `bash exe/build.sh` makes `exe/drive.exe`, the small program, and `exe/autobahn.exe`, the same with a window mode and tests.
- `bash exe/same.sh OLD.exe NEW.exe` checks that two test versions draw identical pictures.
- `pwsh exe/live.ps1 exe/drive.exe` runs the small program for real and photographs the screen.
- `bash exe/shot.sh TIME OUT.png W H` takes a still, `bash exe/crops.sh NAME` close-ups of the tricky places.
- `TRACE=FILE exe/autobahn.exe`, then `python exe/trace.py FILE`, shows whether the pictures came evenly.
- `bash exe/youtube.sh` renders the 4K video into `video/` (needs an NVIDIA card).
- `bash milestone.sh NAME` keeps a copy of the result.

## How it gets small

1. `exe/shrink.py` shortens the picture code: names, spaces, numbers. The calculation stays the same.
   `exe/names.txt` holds the naming that packs best, found by trying thousands (`search.exe names`).
2. `exe/pack.c` packs that text and the notes of the song, and `exe/unpack.h` unpacks them at the start. Only text and notes are packed. The program
   itself stays ordinary machine code, so virus scanners have no reason to complain.

The stills, close-ups and the video also need ffmpeg. The older design tools in the main folder need NumPy, Pillow, moderngl
and matplotlib; `compare.py` and `make_breakdown.py` also need a built isoform next to this folder, or its place in `ISOFORM`.

## Improving it

**Space.** The limit is 16,384 bytes and the file is exactly that long, but it grows in steps of 512 bytes. How much is really
left: `llvm-objdump -h exe/drive.exe`, the `.text` size against the next multiple of hex 200. New picture code packs to about a third.
If it gets tight, search for better packing names after a change:
`python exe/shrink.py template`, then `search.exe names SECONDS NOTES SEED OUT` in `exe/`.

**Speed.** The scene is drawn at a lower resolution that adapts itself (`steer()` in `core.h`), aiming at 12.5 ms a picture.
`SCALE=.6` holds it still for tests. Take test pictures one after the other: several at once slow each other down and look coarse.

**Time.** A lap is 16 s, 990 m and 6 bars of music; the scene repeats after 32 s, the music after 128 s. Logo 0 to 8 s, title 10 to 16 s,
only after the start. `INTRO=1` shows them in the film mode of `autobahn.exe`.

**Where things are**

- Car shape: `tunnel.frag`. Driver: the group "Driver" in `isoform/drive.isoform`, only plain ellipsoids, capsules and mirrors.
- Camera, light, tunnel, wheels, title, logo: `exe/realtime.glsl`. The logo's corners come from `exe/logo.py`.
- Team name and number plate: written with the Windows font Cambria by `write_name()` in `exe/core.h`, one below the other in one picture.

**Traps**

- A GLSL function used for the first time must be added to `KEEP` in `exe/shrink.py`, or it gets renamed.
- NVIDIA's compiler rejects whole numbers in `smoothstep`, `mix` and `clamp`; write `1.`, not `1`.
- Do not use a program packer: only text and notes are packed, which keeps Windows Defender quiet. Scan after each change.

**Still open**

- Never run on AMD or Intel graphics, or on another computer.
- Up close the side window's reflection is slightly blocky and the car's outline slightly jagged.
