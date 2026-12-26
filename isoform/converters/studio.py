"""Shows the car alone in a bright studio next to reference photos: python studio.py out_%d.png [samples] [w h]
Makes the studio shader from tunnel.frag, so there is only one car to maintain."""
import re,subprocess,sys,pathlib
closeup="--front" in sys.argv or "--door" in sys.argv or "--wheel" in sys.argv or "--rear" in sys.argv
here=pathlib.Path(__file__).parent;s=(here/"tunnel.frag").read_text()
i=s.index("float map(vec3 p){");j=s.index("float R(){")
s=s[:i]+"""float map(vec3 p){M=0;float d=p.y,e=bx(p-vec3(0,.65,CZ),vec3(1.2,.75,2.7));
  if(e<.3){int m=M;e=car(p-vec3(0,0,CZ));if(e<d)d=e;else M=m;}else d=min(d,e);return d;}
vec3 sky(vec3 r){float k=smoothstep(.0,.25,r.y);
  return mix(vec3(.62,.64,.68),vec3(.30,.31,.34),k)+3.2*smoothstep(.62,.72,r.y)*smoothstep(.55,.45,abs(r.x))+1.5*smoothstep(.10,.0,abs(r.y-.33))*step(.5,abs(r.x));}
"""+s[j:]
s=s.replace("if(t>=190.)break;","if(t>=190.){col+=th*sky(r);break;}").replace("exp(-t*.012)","1.")
k=s.index("      // one random lamp");l=s.index("      r=normalize(n+s*.999)");s=s[:k]+s[l:]
s=s.replace("if(m==0)a*=.22;","if(m==0)a=vec3(.30),ro=.25;")
k=s.index("  if(P.z>P.y)  a=");l=s.index("  a+=.012*")
s=s[:k]+"""  c=vec3(0,0,CZ);
  if(t<1.)a=vec3(-9.5,1.15,-.05),b=vec3(0,.66,-.05),fo=5.6;          // side
  else if(t<2.)a=vec3(0,1.0,-9.5),b=vec3(0,.68,0),fo=6.9;            // rear
  else if(t<3.)a=vec3(-3.9,1.15,6.6),b=vec3(0,.6,.05),fo=4.6;       // front three-quarter
  else a=vec3(-2.7,1.65,-5.4),b=vec3(0,.62,-.6),fo=3.9;              // rear three-quarter
"""+s[l:]
s=s.replace("CZ=t*62.;","CZ=0.;").replace("bend(float z){return sin(z*.012)*6.;}","bend(float z){return 0.;}")
s=s.replace("ra=sqrt(R())*.012","ra=0.")
s=s.replace("CX=1.95","CX=0.")
s=re.sub(r"  float fr=dot\(cw.*?(?=  O=vec4)","",s,flags=re.S)
if "--front" in sys.argv:  # close-up of the nose, seen like the record-lap photo
    sys.argv.remove("--front");s=s.replace("  a+=.012*","  a=vec3(-3.6,1.0,5.2);b=vec3(-.35,.48,1.85);fo=4.6;\n  a+=.012*")
if "--rear" in sys.argv:  # close-up of the tail
    sys.argv.remove("--rear");s=s.replace("  a+=.012*","  a=vec3(-2.9,1.35,-6.);b=vec3(-.02,.66,-1.5);fo=4.3;\n  a+=.012*")
if "--wheel" in sys.argv:  # close-up of the front wheel
    sys.argv.remove("--wheel");s=s.replace("  a+=.012*","  a=vec3(-3.6,.62,3.0);b=vec3(-.93,.40,1.36);fo=6.2;\n  a+=.012*")
if "--door" in sys.argv:  # close-up of the door
    sys.argv.remove("--door");s=s.replace("  a+=.012*","  a=vec3(-7.,1.05,.6);b=vec3(0,.62,.05);fo=5.6;\n  a+=.012*")
(here/"studio.frag").write_text(s)
a=sys.argv;spp=a[2] if len(a)>2 else "120";w,h=(a[3:5] if len(a)>4 else ("960","540"))
subprocess.run([sys.executable,str(here/"render.py"),str(here/"studio.frag"),a[1],w,h,spp,".5" if closeup else ".5,1.5,2.5,3.5"])
