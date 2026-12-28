# Drive

**A size demo based on [isoform](https://github.com/varnholt/isoform), made to show what it can do.** By Midnight Machine.

A fast orange car in an autobahn tunnel, in real time, with a synth soundtrack, in a single Windows program of
15,872 bytes. Runs forever.

isoform is a modelling tool that describes shapes by formulas instead of triangles, and that is why so much fits into
so little: the car, the tunnel and the driver are a few kilobytes of formulas. The scenes are in [isoform/](isoform), so
you can open the car, take it apart and look at every piece. The build reads the driver straight from there; the car
is the same formula in both, and the demo adds its own fast renderer, the camera, the opening and the music.

**Just want to see it?** Download
[drive.exe](https://github.com/varnholt/isoform_drive_demo/releases/latest/download/drive.exe) and start it. Esc fades it out.
Earlier steps are in [milestones](milestones). It needs
Windows and a fairly strong graphics card with OpenGL 4.3. The screen stays black for a moment while it warms up.

## Build it

You need Windows with

- [Git for Windows](https://gitforwindows.org), whose Git Bash runs the scripts
- [LLVM](https://llvm.org) 18.1.8 (`clang` and `lld`; another version may come out larger), plus the Windows SDK and the C++ build tools of Visual Studio
- Python 3: `pip install -r requirements.txt`
- for pictures and videos also [ffmpeg](https://ffmpeg.org), and [PowerShell 7](https://aka.ms/powershell) for the live test

Sointu and NASM are included. Then, in Git Bash:

```
bash build.sh          # makes build/drive.exe and build/drive_test.exe
bash tests/check.sh    # size, speed, loop, a real run, virus scan
```

GitHub builds it too, with every push: open [Actions](https://github.com/varnholt/isoform_drive_demo/actions), pick a run, and download
`drive` at the bottom. A tag such as `v1.2` also makes a release. The machines there have no graphics card, so they only
check that it builds and fits into 16 KB; run `tests/check.sh` yourself.

`drive.exe` is the demo. `drive_test.exe` is the same with a window (`drive_test.exe window`), a film mode and
measurements; its options are at the top of `src/drive_test.c`.

## Where things are

| Folder | What it holds |
| --- | --- |
| `src/` | the program. `car.glsl` is the car, `realtime.glsl` everything else you see, the C files open the window, run the passes and play the music |
| `music/` | `song.py`, the song and its instruments |
| `isoform/` | the scenes for the modelling tool isoform; the build takes the driver from there |
| `tools/` | what the build uses to make it small, plus `milestone.sh` and `youtube.sh` |
| `tests/` | checks and measurements |
| `design/` | the slow, exact path tracer the look was designed with |
| `milestones/` | a finished program for every step, with its sources |
| `third_party/` | [Sointu](https://github.com/vsariola/sointu) 0.6.0, which turns the song into code, and [NASM](https://www.nasm.us) 2.16.03, with their licences |
| `.github/` | the automatic build |
| `build/`, `video/` | made by the scripts, not in git |

## Read on

- [How it works](docs/how-it-works.md): the passes, the timeline, the music, how it gets so small
- [Improving it](docs/improving.md): recipes, finding space, traps, what is still open

## Licence

[MIT](LICENSE). Sointu and NASM in `third_party/` have their own licences, next to them.
