# tunnel_4k

A fast orange car in an autobahn tunnel, in real time, with music. The aim is a small-size
demo entry: every step makes the program smaller while the picture stays the same.

Press Esc to leave. Needs Windows and a fairly strong graphics card with OpenGL 4.3.

| Folder | What it holds |
| --- | --- |
| `tunnel.frag` | the car's shape, and the slow path-traced version it was designed in |
| `exe/` | the real-time program: `realtime.glsl` draws the picture, `main.c` opens the window and plays the music |
| `music/` | `song.py` holds the song and its instruments |
| `milestones/` | a finished program for each step, with its sources |

## Building

Needs clang (Windows), Python with PyYAML, and these two unpacked into `tools/`:

- [Sointu](https://github.com/vsariola/sointu) 0.6.0 in `tools/sointu/sointu-Windows/`
- [NASM](https://www.nasm.us) 2.16.03 in `tools/nasm/nasm-2.16.03/`

Then run `bash exe/build.sh`. `bash milestone.sh NAME` keeps a copy of the result.
