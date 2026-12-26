"""Writes the car of tunnel.frag as an isoform shape: python make_isoform_car.py <isoform>/library/primitives/sports_car.glsl"""
import re,sys,pathlib
s=(pathlib.Path(__file__).parent/"tunnel.frag").read_text()
tables=s[s.index("const float ROOF"):s.index("#define CURVE")]
car=s[s.index("float car(vec3 p){"):s.index("float map(vec3 p){")]
part={2:0,3:1,4:1,19:2,5:3,10:4,21:14,15:5,7:6,14:13,8:7,13:8,16:9,17:10,20:15,18:11,12:12}
car=car.replace("U(d,b*.65,m);","carAdd(b*.65,m);").replace("M=x<.80&&abs(z)<1.35?17:2;","inner=x<.80&&abs(z)<1.35?17:2;").replace("if(g<b)b=g,M=3;","if(g<b)b=g,inner=3;")
i=car.index("  if(hollow){\n    // roof shell");j=car.index("  }else\n  carBody") if "  }else\n  carBody" in car else car.index("  }else")
inside=car[i:j];rest=car[j:].split("\n",1)[1].split("\n",1)[1]   # drop '}else' and the solid body's draw call
inside=inside.replace("  if(hollow){\n","").replace("U(b,","U(")
inside=re.sub(r"U\((?!d,)",r"U(",inside)
# the shell takes the colour of the outside unless it faces the cabin
inside=inside.replace("    vec3 v=vec3(x-.37,y,z);","    carAdd(b*.65,inner==2?m:inner);\n    U(max(max(abs(skin+.022)-.020,gl),.78-y),19);\n    vec3 v=vec3(x-.37,y,z);")
inside=re.sub(r"\n    d=min\(d,b\*\.65\);","",inside)
inside=inside.replace("    inner=x<","    int inner=x<")
lines=inside.split("\n")
k=next(n for n,l in enumerate(lines) if "b=max(" in l and "y-top" in l)
lines[k]="    int inner=-e>b?17:2;b=max(b,-e);";del lines[k+1]
inside="\n".join(lines)
rest=rest.replace("U(d,","U(").replace("  return d;\n","")
head=car[:i].replace("float b=-smx(-e,-c,.018);","float b=e;").replace("hollow&&c>=e","c>=e").replace("if(c<e||hollow)","").replace("  U(d,b*.65,m);\n","")
car=head+"  {\n"+inside+"  }\n"+rest
car=car.replace("float car(vec3 p){","void carEvaluate(vec3 p, float turn)\n{\n   car_distance=1e3;car_part=0;").replace("CZ*.17","turn")
car=re.sub(r"CURVE\((\w+),z\)",lambda m:"carCurve(vec4(%s),f)"%",".join(f"CAR_{m[1]}[I{o}]" for o in("-1","","+1","+2")),car)
tables=re.sub(r"const float (\w+)",r"const float CAR_\1",tables)
# isoform has its own names for some helpers, and no short global ones
for a,b in(("smx","carMax"),("bx","carBox"),("rhomb","carDiamond"),("tailLight","carTailLight"),("gap","carGap")):car=re.sub(rf"\b{a}\(",b+"(",car)
draw=lambda m:"U("
def add(t):
    out="";k=0
    while True:
        n=t.find("U(",k)
        if n<0:return out+t[k:]
        if n and (t[n-1].isalnum() or t[n-1]=="_"):out+=t[k:n+2];k=n+2;continue
        out+=t[k:n]+"carAdd(";k=n+2
car=add(car)
names="Paint|Black trim|Windows|Rims|Metal|Tyres|Rear lights|Headlights|Lamp glass|Calipers|Interior|Seats|Number plate"
group="int carGroup(int m)\n{\n"+"".join(f"   if (m == {k}) return {v};\n" for k,v in part.items() if v)+"   return 0;\n}\n"
out=f'''// @node sports_car
// @name Sports Car
// @category Showcase
// @order 1100
// @param spin float angle 0 label="Wheel turn"
// A sports car at real size (4.8 m long), standing on the XY plane with its nose towards -Y. The Part mask gives each
// part its own material: 1 paint, 2 black trim, 3 windows, 4 rims, 5 metal, 6 tyres, 7 rear lights, 8 headlights, 9 lamp
// glass, 10 calipers, 11 interior, 12 seats, 13 number plate, 14 reflectors, 15 brake discs, 16 screen.
{tables.strip()}
float car_distance;
int car_part;

float carMax(float a,float b,float k){{float h=max(k-abs(a-b),0.)/k;return max(a,b)+h*h*k*.25;}}
float carBox(vec3 p,vec3 b){{p=abs(p)-b;return length(max(p,0.))+min(max(p.x,max(p.y,p.z)),0.);}}
float carCurve(vec4 h,float f){{return h.y+.5*f*(h.z-h.x+f*(2.*h.x-5.*h.y+4.*h.z-h.w+f*(3.*(h.y-h.z)+h.w-h.x)));}}
float carDiamond(vec2 p,vec2 r){{p=pow(abs(p)/r,vec2(1.2));return p.x+p.y-1.;}}
float carTailLight(vec2 p){{return min(carDiamond(p-vec2(.755,.825),vec2(.200,.060)),carDiamond(p-vec2(.40,.83),vec2(.16,.050)));}}
float carGap(float d){{return smoothstep(.009,.002,abs(d));}}
{group}void carAdd(float d,int m){{if(d<car_distance){{car_distance=d;car_part=carGroup(m);}}}}

{car.strip()}

float sdf(vec3 p)
{{
   // metres, Y up and the nose towards +Z, as the car is built
   vec3 q=vec3(-p.x,p.z,-p.y)*.001;
   float box=carBox(q-vec3(0,.66,0),vec3(1.12,.70,2.5));
   if(box>.4)return box*1000.;
   carEvaluate(q,spin);
   surface_part=float(car_part+1);
   return car_distance*1000.;
}}
'''
pathlib.Path(sys.argv[1]).write_text(out,newline="\n")
