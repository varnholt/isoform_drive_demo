"""Shortens the shader text without changing what it calculates: no comments, spaces or unused functions, short names
and numbers. Names inside a function may repeat those of others. shader_names.txt holds the naming that packs best;
"python shrink.py template" writes build/demo.tpl, from which build/search.exe can look for a better one,
and "python shrink.py names FILE" takes over what it found."""

import collections
import pathlib
import re
import struct
import sys

HERE = pathlib.Path(__file__).parent
BUILD = HERE.parent / "build"
KEEP = set(
    """layout location binding uniform sampler2D in out inout const void bool int uint float vec2 vec3 vec4 ivec2 if else for while return break continue true false
abs acos all any atan clamp cos cross dot exp floor fract length log2 lessThan greaterThan max min mix mod normalize pow reflect round sign sin smoothstep sqrt step
texture texelFetch textureLod textureSize gl_FragCoord main PASS""".split()
)
TYPES = {"void", "bool", "int", "uint", "float", "vec2", "vec3", "vec4", "ivec2", "sampler2D"}
TOKEN = re.compile(
    r"#\w+[^\n]*\n|\d+\.\d*(?:e[-+]?\d+)?|\.\d+(?:e[-+]?\d+)?|\d+e[-+]?\d+|\d+u?|[A-Za-z_]\w*|<<|>>|[-+*/<>=!]=|&&|\|\||\+\+|--|\S"
)
LETTERS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"
PAIRS = [chr(97 + i // 8) + chr(97 + i % 8) for i in range(64)]  # when the letters run out


def number(s):
    if not re.match(r"\.?\d", s) or not re.search(r"[.e]", s):
        return s
    m, e, x = s.partition("e")
    if "." in m:
        a, b = m.split(".")
        a = a.lstrip("0")
        b = b.rstrip("0")
        m = a + "." + b if a or b else "0."
        if e and m.endswith("."):
            m = m[:-1]
    return m + e + x


def tokens(src):
    src = re.sub(r"//[^\n]*|/\*.*?\*/", "", src, flags=re.S)
    src = re.sub(r"(?m)^\s+", "", src)
    for m in re.finditer(
        r"const float (\w+)\s*=\s*([\d.]+)(?:,\s*(\w+)\s*=\s*([\d.]+))?;", src
    ):  # plain constants: write the number instead
        src = src.replace(m[0], "")
        for n, v in ((m[1], m[2]), (m[3], m[4])):
            if n:
                src = re.sub(r"\b%s\b" % n, v, src)
    src = re.sub(r"(?m)^#if PASS == ", "#if PASS==", src)
    ws = TOKEN.findall(src)
    # Whole numbers turn into fractions by themselves, so "1." can be "1": inside vec3(...) and in sums. Not where a
    # function gets the bare number, which confuses some drivers, and not in "1./2.", where both sides would be whole.
    open_ = []
    for i, w in enumerate(ws):
        if w in "([{":
            open_.append(ws[i - 1] if w == "(" else w)
        elif w in ")]}":
            open_.pop()
        elif re.fullmatch(r"\d{1,8}\.0*", w) or w == "0.":
            bare = (
                ws[i - 1] in "(," and ws[i + 1] in ")," or ws[i - 1] == "-" and ws[i - 2] in "(," and ws[i + 1] in "),"
            )
            if ws[i - 1] in "?:" or ws[i + 1] in ":":
                continue
            if "/" in (ws[i - 1], ws[i + 1]) and any(re.match(r"\d", x) for x in (ws[i - 2], ws[i + 2])):
                continue
            if bare and open_ and open_[-1] not in TYPES - {"int", "uint"} | {"float"}:
                continue
            ws[i] = w[:-1].split(".")[0] or "0"
    return ws


isname = lambda w: re.match(r"[A-Za-z_]", w)


def pieces(ws):
    """Cuts the program at its outermost level: (part of which pass or None, function name or None, words)."""
    out = []
    cur = []
    depth = 0
    where = None
    fn = None
    for i, w in enumerate(ws):
        if w[0] == "#":
            assert not cur
            m = re.match(r"#if PASS==(\d)", w)
            where = int(m[1]) if m else None
            out.append((where, "#", [w]))
            continue
        if depth == 0 and w == "(" and len(cur) == 2 and cur[0] in TYPES:
            fn = cur[1]
        cur.append(w)
        depth += (w in "{(") - (w in "})")
        if depth == 0 and (w == ";" or w == "}" and fn and (cur[-1] == "}")):
            out.append((where, fn, cur))
            cur = []
            fn = None
    assert not cur
    return out


def names_in(ws):
    return [w for i, w in enumerate(ws) if isname(w) and w not in KEEP and not (i and ws[i - 1] == ".")]


def declared(ws):  # outermost variables of one statement
    d = 0
    out = []
    for i, w in enumerate(ws):
        d += (w in "([{") - (w in ")]}")
        if (
            d == 0
            and isname(w)
            and w not in KEEP
            and ws[i - 1]
            in TYPES
            | {
                ",",
            }
        ):
            out.append(w)
    return out


def analyse(src):
    ps = pieces(tokens(src))
    while 1:  # drop functions nobody calls
        used = collections.Counter(n for _, f, ws in ps for n in names_in(ws))
        bad = [p for p in ps if p[1] and p[1] not in "#main" and used[p[1]] == 1]
        if not bad:
            break
        ps = [p for p in ps if p not in bad]
    slots = {}
    order = []  # (scope, name) -> number

    def slot(k):
        if k not in slots:
            slots[k] = len(order)
            order.append(k)
        return slots[k]

    glob = {}
    for where, f, ws in ps:
        if f != "#":
            for n in [f] if f and f != "main" else [] if f else declared(ws):
                glob[n] = (where, n)
    # two outermost names clash when some pass sees both; a function's own names clash with each other and with the outer ones it uses
    clash = collections.defaultdict(set)
    out = []
    for k in glob.values():
        slot(k)
    ks = list(glob.values())
    for a in ks:
        for b in ks:
            if a != b and (a[0] is None or b[0] is None or a[0] == b[0]):
                clash[slot(a)].add(slot(b))
    for num, (where, f, ws) in enumerate(ps):
        if f == "#":
            out.append((ws[0], None))
            continue
        me = set()
        for i, w in enumerate(ws):
            if isname(w) and w not in KEEP and not (i and ws[i - 1] == "."):
                assert w in glob or f, (w, ws[:9])
                k = slot(glob.get(w) or (f + ("" if where is None else str(where)), w))
                me.add(k)
                out.append((w, k))
            else:
                out.append((number(w), None))
        for a in me:
            clash[a] |= me - {a}
    return out, order, clash


def text(out, name):
    s = ""
    word = lambda c: c.isalnum() or c in "_.\0"
    dot = False
    for w, k in out:
        if w[0] == "#":
            if s and s[-1] != "\n":
                s += "\n"
            s += w
            dot = False
            continue
        t = w if k is None else name(k)
        if s:
            p = s[-1]
            if word(p) and word(t[0]) and w != "." and not dot or p in "+-" and t[0] == p:
                s += " "
        s += t
        dot = w == "."
    return s.strip() + "\n"


def legal(out, order, clash, given):
    """The wanted names where possible, and free ones for the rest."""
    use = collections.Counter(k for _, k in out if k is not None)
    got = {}
    for k in sorted(range(len(order)), key=lambda k: -use[k]):
        no = {got.get(j) for j in clash[k]}
        w = given.get(order[k])
        cand = [w] if w else []
        cand += [order[k][1]] if len(order[k][1]) == 1 else []
        cand += list(LETTERS) + PAIRS
        got[k] = next(c for c in cand if c not in no)
    return got


def load():
    f = HERE / "shader_names.txt"
    r = {}
    if f.exists():
        for l in f.read_text().split("\n"):
            if l:
                s, n, t = l.split()
                r[(None if s == "-" else int(s) if s.isdigit() else s, n)] = t
    return r


def shorten(src):
    out, order, clash = analyse(src)
    g = legal(out, order, clash, load())
    return text(out, g.get), out, order, clash, g


def shrink(src):
    return shorten(src)[0]


if __name__ == "__main__":
    t, out, order, clash, g = shorten((BUILD / "demo.frag").read_text(encoding="utf8"))
    if sys.argv[1] == "template":  # each name place is a zero character followed by its number
        n = len(order)
        code = lambda t: ord(t) if len(t) == 1 else 128 + PAIRS.index(t)
        body = text(out, lambda k: "\0" + chr(0xE000 + k)).encode("utf-16le")
        with open(BUILD / "demo.tpl", "wb") as f:
            f.write(
                struct.pack("<ii", n, len(body) // 2)
                + bytes(code(g[k]) for k in range(n))
                + bytes(j in clash[k] for k in range(n) for j in range(n))
                + body
            )
        print(n, "names")
    else:  # "python shrink.py names LETTERS": keep what the search found
        s = [chr(c) if c < 128 else PAIRS[c - 128] for c in map(int, open(sys.argv[2]).read().split())]
        assert len(s) == len(order)
        (HERE / "shader_names.txt").write_text(
            "".join("%s %s %s\n" % ("-" if a is None else a, b, c) for (a, b), c in zip(order, s)), newline="\n"
        )
