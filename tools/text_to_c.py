"""Writes a text file as a C string: python tools/text_to_c.py TEXT OUT.h"""

import pathlib
import sys

text = pathlib.Path(sys.argv[1]).read_text()
lines = [text[i : i + 100] for i in range(0, len(text), 100)]
quoted = "\n".join('"' + l.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"' for l in lines)
pathlib.Path(sys.argv[2]).write_text("static const char pictureCode[] =\n" + quoted + ";\n")
