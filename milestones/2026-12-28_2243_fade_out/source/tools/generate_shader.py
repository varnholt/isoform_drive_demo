"""Puts the complete picture code together: src/realtime.glsl with the car (src/car.glsl) and the driver (isoform/drive.isoform).

Writes build/demo.frag, which is readable, and build/demo.min, the short form that goes into the program.
"""

import pathlib
import re

from driver import driver
from shrink import shrink

ROOT = pathlib.Path(__file__).parent.parent
BUILD = ROOT / "build"

# The path tracer (design/) shares the car but has an endless tunnel. Here the road must repeat after 1980 m: 4 waves.
LOOPING_BEND = "sin((z + CZ) * .01269331) * 6."


def replace_once(text, old, new):
    assert text.count(old) == 1, f"expected exactly once: {old}"
    return text.replace(old, new)


def replace_all(text, old, new):
    assert old in text, f"not found: {old}"
    return text.replace(old, new)


def car_with_driver():
    car = (ROOT / "src/car.glsl").read_text(encoding="utf8")
    car = replace_once(car, "sin(z * .012) * 6.", LOOPING_BEND)
    car = replace_all(car, "CZ * .17", "CZ * SPIN")
    return replace_once(car, "// DRIVER", driver())


def write_out_curves(code):
    """Replaces the CURVE macro by what it stands for: packs just as well and leaves more freedom for short names."""
    code = re.sub(r"#define CURVE.*\n", "", code)
    return re.sub(r"CURVE\((\w+), z\)", r"curve(\1[I-1],\1[I],\1[I+1],\1[I+2],f)", code)


if __name__ == "__main__":
    renderer = (ROOT / "src/realtime.glsl").read_text(encoding="utf8")
    code = write_out_curves(replace_once(renderer, "// CAR", car_with_driver()))
    BUILD.mkdir(exist_ok=True)
    (BUILD / "demo.frag").write_text(code, encoding="utf8", newline="\n")
    (BUILD / "demo.min").write_text(shrink(code), newline="\n")
