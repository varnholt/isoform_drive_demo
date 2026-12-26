"""Renders the 16 s preview clip: python clip.py out.mp4 width height fps samples"""
import moderngl, numpy as np, subprocess, sys, pathlib
out=sys.argv[1];W,H,FPS,SPP=map(int,sys.argv[2:6])
c=moderngl.create_standalone_context(require=430)
vs="#version 430\nvoid main(){gl_Position=vec4(ivec2(gl_VertexID<<1&2,gl_VertexID&2)*2-1,0,1);}"
fs="""#version 430
uniform sampler2D s;uniform vec4 P;out vec4 O;void main(){vec2 u=gl_FragCoord.xy/P.yz*2.-1.;
vec3 a=texelFetch(s,ivec2(gl_FragCoord.xy),0).xyz/P.x*2.2*(1.-.25*dot(u,u));
O=vec4(pow(clamp(a*(2.51*a+.03)/(a*(2.43*a+.59)+.14),0.,1.),vec3(1./2.2)),1);}"""
p=c.program(vertex_shader=vs,fragment_shader=(pathlib.Path(__file__).parent/"tunnel.frag").read_text())
g=c.program(vertex_shader=vs,fragment_shader=fs)
v,w=c.vertex_array(p,[]),c.vertex_array(g,[])
tx=c.texture((W,H),4,dtype="f4");fb=c.framebuffer([tx]);o=c.framebuffer([c.texture((W,H),4)])
ff=subprocess.Popen(["ffmpeg","-y","-loglevel","error","-f","rawvideo","-pix_fmt","rgb24","-s",f"{W}x{H}","-r",str(FPS),"-i","-","-vf","vflip,hqdn3d=3:2:2:2","-c:v","libx264","-crf","17","-pix_fmt","yuv420p","-movflags","+faststart",out],stdin=subprocess.PIPE)
c.blend_func=moderngl.ONE,moderngl.ONE
for n in range(16*FPS):
    fb.use();fb.clear();c.enable(moderngl.BLEND)
    for i in range(SPP):
        p["P"]=(n/FPS,W,H,i);v.render(moderngl.TRIANGLES,3)
        if i%8==7:c.finish()
    o.use();c.disable(moderngl.BLEND);tx.use();g["P"]=(SPP,W,H,0);w.render(moderngl.TRIANGLES,3)
    ff.stdin.write(o.read(components=3))
ff.stdin.close();sys.exit(ff.wait())
