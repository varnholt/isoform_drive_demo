"""Takes the notes and settings out of Sointu's song.asm: they go into songdata.bin, to be packed, and
song_small.asm only leaves room for them. Also puts all code into one piece, which saves padding."""

import re, pathlib, subprocess

root = pathlib.Path(__file__).parent.parent
m = root / "build"
s = (m / "song.asm").read_text()
parts = re.split(r"(?m)^(?=section )", s)
data = ""
keep = []
for p in parts:
    n = re.match(r"section \.(\S+)", p)
    n = n and n[1]
    if n in ("su_patterns", "su_tracks", "su_delay_times", "su_patch_opcodes", "su_patch_operands"):
        data += re.sub(r"^.*\n", "", p, count=1)
    else:
        keep.append(p)
(m / "songdata.asm").write_text(data)
nasm = root / "third_party/nasm/nasm-2.16.03/nasm.exe"
subprocess.run([nasm, "-f", "bin", "songdata.asm", "-o", "songdata.bin"], cwd=m, check=True)
size = (m / "songdata.bin").stat().st_size
room = "section .bss\nglobal _su_data\n_su_data:\n"
at = 0
for label, body in re.findall(r"(?ms)^(su_\w+):\n(.*?)(?=^su_\w+:|\Z)", data):
    n = sum(
        (2 if k == "dw" else 1) * len([x for x in v.split(",") if x.strip()])
        for k, v in re.findall(r"(?m)^\s+(db|dw)\s+([^;\n]*)", body)
    )
    room += label + ": resb %d\n" % n
    at += n
assert at == size, (at, size)
s = "".join(keep)
s = re.sub(r"(?m)^section \.\S+ code align=1", "section .text code align=1", s)
s = re.sub(r"(?m)^section \.\S+ data align=1", "section .rdata rdata align=1", s)
s = s.replace("section .synth_object", "section .bss", 1)
(m / "song_small.asm").write_text(s + "\n" + room)
subprocess.run([nasm, "-f", "win32", "song_small.asm", "-o", "song.obj"], cwd=m, check=True)
