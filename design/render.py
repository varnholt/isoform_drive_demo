"""Path-traces a picture of design/tunnel.frag, the slow, exact version the look of the demo was designed with.

python design/render.py OUT.png WIDTH HEIGHT PASSES TIME        for example: out.png 960 540 200 5
"""

import pathlib
import sys

import moderngl
import numpy as np
from PIL import Image

ROOT = pathlib.Path(__file__).parent.parent
EXPOSURE = 1.9
FULL_SCREEN = "#version 430\nvoid main(){gl_Position=vec4(ivec2(gl_VertexID<<1&2,gl_VertexID&2)*2-1,0,1);}"


def shader():
    car = (ROOT / "src/car.glsl").read_text(encoding="utf8")
    return (ROOT / "design/tunnel.frag").read_text(encoding="utf8").replace("// CAR", car)


def film_look(light):
    """Darker corners, then the usual curve that keeps highlights from clipping, then screen brightness."""
    height, width, _ = light.shape
    y, x = np.mgrid[-1 : 1 : height * 1j, -1 : 1 : width * 1j]
    light = light * EXPOSURE * (1 - 0.25 * (x * x + y * y))[..., None]
    light = np.clip(light * (2.51 * light + 0.03) / (light * (2.43 * light + 0.59) + 0.14), 0, 1)
    return (light ** (1 / 2.2) * 255 + 0.5).astype("u1")


def main():
    out = sys.argv[1]
    width, height, passes = map(int, sys.argv[2:5])
    time = float(sys.argv[5])
    context = moderngl.create_standalone_context(require=430)
    program = context.program(vertex_shader=FULL_SCREEN, fragment_shader=shader())
    triangle = context.vertex_array(program, [])
    target = context.framebuffer([context.texture((width, height), 4, dtype="f4")])
    target.use()
    target.clear()
    context.enable(moderngl.BLEND)
    context.blend_func = moderngl.ONE, moderngl.ONE
    for i in range(passes):
        program["P"] = (time, width, height, i)
        triangle.render(moderngl.TRIANGLES, 3)
        context.finish()  # one at a time, or Windows thinks the graphics card hangs
    light = np.frombuffer(target.read(components=4, dtype="f4"), "f4").reshape(height, width, 4)[::-1, :, :3] / passes
    Image.fromarray(film_look(np.nan_to_num(light))).save(out)


main()
