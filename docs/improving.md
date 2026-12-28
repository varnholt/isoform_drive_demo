# Improving it

## A safe way to work

1. `bash build.sh`, and keep a copy: `cp build/drive_test.exe build/before.exe`
2. Change something, build again.
3. Look: `bash tests/still.sh 5 build/shots/x.png` (add `INTRO=1` in front for logo and title), `bash tests/closeups.sh NAME`,
   or `build/drive_test.exe window`.
4. Meant to change nothing you can see? `bash tests/same_pictures.sh build/before.exe` compares pixel by pixel.
5. `bash tests/check.sh`, then `bash tools/milestone.sh NAME` keeps the result, and commit.

## Where to change what

| To change | Look at |
| --- | --- |
| the car's shape | `car()` in `src/car.glsl` |
| colours and gloss | `shade()` in `src/realtime.glsl` |
| the camera | the table of stations in `src/realtime.glsl` |
| tunnel, road, signs | `map()` in `src/realtime.glsl` |
| logo, title and their timing | the end of `src/realtime.glsl` |
| team name, number plate | `drawLettering()` in `src/engine.h` |
| the driver | the group "Driver" in `isoform/drive.isoform`, opened in isoform |
| the song | `music/song.py`; `python music/check.py FILE.wav` measures a recording |

## Finding space

The limit is 16,384 bytes. The file has 15,872, which also fits where 16 KB means 16,000. It grows in steps of 512, so
the next step would be too much there. What is left until then:
`llvm-objdump -h build/drive.exe`, the size of `.text` against the next multiple of hex 200. Now: hex 382c of 3a00,
468 bytes. New picture code packs to about a third of its short form.

If it gets tight, look for names and settings that pack better, a few minutes each:

```
python tools/shrink.py template
cd build
./search.exe names 300 songdata.bin 1 names_1.txt     # several at once with different last numbers
cd .. && python tools/shrink.py names build/names_1.txt && bash build.sh

cd build && ./search.exe demo.min search 300 songdata.bin 1 > settings.txt   # then copy to src/packer_settings.h
```

Both start from what is there. `search.exe` counts a little differently from `pack.exe`; only the build's number counts.

## Traps

- A GLSL function used for the first time must be added to `KEEP` in `tools/shrink.py`, or it gets renamed.
- NVIDIA's compiler rejects whole numbers in `smoothstep`, `mix` and `clamp`: write `1.`, not `1`.
- Take test pictures one after the other. Several at once slow each other down, and the program answers with coarser
  ones. `SCALE=.6` holds the resolution still.
- The driver may only use ellipsoids, capsules and mirroring; the build says so if it meets something else.
- The second line of the lettering texture is the number plate. The opening cuts it off just below the team name.
- The textures keep fixed places, 0 to 6, listed in `src/engine.h`. Place 6 must stay the last one made.
- No program packers, see [how it works](how-it-works.md). `tests/check.sh` ends with a virus scan.

## Still open

- Never run on AMD or Intel graphics, or on another computer.
- Some competitions want a demo to end by itself, or have rules about how it was made. Read
  the rules before handing it in.
- Without Cambria installed, Windows picks another font for the name and the plate.
- Close up, the outline is still slightly jagged where the car moves fast through the picture.
