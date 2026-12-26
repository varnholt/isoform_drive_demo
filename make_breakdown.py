import sys,json,runpy,os,tempfile
HERE=os.path.dirname(os.path.abspath(__file__));TMP=os.path.join(tempfile.gettempdir(),'drive_tmp.isoform')
ISOFORM=os.environ.get('ISOFORM',HERE+'/../isoform') # folder of the isoform sources
out=sys.argv[1];sys.argv=['x',TMP]
G=runpy.run_path(HERE+'/make_isoform_scene.py');node,basic,glow,car,layers=(G[k] for k in('node','basic','glow','car','layers'))
n=[0]
def tr(pos=(0,0,0),rot=(0,0,0)):return{"position":list(pos),"rotation_degrees":list(rot),"scale":[1,1,1]}
def obj(kind,name,pos,rot,op,mods,**k):
    n[0]+=1;return{"id":n[0],"kind":kind,"name":name,"visible":True,"modifiers":mods,"operation":node(op),"transform":tr(pos,rot),**k}
def grp(name,kids,pos=(0,0,0),rot=(0,0,0),op="union",mods=[]):return obj("group",name,pos,rot,op,mods,children=kids)
def mat(l,space="object"):return[{"amount":1.,"invert_mask":False,"space":space,"look":l}]
def shp(name,type,vals,look,pos=(0,0,0),rot=(0,0,0),op="union",mods=[],space="object"):
    return obj("shape",name,pos,rot,op,mods,shape=node(type,**vals),material=look if isinstance(look,list) else mat(look,space))
def box(name,w,l,h,look,pos,rot=(0,0,0),op="union",f=0,**k):
    v=dict(box_length=float(l),width=float(w),height=float(h))
    if f:v["fillet"]=float(f)
    return shp(name,"chamfer_box" if f else "box",v,look,pos,rot,op,**k)
def cyl(name,r,h,look,pos,rot=(0,0,0),op="union",f=0):
    v=dict(radius=float(r),height=float(h))
    if f:v["fillet"]=float(f)
    return shp(name,"chamfer_cyl" if f else "cylinder",v,look,pos,rot,op)
def tube(name,a,b,h,look,pos,rot=(0,0,0),op="union"):return shp(name,"tube",dict(radius1=float(a),radius2=float(b),height=float(h)),look,pos,rot,op)
def ring(name,a,b,look,pos,rot=(0,0,0),op="union"):return shp(name,"torus",dict(radius1=float(a),radius2=float(b)),look,pos,rot,op)
mir=lambda x=1,y=0:[node("mirror",mirror_x=bool(x),mirror_y=bool(y),mirror_z=False)]
rad=lambda k:[node("radial_symmetry",folds=float(k),rotation=0.)]
P,TRIM,GLASS,RIM,METAL,TYRE,_,_,_,CAL,INT,SEAT,PLATE,_,DISC,SCREEN=car
wheel=grp("Wheel",[
 grp("Tyre",[cyl("Carcass",360,264,TYRE,(0,0,-132),f=30),cyl("Opening",306,400,TYRE,(0,0,-90),op="subtract"),*[ring(f"Groove {i+1}",360,5,TYRE,(0,0,z),op="subtract") for i,z in enumerate((-67,-23,23,67))],grp("Tread",[box("Tread cut",10,5,300,TYRE,(358,0,-150))],op="subtract",mods=rad(64))]),
 grp("Rim",[tube("Barrel",307,300,184,RIM,(0,0,-92)),ring("Edge",303,6.5,RIM,(0,0,94)),
  grp("Spokes",[box("Spoke",268,30,45,RIM,(172,64,16),(0,-13,14.8),f=5)],mods=rad(5)),
  cyl("Hub",66,62,RIM,(0,0,-30),f=4),grp("Bolt pockets",[cyl("Pocket",12.5,60,RIM,(58,0,4))],op="subtract",mods=rad(5)),
  grp("Wheel bolts",[cyl("Bolt",8,20,METAL,(58,0,0))],mods=rad(5)),cyl("Centre cap",27,22,METAL,(0,0,15),f=3)]),
 grp("Brake",[grp("Disc",[tube("Ring",222,85,28,DISC,(0,0,-49)),grp("Holes",[cyl(f"Hole {i+1}",4.5,60,DISC,(r,0,-65)) for i,r in enumerate((198,162,126))],op="subtract",mods=rad(20))]),
  cyl("Bell",90,48,TRIM,(0,0,-59)),
  grp("Caliper",[tube("Arc",254,162,76,CAL,(0,0,-68)),box("Section",250,300,100,CAL,(0,-150,-80),op="intersect")])])],
 (860,1390,360),(0,90,0))
carg=grp("Sports car",[
 shp("Body","sports_car",dict(spin=0.,show=1.),layers(car)),shp("Windows","sports_car",dict(spin=0.,show=2.),layers(car)),
 grp("Wheels",[wheel],mods=mir(1,1)),
 grp("Rear wing",[box("Blade",2000,280,14,TRIM,(0,2200,1192),(-6.8,0,0),f=5),
  grp("End plates",[box("End plate",8,270,124,TRIM,(1022,2210,1128),f=3)],mods=mir()),grp("Struts",[box("Strut",16,62,222,TRIM,(390,2018,990),(-21,0,0),f=3)],mods=mir())]),
 grp("Mirrors",[grp("Housing",[shp("Cap","ellipsoid",dict(radii=[125.,93.,66.]),P,(1040,-520,985)),box("Cut for the glass",300,100,200,TRIM,(1040,-430,885),op="subtract")]),
  box("Mirror glass",160,8,80,METAL,(1040,-481,945),f=3),box("Stalk",180,56,20,TRIM,(920,-530,905),(0,-5,0),f=5)],mods=mir()),
 grp("Front",[grp("Lip",[tube("Curve",1490,1010,20,TRIM,(0,-890,155)),box("Ends",1800,900,60,TRIM,(0,-2050,135),op="intersect")]),
  grp("Lip fins",[box("Inner fin",16,240,220,TRIM,(350,-2032,160),(0,20,0),f=3),box("Outer fin",16,240,220,TRIM,(610,-1960,160),(0,20,0),f=3)],mods=mir())]),
 box("Side skirts",1910,2000,20,TRIM,(0,0,155),f=5),
 grp("Rear",[grp("Diffuser fins",[box("Inner fin",14,260,180,TRIM,(220,2184,160)),box("Outer fin",14,260,180,TRIM,(600,2078,160))],mods=mir()),box("Number plate",500,20,106,PLATE,(0,2300,432),f=4)]),
 grp("Interior",[box("Dashboard",1400,560,280,INT,(0,-860,600),f=40),box("Centre console",240,1400,240,INT,(0,-100,400),f=25),box("Screen",300,16,170,SCREEN,(0,-600,815),(8,0,0),f=5),
  grp("Steering wheel",[ring("Rim",165,16,TRIM,(0,0,0)),box("Spokes",320,44,24,TRIM,(0,0,-12),f=6)],(370,-400,800),(-69,0,0)),
  grp("Seats",[box("Cushion",500,600,170,INT,(370,120,385),f=40),box("Cushion stripe",230,560,20,SEAT,(370,120,545),f=8),
   box("Backrest",480,130,740,INT,(370,330,430),(-17.7,0,0),f=45),box("Backrest stripe",230,20,660,SEAT,(370,262,470),(-17.7,0,0),f=8),
   box("Left bolster",70,190,480,INT,(170,300,430),(-17.7,0,0),f=30),box("Right bolster",70,190,480,INT,(570,300,430),(-17.7,0,0),f=30)],mods=mir())])])
L=12000;T=G["T"];W="world"
grid=lambda c,s:[node("array_grid",count=[float(v) for v in c],spacing=[float(v) for v in s])]
conc,asph,pan=node("sooty_concrete",**T),node("asphalt",**T),node("tunnel_panels",**T);steel=basic([.45]*3,.6,.6);lamp=glow((1,.93,.80),22.)
tun=grp("Tunnel cutaway",[box("Road",9900,L,100,asph,(0,0,-100),space=W),box("Kerb",700,L,160,conc,(-4600,0,0),f=20,space=W),
 box("Wall",200,L,5100,conc,(-5050,0,0),space=W),
 grp("Wall panels",[box("Backing",90,L,3900,pan,(-4905,0,0),space=W),grp("Ribs",[box("Rib",50,340,3890,pan,(-4860,0,0),f=14,space=W)],mods=grid((1,17,1),(1000,700,1000)))]),
 box("Ceiling",4100,L,100,conc,(-3000,0,5000),space=W),box("Cable duct",440,L,100,steel,(-4950,0,3900),f=10),
 grp("Jet fan",[tube("Casing",330,280,1800,steel,(0,0,0)),cyl("Motor",110,900,steel,(0,0,450),f=40),grp("Blades",[box("Blade",190,60,12,steel,(190,0,850),(35,0,0),f=3)],mods=rad(7))],(-4350,-2100,4350),(90,0,0)),
 grp("Lamps",[box("Left tube",150,1240,60,lamp,(-170,0,0)),box("Right tube",150,1240,60,lamp,(170,0,0))],(-2450,0,4940),mods=grid((2,2,1),(2300,5000,1000))),
 grp("Escape sign",[box("Plate",180,800,400,glow((.033,1,.3),1.5),(0,0,0),f=10),box("Bar",190,520,100,glow((1,1,1),2.),(0,0,150),f=5),box("Arrow head",190,140,200,glow((1,1,1),2.),(0,-200,200),(45,0,0),f=5)],(-4800,4000,2300))],(1950,0,0))
d=json.load(open(TMP));light=next(o for o in d['objects'] if o['kind']=='light');n[0]+=1;light['id']=n[0]
json.dump({"format":"isoform-scene","version":json.load(open(ISOFORM+"/examples/toy_plane.isoform"))["version"],"next_id":n[0]+1,"objects":[carg,tun,light],"picture":{**d["picture"],"shutter":0.}},open(out,'w'),indent=1)
print(n[0],'objects')
