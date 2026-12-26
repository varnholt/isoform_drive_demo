
import moderngl,numpy as np,sys,time
from PIL import Image
src=open(sys.argv[1]).read();out=sys.argv[2];W,H,SPP=map(int,sys.argv[3:6]);times=[float(x) for x in sys.argv[6].split(",")]
c=moderngl.create_standalone_context(require=430)
vs="#version 430\nvoid main(){gl_Position=vec4(ivec2(gl_VertexID<<1&2,gl_VertexID&2)*2-1,0,1);}"
t0=time.time();p=c.program(vertex_shader=vs,fragment_shader=src);print("compile %.1fs"%(time.time()-t0),c.info["GL_RENDERER"])
v=c.vertex_array(p,[]);tx=c.texture((W,H),4,dtype="f4");fb=c.framebuffer([tx]);fb.use()
for n,t in enumerate(times):
    fb.clear();c.enable(moderngl.BLEND);c.blend_func=moderngl.ONE,moderngl.ONE
    t0=time.time()
    for i in range(SPP):
        p["P"]=(t,W,H,i);v.render(moderngl.TRIANGLES,3);c.finish()
    dt=time.time()-t0
    a=np.frombuffer(fb.read(components=4,dtype="f4"),"f4").reshape(H,W,4)[::-1,:,:3]/SPP
    print("t=%.2f %.1f ms/sample nan=%d"%(t,dt/SPP*1e3,np.isnan(a).sum()));a=np.nan_to_num(a)*float(__import__("os").environ.get("EXPOSURE","1.9"));y,x=np.mgrid[-1:1:H*1j,-1:1:W*1j];a*=(1-.25*(x*x+y*y))[...,None]
    a=np.clip(a*(2.51*a+.03)/(a*(2.43*a+.59)+.14),0,1)**(1/2.2)
    Image.fromarray((a*255+.5).astype("u1")).save(out%n if "%" in out else out)
