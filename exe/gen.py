"""Builds demo.frag from the car shape in ../tunnel.frag plus the real-time renderer in realtime.glsl."""
import pathlib
from shrink import shrink
h=pathlib.Path(__file__).parent
s=(h.parent/'tunnel.frag').read_text()
shape=s[s.index('int M;'):s.index('float map(vec3 p){')]
shape=shape.replace('bend(float z){return sin(z*.012)*6.;}','bend(float z){return sin((z+CZ)*.01269331)*6.;}') # 4 waves per 1980 m, so the tunnel repeats exactly
shape=shape.replace('CZ*.17','CZ*.170085')
t=(h/'realtime.glsl').read_text().replace('//SHAPE',shape)
(h/'demo.frag').write_text(t)
quote=lambda t:'\n'.join('"'+l.replace('\\','\\\\').replace('"','\\"')+'\\n"' for l in t.split('\n'))
(h/'shader.h').write_text('static const char SRC[]=\n'+quote(shrink(t)[0])+';\n')
