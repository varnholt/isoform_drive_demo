"""Builds demo.frag, and tunnel.min, its short form, from the car shape in ../tunnel.frag plus the real-time renderer in realtime.glsl."""
import pathlib
from shrink import shrink
from driver import driver
h=pathlib.Path(__file__).parent
s=(h.parent/'tunnel.frag').read_text()
shape=s[s.index('int M;'):s.index('float map(vec3 p){')]
shape=shape.replace('bend(float z){return sin(z*.012)*6.;}','bend(float z){return sin((z+CZ)*.01269331)*6.;}') # 4 waves per 1980 m, so the tunnel repeats exactly
shape=shape.replace('CZ*.17','CZ*SPIN')
shape=shape.replace('//DRIVER, from isoform/drive.isoform',driver())
t=(h/'realtime.glsl').read_text().replace('//SHAPE',shape)
import re
t=t.replace('abs(w.x-.0)','abs(w.x)').replace('smoothstep(.0,','smoothstep(0.,').replace('.006,.0,','.006,0.,')
t=re.sub(r'#define CURVE.*\n','',t);t=re.sub(r'CURVE\((\w+),z\)',r'curve(\1[I-1],\1[I],\1[I+1],\1[I+2],f)',t)   # written out: packs just as well and allows better names
(h/'demo.frag').write_text(t)
(h/'tunnel.min').write_text(shrink(t)[0],newline='\n')
