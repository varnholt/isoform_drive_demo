"""The same moment in both programs: python compare.py <time> <width> <passes> <scene.isoform> <out folder>"""
import sys,math,json,subprocess,os,time
t=float(sys.argv[1]);W=int(sys.argv[2]);N=sys.argv[3];scene=sys.argv[4];out=sys.argv[5];H=W*9//16
CZ=t*62;bend=lambda z:math.sin(z*.012)*6;yaw=math.atan(.072*math.cos(CZ*.012))
s=math.floor(t/4);k=t/4%1;mix=lambda a,b:[x+(y-x)*k for x,y in zip(a,b)]
if s<1:a,b,fo=mix((-3.3,.42,-7.),(-2.3,.75,-5.)),[-.35,.85,0],2.3
elif s<2:a,b,fo=mix((-3.4,.62,6.4),(-2.6,.5,5.4)),[-.25,.68,0],2.3
elif s<3:a,b,fo=mix((-3.6,.9,1.),(-3.4,.55,-1.4)),[0,.68,.1],1.5
else:a,b,fo=mix((-1.8,3.6,-9.),(-1.4,1.5,-6.5)),[-.9,.9,6],1.7
a[0]+=.012*math.sin(t*31);a[1]+=.012*math.sin(t*37)
for v in(a,b):v[0]+=bend(CZ+v[2])-bend(CZ)
def iso(v):  # the demo's car faces down the road, isoform's stands straight
    x=v[0]*math.cos(yaw)-v[2]*math.sin(yaw);z=v[0]*math.sin(yaw)+v[2]*math.cos(yaw);return[-x*1000,-z*1000,v[1]*1000]
d=json.load(open(scene))
fd=math.dist((0,.7,0),a)-1.2
f=[y-x for x,y in zip(a,b)];L=math.hypot(*f);f=[x/L for x in f]
u=(.03*math.sin(t),1,0)
# roll: angle between the leaning up direction and the vertical, seen along the view
side=lambda up:(up[1]*f[2]-up[2]*f[1],up[2]*f[0]-up[0]*f[2],up[0]*f[1]-up[1]*f[0])
A=side(u);B=side((0,1,0));dot=lambda p,q:sum(x*y for x,y in zip(p,q))
cr=(B[1]*A[2]-B[2]*A[1],B[2]*A[0]-B[0]*A[2],B[0]*A[1]-B[1]*A[0]);roll=math.degrees(math.atan2(dot(cr,f),dot(A,B)))
os.makedirs(out,exist_ok=True);sc=out+'/iso.isoform';json.dump(d,open(sc,'w'))
cam=','.join('%.4f'%x for x in iso(a)+iso(b)+[2*math.degrees(math.atan(16/9/fo)),-roll])
fr=-f[2];flares=[]
for i in(-1,1):
    q,c,w=((i*.71,.74,1.98),'.8,.9,1.1',fr*.22) if fr>0 else ((i*.75,.825,-2.25),'1,.08,.03',-fr*.06)
    q=(q[0]+bend(CZ+q[2])-bend(CZ),)+q[1:]
    flares+=['--flare',','.join('%.4f'%x for x in iso(q))+','+c+',%.5f'%w]
extra=['--lens','12,%.2f'%(fd*1000),'--shutter',str(1/65),'--time',str(t)]+flares
env=dict(os.environ,SHIM_MCCOMPAT='0x800000001',EXPOSURE='2.2')
HERE=os.path.dirname(os.path.abspath(__file__))
t0=time.time()
p=subprocess.run([os.environ.get('ISOFORM','../isoform')+'/build/src/cli/isoform_cli.exe'  # ISOFORM: folder of the isoform sources, built
   ,'render',sc,'--out',out,'--views','side','--size',str(W),'--path-trace',N,'--exposure','2.588','--vignette','.25','--haze',os.environ.get('HAZE','.045,.043,.038,.012'),'--camera='+cam if 0 else '--camera',cam]+extra+sys.argv[6:],env=env,capture_output=True,text=True)
print(p.stdout[-900:],p.stderr[-300:],'isoform %.0fs'%(time.time()-t0))
subprocess.run([sys.executable,HERE+'/render.py',HERE+'/tunnel.frag',out+'/demo.png',str(W),str(H),N,str(t)],env=env)
from PIL import Image
import numpy as np
A=Image.open(out+'/iso_side.png').convert('RGB');B=Image.open(out+'/demo.png').convert('RGB')
o=Image.new('RGB',(W,2*H+4));o.paste(A,(0,0));o.paste(B,(0,H+4));o.save(out+'/both.png')
x,y=np.asarray(A,float),np.asarray(B,float);print('mean colour isoform',x.mean((0,1)).round(1),'demo',y.mean((0,1)).round(1),'mean difference %.1f of 255'%abs(x-y).mean())
