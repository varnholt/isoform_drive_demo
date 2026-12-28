# How it works

## From sources to 16 KB

```
isoform/drive.isoform ─ driver.py ─┐
src/car.glsl ──────────────────────┼─ generate_shader.py ─ shrink.py ─ demo.min ─┐
src/realtime.glsl ─────────────────┘                                             ├─ pack.c ─ packed.h ─┐
music/song.py ─ Sointu ─ extract_song_data.py ─┬─ songdata.bin (notes) ──────────┘                     ├─ clang ─ drive.exe
                                               └─ song.obj (synthesizer) ─ src/drive.c ────────────────┘
```

1. `tools/shrink.py` shortens the picture code: comments, spaces, unused functions, names, numbers. The calculation
   stays the same. `tools/shader_names.txt` holds the short names that pack best, found by trying thousands.
2. `tools/pack.c` packs that text together with the notes. It guesses every bit from the characters before it;
   `src/unpack.h`, shared by both sides, makes the same guesses when unpacking.
3. The program itself is ordinary machine code without the C library. It is deliberately not packed: programs that
   unpack themselves look like viruses to Windows Defender.

## One picture

Four passes, all in `src/realtime.glsl`, each inside its `#if PASS==n`:

| Pass | What it does |
| --- | --- |
| 0 scene | follows a ray for every pixel to car, tunnel and lamps, then its reflection. Drawn coarser than the screen |
| 1 blend | adds the pictures before, which removes grain and jagged edges, and brings it to screen size |
| 2 motion blur | smears along each point's movement; also keeps the blended picture for the next round |
| 3 finish | glow, lens flares, logo, title, film look |

`keepPace()` in `src/engine.h` measures the graphics card and makes pass 0 finer or coarser, aiming at 12.5 ms.

Short names used throughout the picture code: `P` = time, time of the picture before, picture number, scene scale;
`Z` = screen width, height, brightness (for the fade at the end), seconds since the start. `SCENE`, `MOVE`,
`BLEND`, `MOTION`, `PAST` and `LIGHT` are the pictures of earlier passes, `NAME` the lettering. `CZ` is how far the car has come,
`CX` its lane, `M` the material of the nearest part.

All positions are metres relative to the car: x to the side, y up, +z forward.

### Materials

Set by the third argument of `U()`, given their colour in `shade()`:

| | | | |
| --- | --- | --- | --- |
| 0 concrete | 6 ceiling lamp | 12 number plate | 18 orange trim inside |
| 1 road | 7 tail light | 13 glossy black | 19 window glass |
| 2 orange paint | 8 headlight | 14 dark red reflector | 20 screen inside |
| 3 black glass | 9 escape sign | 15 tyre | 21 wheel hub |
| 4 satin black | 10 metal | 16 brake caliper | |
| 5 rim | 11 wall panels | 17 dark cloth | 22 mirror glass |

### Lettering

The team name and the number plate are written by Windows in Cambria, the font of the original logo
(`drawLettering()` in `src/engine.h`), as two lines of one texture. The logo comes from `tools/logo.py`, taken from the
vector shape in the splash screen of the game Deceptus.

## Timeline

One bar of music is 2.667 s. A lap of the camera is 6 bars = 16 s = 990 m. The scene repeats after 32 s, the music
after 64 s; it is rendered twice so that the repeat starts with the echoes still ringing.

| Seconds | Opening, only once |
| --- | --- |
| before 0 | black: the graphics card warms up, the music gets a lead of 4 s |
| 0 to 2.7 | the logo spins in and locks on the second bar |
| 2.7 to 6.7 | the name opens, a glint crosses |
| 6.7 to 8 | the camera flies through the logo to the front view |
| 10 to 16 | DRIVE drives in, waits, drives out |

The camera's stations are a table near the top of `src/realtime.glsl`. The front view at 8 s and the nose at 13.33 s
fall on the first beat of a bar.

## Music

`music/song.py` writes the song for Sointu, which compiles exactly the instruments it needs into a small synthesizer.
The program calculates the music in a second thread while the scene already runs, about four times faster than it plays.
The picture follows the sound gently, so both stay together for as long as it runs.
