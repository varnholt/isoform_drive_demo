"""Turns the group "Driver" of ../isoform/drive.isoform into shader text. Knows ellipsoids that are not turned,
capsules, and mirroring left to right. Units: isoform has millimetres with z up, the shader metres with y up."""

import json, math, pathlib


def find(objects, name):
    for o in objects:
        r = o if o["name"] == name else find(o.get("children", []), name)
        if r:
            return r


def num(x):
    s = ("%.3f" % x).rstrip("0")
    s = s.replace("0.", ".", 1) if s.startswith(("0.", "-0.")) else s
    return {"-.": "0.", ".": "0."}.get(s, s)


vec = lambda p: "vec3(%s)" % ",".join(map(num, p))
shader = lambda p: (p[0] / 1000, p[2] / 1000, -p[1] / 1000)


def driver():
    g = find(
        json.loads((pathlib.Path(__file__).parent.parent / "isoform/drive.isoform").read_text())["objects"], "Driver"
    )
    out = []

    def add(o, at):
        t = o["transform"]
        pos = [a + b for a, b in zip(at, t["position"])]
        assert t["scale"] == [1, 1, 1], o["name"] + " is scaled: change its size instead"
        if not o["visible"]:
            return
        if o["kind"] == "group":
            assert t["rotation_degrees"] == [0, 0, 0], o["name"] + ": turned groups are not supported"
            for c in o["children"]:
                add(c, pos)
            return
        rough = o["material"][0]["look"]["values"]["roughness"]
        m = 13 if rough < 0.1 else 4 if rough < 0.4 else 17  # glossy, satin, cloth
        v = o["shape"]["values"]
        kind = o["shape"]["type"]
        pos[0] = abs(pos[0])  # the driver is the same on both sides
        if kind == "ellipsoid":
            assert t["rotation_degrees"] == [0, 0, 0], o["name"] + ": turned ellipsoids are not supported"
            r = v["radii"]
            out.append("U(b,egg(v-%s,%s),%d);" % (vec(shader(pos)), vec((r[0] / 1000, r[2] / 1000, r[1] / 1000)), m))
        elif kind == "capsule":
            x, y, z = map(math.radians, t["rotation_degrees"])
            sx, cx, sy, cy, sz, cz = (f(a) for a in (x, y, z) for f in (math.sin, math.cos))
            u = (cz * sy * cx + sz * sx, sz * sy * cx - cz * sx, cy * cx)  # where the capsule's own z axis points
            if o["transform"]["position"][0] < 0:
                u = (-u[0], u[1], u[2])
            r = v["radius"]
            a = [p + r * q for p, q in zip(pos, u)]
            b = [q * (v["height"] - 2 * r) for q in u]
            out.append("U(b,limb(v-%s,%s)-%s,%d);" % (vec(shader(a)), vec(shader(b)), num(r / 1000), m))
        else:
            raise SystemExit(o["name"] + ": the build does not know the shape " + kind)

    x = g["transform"]["position"][0] / 1000
    for c in g["children"]:
        add(c, [0, g["transform"]["position"][1], g["transform"]["position"][2]])
    return "v=vec3(abs(sx+%s),y,z);\n" % num(x) + "\n".join("    " + l for l in out)


if __name__ == "__main__":
    print(driver())
