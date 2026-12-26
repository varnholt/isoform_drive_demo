"""Made drive.isoform once: the car and tunnel in parts, plus the driver. From then on drive.isoform is the original:
change the driver there, in isoform. Running this again throws such changes away.
python add_driver.py BREAKDOWN.isoform"""
import json,math,sys,pathlib
here=pathlib.Path(__file__).parent
d=json.load(open(sys.argv[1]));ident=[d['next_id']]
def node(t,**v):return {"enabled":True,"type":t,"values":v}
def thing(kind,name,pos,rot,mods,**k):
    ident[0]+=1
    return {"id":ident[0]-1,"kind":kind,"name":name,"visible":True,"modifiers":mods,"operation":node("union"),
            "transform":{"position":pos,"rotation_degrees":rot,"scale":[1,1,1]},**k}
def look(c,rough):return [{"amount":1.,"invert_mask":False,"space":"object","look":node("basic",color=c,roughness=rough,metallic=0.)}]
SUIT=look([.045,.045,.05],.77);SHELL=look([.014,.014,.014],.22);VISOR=look([.010,.012,.014],.02)
mm=lambda p:[round(-1000*p[0],1),round(-1000*p[2],1),round(1000*p[1],1)]   # metres, y up, z forward -> isoform's millimetres, z up
def egg(name,at,r,m):return thing("shape",name,mm(at),[0,0,0],[],shape=node("ellipsoid",radii=[1000*r[0],1000*r[2],1000*r[1]]),material=m)
def limb(name,a,b,r,m):
    a,b=mm(a),mm(b);v=[q-p for p,q in zip(a,b)];l=math.hypot(*v);u=[x/l for x in v]
    tilt=math.degrees(math.acos(u[2]));turn=math.degrees(math.atan2(u[0],-u[1]));r*=1000
    return thing("shape",name,[round(p-r*x,2) for p,x in zip(a,u)],[round(tilt,2),0,round(turn,2)],[],shape=node("capsule",radius=r,height=round(l+2*r,2)),material=m)
arm=thing("group","Arms",[0,0,0],[0,0,0],[node("mirror",mirror_x=True,mirror_y=False,mirror_z=False)],children=[   # isoform mirrors the side with positive x, which is -x here
    limb("Upper arm",(-.21,.88,-.34),(-.25,.70,-.08),.052,SUIT),limb("Forearm",(-.25,.70,-.08),(-.155,.82,.33),.042,SUIT),egg("Glove",(-.155,.825,.36),(.045,.05,.05),SHELL)])
driver=thing("group","Driver",[370,0,0],[0,0,0],[],children=[
    egg("Helmet",(0,1.055,-.33),(.122,.132,.145),SHELL),egg("Chin guard",(0,1.0,-.285),(.092,.06,.112),SHELL),egg("Visor",(0,1.075,-.322),(.1235,.048,.1455),VISOR),
    egg("Shoulders",(0,.895,-.36),(.235,.07,.085),SUIT),egg("Chest",(0,.75,-.35),(.19,.24,.13),SUIT),arm])
car=next(o for o in d['objects'] if o['name']=='Sports car')
next(o for o in car['children'] if o['name']=='Interior')['children'].append(driver)
d['next_id']=ident[0];json.dump(d,open(here/'drive.isoform','w',newline='\n'),indent=1)
# the same driver with only the seats and steering wheel, to look at it without the car around
seats=json.loads(json.dumps(next(o for o in car['children'] if o['name']=='Interior')))
seats['children']=[c for c in seats['children'] if c['name'] in('Driver','Seats','Steering wheel')]
json.dump({**d,'objects':[seats]},open(here/'driver_only.isoform','w',newline='\n'),indent=1)
