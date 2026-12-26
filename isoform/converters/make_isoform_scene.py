"""Writes the tunnel scene for isoform: python make_isoform_scene.py out.isoform"""
import json,sys,math
def node(t,**v):return {"enabled":True,"type":t,"values":v}
basic=lambda c,r,m=0.:node("basic",color=list(c),roughness=r,metallic=m)
glow=lambda c,s:node("glow",color=list(c),strength=s)
T=dict(travel=0.,lane=1950.)
car=[basic((.80,.17,.008),.10),basic([.014]*3,.45),node("glass",color=[.40,.44,.46],clarity=1.,roughness=.02),basic((.045,.046,.05),.6),basic([.5]*3,.5,1.),basic([.018]*3,.74),
glow((1,.0113,.0075),3.2),glow((.75,.833,1.),12.),basic((.010,.012,.014),.03),basic((.75,.40,.01),.45),basic((.045,.045,.05),.77),basic((.55,.13,.015),.7),basic([.7]*3,.77),
basic((.35,.008,.008),.3),basic([.45]*3,.6,.6),basic([.02]*3,.2)]
tunnel=[node("sooty_concrete",**T),node("asphalt",**T),node("tunnel_panels",**T),basic([.45]*3,.6,.6),glow((1,.93,.80),22.)]
signs=[glow((.033,1,.3),1.5),glow((1,1,1),2.)]
def layers(looks):
    r=[]
    for i,l in enumerate(looks):
        a={"amount":1.,"invert_mask":False,"space":"object","look":l}
        if i:a["mask"]=node("part",number=float(i+1))
        r.append(a)
    return r
tr={"position":[0,0,0],"rotation_degrees":[0,0,0],"scale":[1,1,1]}
objs=[(n,s,layers(m)) for n,s,m in(("Tunnel",node("road_tunnel",part=0.,**T),tunnel),("Escape signs",node("road_tunnel",part=1.,**T),signs),("Sports car",node("sports_car",spin=0.),car))]
D=16.;tracks=[];out=[]
for i,(n,s,m) in enumerate(objs):
    out.append({"id":i+1,"kind":"shape","name":n,"visible":True,"modifiers":[],"operation":node("union"),"transform":tr,"shape":s,"material":m})
    for target,v in[("shape",s)]+[("material.%d"%k,l["look"]) for k,l in enumerate(m)]:
        for key,rate in(("travel",62000.),("spin",math.degrees(62*.17))):   # 62 m/s; the wheels turn slower than they should
            if key in v["values"]:tracks.append({"interpolation":"linear","keys":[[0.,0,0,0],[D,D*rate,0,0]],"object":i+1,"target":target+"."+key})
out.append({"id":len(out)+1,"kind":"light","name":"Headlight beam","visible":True,"transform":{"position":[0,-2600,600],"rotation_degrees":[-86.6,0,0],"scale":[1,1,1]},
 "light":{"type":"spot","color":[.75,.833,1.],"intensity":14.,"range":14000.,"hotspot_degrees":4.,"falloff_degrees":28.,"softness":20.,"cast_shadows":False}})
def iso(v):return[-v[0]*1000,-v[2]*1000,v[1]*1000]
shots=[]
for k,(a0,a1,b,fo) in enumerate([((-3.3,.42,-7.),(-2.3,.75,-5.),(-.35,.85,0),2.3),((-3.4,.62,6.4),(-2.6,.5,5.4),(-.25,.68,0),2.3),((-3.6,.9,1.),(-3.4,.55,-1.4),(0,.68,.1),1.5),((-1.8,3.6,-9.),(-1.4,1.5,-6.5),(-.9,.9,6),1.7)]):
    for j,a in enumerate((a0,a1)):
        shots.append({"time":k*4+j*3.999,"eye":iso(a),"target":iso(b),"angle":2*math.degrees(math.atan(16/9/fo)),"roll":0.,"lens_radius":12.,"focus":(math.dist((0,.7,0),a)-1.2)*1000,**({"cut":True} if k and not j else {})})
flares=[{"position":iso((i*x,y,z)),"color":c,"strength":w,"direction":d} for x,y,z,c,w,d in((.71,.74,1.98,[.8,.9,1.1],.22,[0,-1,0]),(.75,.825,-2.25,[1,.08,.03],.06,[0,1,0])) for i in(-1,1)]
look={"exposure":1.8,"vignette":.25,"haze_color":[.045,.043,.038],"haze_per_meter":.012,"shutter":1/65,"flares":flares}
json.dump({"format":"isoform-scene","picture":look,"next_id":len(out)+1,"objects":out,"animation":{"duration":D,"loop":True,"tracks":tracks,"camera":shots}},open(sys.argv[1],"w"),indent=1)
