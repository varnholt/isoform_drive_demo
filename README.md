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

Needs clang (Windows) and Python with PyYAML. Two other people's programs are included with
their licences: [Sointu](https://github.com/vsariola/sointu) 0.6.0, which turns the song into code,
and [NASM](https://www.nasm.us) 2.16.03.

- `bash exe/build.sh` makes `exe/drive.exe`, the small program, and `exe/autobahn.exe`, the same with a window mode and tests.
- `bash exe/same.sh OLD.exe NEW.exe` checks that two test versions draw identical pictures.
- `pwsh exe/live.ps1 exe/drive.exe` runs the small program for real and photographs the screen.
- `bash milestone.sh NAME` keeps a copy of the result.

## How it gets small

1. `exe/shrink.py` shortens the picture code: names, spaces, numbers. The calculation stays the same.
   `exe/names.txt` holds the naming that packs best, found by trying thousands (`search.exe names`).
2. `exe/pack.c` packs that text and the notes of the song, and `exe/unpack.h` unpacks them at the start. Only text and notes are packed. The program
   itself stays ordinary machine code, so virus scanners have no reason to complain.
