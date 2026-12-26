#version 430
uniform vec4 P; // time, width, height, pass
out vec4 O;
float T;uint S;
int M;       // material: 0 concrete 1 road 2 paint 3 glass 4 tyre 5 rim 6 lamp 7 tail 8 head 9 sign 10 metal
float CZ;    // car z
bool hollow=false; // set once a ray has passed through a window: the cabin then has an inside

float smx(float a,float b,float k){float h=max(k-abs(a-b),0.)/k;return max(a,b)+h*h*k*.25;}
float bx(vec3 p,vec3 b){p=abs(p)-b;return length(max(p,0.))+min(max(p.x,max(p.y,p.z)),0.);}
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){vec2 i=floor(p),f=p-i;f*=f*(3.-2.*f);
  return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);}
float fbm(vec2 p){return noise(p)*.5+noise(p*2.1)*.25+noise(p*4.3)*.125+noise(p*9.)*.06;}
float bend(float z){return sin(z*.012)*6.;}
void U(inout float d,float e,int m){if(e<d)d=e,M=m;}

// Side lines of the car traced from photos, one height every 0.4 m from the tail (-2.4) to the nose (+2.4):
// middle of the roof and windscreen, middle of the body, and the shoulders over the wheels.
const float ROOF[13]=float[](.88,.975,1.075,1.19,1.28,1.32,1.325,1.265,1.12,.93,.76,.6,.4);
const float DECK[13]=float[](.965,.985,.95,.90,.88,.88,.88,.88,.89,.875,.79,.67,.50);
const float SHOULDER[13]=float[](.66,.875,.985,1.01,.955,.90,.88,.875,.90,.955,.92,.785,.57);
#define CURVE(A,z) curve(A[I-1],A[I],A[I+1],A[I+2],f)
const float CX=1.95;         // the lane the car drives in
float curve(float a,float b,float c,float d,float f){return b+.5*f*(c-a+f*(2.*a-5.*b+4.*c-d+f*(3.*(b-c)+d-a)));}
float rhomb(vec2 p,vec2 r){p=pow(abs(p)/r,vec2(1.2));return p.x+p.y-1.;}
float tailLight(vec2 p){return min(rhomb(p-vec2(.755,.825),vec2(.200,.060)),rhomb(p-vec2(.40,.83),vec2(.16,.050)));}
float gap(float d){return smoothstep(.009,.002,abs(d));}

float car(vec3 p){           // origin on the road under the middle, +z is forward
  float sx=p.x,gl=1.;p.x=abs(p.x);
  float z=p.z,x=p.x,y=p.y,d=1e9,e,g,f=clamp((z+2.4)/.4,.5,11.5);
  int I=int(clamp(f,1.,10.)),m=2;f-=float(I);
  float roof=CURVE(ROOF,z),arch=exp(-pow(abs(z)-1.37,2.)*6.),door=1.-arch,
    top=mix(CURVE(DECK,z),CURVE(SHOULDER,z),smoothstep(.36,.76,x)),
    slash=y-.485+.43*(z+.88),                                             // the diagonal intake before the rear wheel
    up=max(y-.62,0.),
    wid=.945+.05*arch-(.80+.55*smoothstep(-1.4,-2.1,z))*up*up-.07*max(z-1.5,0.)-.14*pow(max(-1.45-z,0.),2.)
       -.040*exp(-pow((y-.43)/.13,2.))*door*smoothstep(-1.7,-.9,z)
       -.030*smoothstep(.02,-.02,slash)*smoothstep(.3,-.6,z)*smoothstep(-1.35,-1.1,z)
       -.35*max(.27-y,0.),
    tail=-z-2.35+.20*x*x+.22*x*x*x*x+.055*exp(-pow((y-.67)/.10,2.))+.40*max(.34-y,0.)-.25*max(y-.88,0.),
    nose=z-2.37+.42*x*x+.45*max(y-.50,0.)+.35*max(.46-y,0.);
  e=smx(smx(y-top,x-wid,.15),smx(max(tail,nose),.17-y,.05),mix(.05,.15,smoothstep(-1.5,1.,z)));

  // cabin: leaning sides, narrowing towards the tail; it stops inside the body
  float over=y-roof+.10*x*x,
    side=(x-.80+.055*z*z*step(z,0.)+.11*max(z-.2,0.)+.60*(y-.88))*.86,
    skin=max(smx(over,side,.12),abs(z)-2.),c=max(skin,.75-y);
  if(c<e||hollow){
    m=3;
    // glass sits a little deeper than the black roof frame around it
    float belt=CURVE(SHOULDER,z)+.022;
    g=max(max(belt-y,y-roof+.095),max(z-1.02,-1.40-z));
    g=max(g,.017-abs(z+.50));                                            // side windows with the pillar between them
    if(side<over+.01)g=z>0.?max(side+.075,.28-z):max(side+.115,max(z+.72,-1.60-z));
    c+=.007*smoothstep(.0,-.010,g);
    gl=g+.003;if(gl<0.)m=19;
    if(z<-1.63&&side<-.13)gl=1.,c+=.012*smoothstep(-.3,.3,sin(z*75.)),m=4;     // slats below the rear window
  }
  float b=-smx(-e,-c,.018);
  if(hollow&&c>=e)m=2;

  // details that follow the surface
  if(m==2){
    if(z<-1.75){
      g=max(tailLight(p.xy),(z+1.90)*4.);
      if(g<0.)m=g>-.09?4:7,b+=.007*smoothstep(0.,-.12,g);
      g=y-.565+.022*smoothstep(.30,.42,x)+5.5*pow(max(x-.72,0.),2.);     // black bumper with its curved upper edge
      if(g<0.)m=4,b+=.018*smoothstep(0.,-.02,g);
      else b+=.007*gap(x-.57-.22*(y-.60))*step(y,.93);                    // boot lid
      if(abs(y-.492-.05*(x-.6))<.013&&abs(x-.60)<.16-1.5*abs(y-.492)||abs(y-.37)<.013&&x<.11)m=14;
    }
    if(z>1.){
      vec2 h=vec2(x-.735,z-1.90);h=vec2(dot(h,vec2(.46,-.888)),dot(h,vec2(.888,.46)));
      h.y+=.35*h.x*h.x;
      float t=clamp((h.x+.33)/.70,0.,1.);                                // 0 at the blunt front end, 1 at the tip
      g=abs(h.y)-.098*smoothstep(-.03,.10,t)*pow(1.-t,.65);
      if(t<=0.||t>=1.)g=.1;
      if(g<0.&&y>.5){m=g>-.007?4:13;b+=.010*smoothstep(0.,-.02,g);
        if(g<-.012&&g>-.024&&(h.y>0.||t<.12)&&t<.80)m=8;                 // light strip along the lower edge
        else if(length(vec2(mod(h.x+.02,.09)-.045,h.y+.012))<.017&&abs(h.x+.02)<.18)m=10;}
      else{
        b+=.006*max(gap(z-2.10+.62*x*x)*step(x,.50),gap(x-.50-.10*(1.95-z))*step(z,1.95)*step(1.12,z)*step(.6,y)); // bonnet
        g=max(x-.27,abs(z-1.50-.35*x*x)-.045);if(g<0.)m=4,b+=.03*smoothstep(0.,-.018,g);                   // bonnet outlet
        g=y-.415+2.0*pow(max(x-.60,0.),1.7);            // black lower front
        if(z>1.85&&g<0.)m=4,b+=.045*smoothstep(0.,-.03,g);
      }
    }
    if(x>.7&&m==2){
      if(abs(z)<1.05&&y<.245)m=4;                                        // sill
      g=max(abs(slash-.004)-.040*smoothstep(-.52,-.85,z),abs(z+.85)-.33);if(g<0.)m=4,b+=.05*smoothstep(0.,-.025,g);
      // door seams, bulging to the front and to the back as on the real car
      float u=y-.66;
      g=min(abs(z-.855+(u>0.?1.8:.25)*u*u),abs(z+.63-(u>0.?3.0:.85)*u*u));
      if(y>.24){b+=.010*gap(g);if(g<.0030)m=4;}
      // flush door handle: only its outline and a shallow dip
      g=length(max(abs(vec2(z+.40,y-.665+.10*(z+.40)))-vec2(.085,.004),0.))-.014;
      b+=.007*gap(g)+.003*smoothstep(0.,-.01,g);if(abs(g)<.0018)m=4;
      // blade from the wheel arch into the door, thick at the wheel, with a rounded tip
      float t=clamp((1.05-z)/.60,0.,1.),h=.031-.017*t*t;
      g=length(vec2(max(.46-z,0.),y-.662+h-.012*t))-h;
      if(g<0.&&z<1.10)m=4;
      b-=.012*smoothstep(.004,-.006,g)*step(z,1.10);
    }
  }
  // wheel arches and the hollow of the diffuser
  vec3 w=vec3(x-.86,y-.36,abs(z)-1.39);
  float r=length(w.yz);
  b=smx(b,min(.392-r,x-.5),.012);
  if(r<.402&&x>.5)m=4;
  b=smx(b,-bx(p-vec3(0,.235,-2.3),vec3(.80,.075,.25)),.03);
  b=smx(b,-bx(p-vec3(0,.485,-2.34),vec3(.29,.075,.05)),.03);
  if(hollow){
    // roof shell with open windows, a tub cut out of the body, and what sits in it
    g=max(max(abs(skin+.014)-.014,.86-y),-gl);
    e=max(max(x-.70,.30-y),abs(z+.18)-1.12);
    b=max(smx(smx(y-top,x-wid,.15),max(tail,nose),.1),-e);
    M=x<.80&&abs(z)<1.35?17:2;
    if(g<b)b=g,M=3;
    vec3 v=vec3(x-.37,y,z);
    float back=z+.40+.32*(y-.6);                                         // the seats lean back
    g=smx(smx(abs(back)-.055-.05*smoothstep(.10,.24,abs(v.x)),abs(v.x)-.25+.35*max(y-.85,0.),.08),y-1.13,.08);
    g=min(max(g,.40-y),bx(vec3(v.x,y-.47,z+.12),vec3(.22,.05,.26))-.04);
    U(b,g*.8,abs(v.x)<.12?18:17);
    U(b,smx(bx(vec3(x,y-.74,z-.86),vec3(.70,.13,.26))-.03,.35-y,.05),17); // dashboard
    U(b,bx(vec3(x,y-.52,z-.1),vec3(.10,.10,.7))-.02,17);                  // centre console
    U(b,bx(vec3(sx,y-.90,z-.60+.2*(y-.9)),vec3(.15,.085,.008)),20);       // screen
    v=vec3(sx+.37,y-.80,z-.40);v.yz=vec2(v.y*.93+v.z*.36,v.z*.93-v.y*.36);
    g=length(vec2(length(v.xy)-.165,v.z))-.016;
    U(b,min(g,max(max(abs(v.y)-.022,abs(v.x)-.16),abs(v.z)-.012)),4);     // steering wheel
    // the driver: suit, arms to the wheel, white helmet with a dark visor
    v=vec3(abs(sx+.37),y,z);
    U(b,(length((v-vec3(0,.76,-.36))*vec3(.72,.5,1.1))-.15)*.8,17);
    w=v-vec3(.20,.87,-.34);vec3 arm=vec3(-.05,-.05,.70);
    U(b,length(w-arm*clamp(dot(w,arm)/.495,0.,1.))-.048,17);
    U(b,length((v-vec3(0,1.055,-.33))*vec3(1.1,1,.93))-.132,v.z>-.32&&abs(y-1.065)<.05?13:12);
    d=min(d,b*.65);
  }else
  U(d,b*.65,m);
  // diffuser fins, plates, front lip with its fins, sills
  U(d,bx(vec3(abs(x-.41)-.19,y-.25,z+2.20-.34*x*x),vec3(.007,.09,.13)),4);
  U(d,bx(p-vec3(0,.485,-2.300),vec3(.25,.053,.010)),12);
  U(d,bx(p-vec3(0,.165,2.14-.40*x*x),vec3(.90,.010,.24))*.75,4);
  U(d,bx(vec3(abs(x-.48)-.13-.6*(y-.27),y-.27,z-2.13+.28*x),vec3(.008,.13,.13))*.8,4);
  U(d,bx(p-vec3(0,.165,0),vec3(.955,.010,1.0)),4);
  // mirrors
  vec3 q=p-vec3(1.04,.985,.52);
  e=(length(q*vec3(1,1.9,1.35-.5*q.x))-.125)*.5;
  U(d,max(e,q.z*-.5-.04),q.y>-.018?2:4);
  U(d,bx(p-vec3(.92,.915+.1*(x-.9),.53),vec3(.09,.010,.028)),4);
  // racing parts: rear wing with end plates on struts
  q=p-vec3(0,1.205,-2.20);
  e=bx(q+vec3(0,.03*x*x-.12*q.z-.5*q.z*q.z,0),vec3(1.0,.006,.14))-.006;
  e=min(e,max(bx(q-vec3(1.02,-.015,-.01),vec3(.004,.062,.135)),dot(q.yz,vec2(-.80,.60))-.075)-.004);
  e=min(e,bx(q-vec3(.39,-.10,.10-.7*q.y-1.5*q.y*q.y),vec3(.007,.11,.030))-.003);
  U(d,e*.75,4);
// three blades follow the bumper's surface and sweep up towards the wheel
  e=y-.345-1.0*pow(max(2.17-z,0.),2.);
  e=abs(e-.066*clamp(round(e/.066),0.,2.))-.005;
  U(d,max(max(max(e,b-.030),-b-.02),max(abs(z-1.975)-.175,.70-x))*.6,4);
  // wheels: tyre with grooves, dished rim with five pairs of ridged spokes, drilled disc, caliper towards the middle of the car
  float th=atan(w.z*sign(z),w.y),tread=smoothstep(.350,.356,r);
  e=smx(r-.36,abs(w.x)-.132+.35*max(r-.315,0.),.035);
  e+=tread*(.006*smoothstep(.006,.002,abs(abs(abs(w.x)-.045)-.022))+.0025*smoothstep(.35,.7,sin(th*64.+w.x*30.)));
  e+=.003*smoothstep(.003,.001,abs(r-.322));
  U(d,max(e,-max(r-.306,-.09-w.x))*.8,15);
  float a=mod(th-CZ*.17,1.2566)-.6283,                                     // turns slower than it should, so the spokes stay readable
    face=.030+.060*smoothstep(.04,.30,r);                                 // the rim sinks in towards the hub
  vec2 k=r*vec2(cos(a),abs(sin(a))),t0=vec2(.045,.030),t1=vec2(.300,.0975)-t0;
  g=length(k-t0-t1*clamp(dot(k-t0,t1)/dot(t1,t1),0.,1.));                 // distance to the middle line of a spoke
  float wide=.0135+.010*smoothstep(.16,.05,r)+.006*smoothstep(.26,.30,r);
  e=max(max(g-wide,w.x-face+.9*max(g-.0045,0.)),face-.045-w.x);
  e=min(e,max(max(r-.066,w.x-.032),-.03-w.x));                            // hub
  e=max(e,-max(length(k-vec2(.058,0))-.0125,.004-w.x));                   // pockets for the wheel bolts
  e=max(e,r-.303);
  e=min(e,max(abs(r-.3035)-.0035,abs(w.x-.0)-.092));                      // barrel
  e=min(e,length(vec2(r-.303,w.x-.094))-.0065);                           // outer edge
  U(d,e*.7,5);
  U(d,max(length(k-vec2(.058,0))-.008,abs(w.x-.010)-.010),10);            // bolts
  U(d,max(r-.027,abs(w.x-.026)-.011),10);                                 // centre cap
  float dr=mod(th-CZ*.17+r*9.,.31415)-.1571;
  e=max(r-.222,abs(w.x+.035)-.014);
  e=max(e,.0045-length(vec2(r*dr,mod(r,.036)-.018)));
  U(d,max(e,.085-r),21);
  U(d,max(r-.09,abs(w.x+.035)-.024),4);
  e=max(max(abs(r-.208)-.046,abs(w.x+.030)-.038),max(abs(w.y-.01)-.125,w.z));
  U(d,(e+.006*smoothstep(.006,.0,abs(abs(w.y-.01)-.045)))*.8-.003,16);
  return d;
}

float map(vec3 p){
  M=0;
  p.x-=bend(p.z);
  vec3 q=vec3(abs(p.x),p.yz);
  float d=5.-p.y,e,z;
  U(d,4.95-q.x,0);
  U(d,4.86+.012*sin(p.z*9.)+.05*noise(p.zy*vec2(.9,.35))-q.x+9.*step(3.9,p.y),11);
  U(d,bx(vec3(q.x-5.,p.y-3.95,0),vec3(.22,.05,1.)),10);
  U(d,bx(vec3(q.x-5.,p.y,0),vec3(.75,.16,1.))-.02,0);
  U(d,p.y,1);
  // two tubes in each fitting, four rows, every 5 m
  z=mod(p.z,5.)-2.5;
  float x=abs(q.x-2.45)-1.15;
  U(d,bx(vec3(abs(x)-.17,p.y-4.97,z),vec3(.075,.03,.62)),6);
  // jet fans
  z=mod(p.z,60.)-30.;
  e=length(vec2(q.x-4.35,p.y-4.35))-.33;
  U(d,max(max(e,-.05-e),abs(z)-.9),10);
  // escape signs
  z=mod(p.z,45.)-12.;
  U(d,bx(vec3(q.x-4.8,p.y-2.5,z),vec3(.09,.2,.4)),9);
  q=p-vec3(CX,0,CZ);
  e=bx(q-vec3(0,.65,0),vec3(1.2,.75,2.7));
  if(e<.4){int m=M;e=car(q);if(e<d)d=e;else M=m;}else d=min(d,e);
  return d;
}

float R(){S=S*747796405u+2891336453u;uint w=((S>>((S>>28)+4u))^S)*277803737u;return float((w>>22)^w)/4294967295.;}
vec3 nor(vec3 p){vec2 e=vec2(.0015,0);float d=map(p);
  return normalize(vec3(map(p+e.xyy)-d,map(p+e.yxy)-d,map(p+e.yyx)-d));}
float march(vec3 o,vec3 r,float m){float t=.01,d;
  for(int i=0;i<150&&t<m;i++){d=map(o+r*t);if(d<.0006*t+.0004)return t;t+=d*.9;}
  return t<m?t:m;}
const vec3 WARM=vec3(1.,.93,.80);
vec3 trace(vec3 o,vec3 r){
  vec3 col=vec3(0),th=vec3(1);bool spec=true;float cap=99.;
  for(int b=0;b<4;b++){
    float t=march(o,r,190.);
    vec3 p=o+r*t;
    float f=exp(-t*.012);
    col+=th*(1.-f)*vec3(.045,.043,.038);
    if(t>=190.)break;
    th*=f;
    map(p);int m=M;
    vec3 n=nor(p),q=p;q.x-=bend(p.z);
    vec3 a=vec3(.33,.31,.29);float ro=.6,f0=.03;
    float g=fbm(p.zy*vec2(.6,1.7)+p.x*.3);
    if(m==0)a*=.55+.6*g;
    if(m==0)a*=.22;
    if(m==11){ // corrugated panels, silver and ochre
      float k=fract(p.z/11.);
      a=mix(vec3(.50,.50,.49),vec3(.42,.28,.035),step(.68,k))*(.12+.75*g)*(.75+.25*sin(p.y*70.)*sin(p.z*60.))*smoothstep(-.6,1.2,p.y);
      if(abs(fract(p.z/2.2)-.5)>.494)a*=.3;
      ro=.42;f0=.12;}
    if(m==1){
      float h=noise(q.xz*90.),k=fbm(q.xz*vec2(1.6,.12)),x=abs(q.x);
      a=vec3(.034,.035,.038)*(.55+.9*k)*(.45+1.1*h);
      if(x<.085||abs(x-3.95)<.07)a=vec3(.62)*(.65+.4*h);
      ro=.5;f0=.03;}
    if(m==2)a=vec3(.80,.17,.008),ro=.02,f0=.07;
    if(m==3)a=vec3(.004),ro=.0,f0=.07;
    if(m==13)a=vec3(.010,.012,.014),ro=.0,f0=.09;
    if(m==21)a=vec3(.30),ro=.4,f0=.4;
    if(m==17)a=vec3(.045,.045,.05),ro=.6;
    if(m==18)a=vec3(.55,.13,.015),ro=.5;
    if(m==19)a=vec3(1.),ro=0.,f0=.05;
    if(m==20)a=vec3(.02),ro=.05,f0=.05;
    if(m==14)a=vec3(.35,.008,.008),ro=.1;
    if(m==15)a=vec3(.018),ro=.55;
    if(m==16)a=vec3(.75,.40,.01),ro=.2;
    if(m==4)a=vec3(.014),ro=.22,f0=.045;
    if(m==5)a=vec3(.045,.046,.05),ro=.38,f0=.14;
    if(m==10)a=vec3(.28),ro=.35,f0=.35;
    if(m==12)a=vec3(.7);
    vec3 em=vec3(0);
    if(m==6)em=WARM*22.;
    float k=tailLight(vec2(abs(q.x-CX),q.y)),tl=.035+1.5*smoothstep(.060,.025,abs(k+.27))+.25*smoothstep(-.35,-.6,k)+1.2*smoothstep(.0055,.0025,abs(q.y-.828))*step(k,-.45);
    if(m==7)em=vec3(4.,.045,.03)*tl;
    if(m==8)em=vec3(9.,10.,12.);
    if(m==9){em=vec3(.05,1.5,.45);vec2 u=vec2(abs(mod(p.z,45.)-12.),q.y-2.5);
      if(u.x<.26&&abs(u.y)<.05||u.x<.07&&u.y>.0&&u.y<.2)em=vec3(2.);}
    if(m>5&&m<10){if(spec||m>6)col+=th*min(em,cap);break;}
    // glossy or diffuse bounce
    float F=f0+(1.-f0)*pow(1.-max(dot(n,-r),0.),5.)*(1.-ro);
    o=p+n*.004;
    float u=6.2832*R(),z=2.*R()-1.;
    vec3 s=vec3(sqrt(1.-z*z)*vec2(cos(u),sin(u)),z);
    // smooth paint and glass: look at the mirror image more often than its brightness asks for, which removes grain
    float pr=b==0&&ro<.1?max(F,.4):F;
    if(R()<pr){th*=F/pr;r=normalize(reflect(r,n)+s*ro*ro*R());if(dot(r,n)<0.)r=reflect(r,n);
      if(m==5||m==10)th*=a+.4;
      spec=true;if(ro>.3)cap=5.;}
    else if(m==19&&!hollow){th*=vec3(.40,.44,.46)*(1.-F)/(1.-pr);hollow=true;o=p+r*.012;}
    else{
      th*=a*(1.-F)/(1.-pr);
      // one random lamp
      float zc=floor(p.z/5.)+floor(R()*7.)-3.;
      vec3 l=vec3((R()<.5?-1.:1.)*(2.45+(R()<.5?-1.15:1.15))+(R()-.5)*.48,4.92,zc*5.+2.5+(R()-.5)*1.24);l.x+=bend(l.z);
      vec3 v=l-o;float d2=dot(v,v),L=sqrt(d2);v/=L;
      float c=max(dot(n,v),0.)*max(v.y,0.);
      if(c>0.&&march(o,v,L-.05)>L-.06)col+=th*WARM*22.*c/d2*(.37*28./3.1416);
      // headlight beams on the road, no shadow test needed ahead of the car
      v=q-vec3(CX,.6,CZ+2.2);
      if(v.z>0.){c=length(v);col+=th*vec3(9.,10.,12.)*3.*smoothstep(.55,.0,length(v.xy/vec2(1.6,1.)+vec2(0,.06*c))/c)*max(dot(n,-v/c),0.)/(1.+c*c)*2.;}
      r=normalize(n+s*.999);spec=false;}
  }
  return col;}

vec3 ca,cu,cv,cw;float fo;
vec2 proj(vec3 p){p-=ca;float z=dot(p,cw);return z>0.?vec2(dot(p,cu),dot(p,cv))/z*fo:vec2(99);}
void cam(float t){
  float s=floor(t/4.),k=fract(t/4.);
  CZ=t*62.;
  vec3 c=vec3(CX,0,CZ),a,b;
  if(P.z>P.y)  a=vec3(-1.75,.95,-6.1),b=vec3(-1.15,1.0,0),fo=1.42;   // the portrait reference
  else if(s<1.)a=mix(vec3(-3.3,.42,-7.),vec3(-2.3,.75,-5.),k),b=vec3(-.35,.85,0),fo=2.3;
  else if(s<2.)a=mix(vec3(-3.4,.62,6.4),vec3(-2.6,.5,5.4),k),b=vec3(-.25,.68,0),fo=2.3;
  else if(s<3.)a=mix(vec3(-3.6,.9,1.),vec3(-3.4,.55,-1.4),k),b=vec3(0,.68,.1),fo=1.5;
  else         a=mix(vec3(-1.8,3.6,-9.),vec3(-1.4,1.5,-6.5),k),b=vec3(-.9,.9,6),fo=1.7;
  a+=.012*vec3(sin(t*31.),sin(t*37.),0);
  a+=c;b+=c;a.x+=bend(a.z);b.x+=bend(b.z);
  ca=a;cw=normalize(b-a);cu=normalize(cross(vec3(.03*sin(t),1,0),cw));cv=cross(cw,cu);}

vec3 flare(vec2 u,vec2 l,vec3 c,float w){
  if(l.x>9.)return vec3(0);
  vec2 d=u-l;float r=length(d);
  vec3 o=c*(.006/(r*r+.004)+ .10*exp(-abs(d.y)*170.)*exp(-abs(d.x)*1.6)*vec3(.5,.8,1.6));
  for(float i=0.;i<5.;i++){ // ghosts mirrored through the centre
    float a=length(u+l*(i*.45-.5));
    o+=c*.010*smoothstep(.06+.05*i,.05+.045*i,a)*(vec3(.6)+.4*cos(i*2.+vec3(0,2,4)));}
  return o*w;}

void main(){
  vec2 h=gl_FragCoord.xy;
  S=uint(h.x)*1973u+uint(h.y)*9277u*4096u+uint(P.w)*26699u+uint(P.x*60.)*7919u;R();S^=S>>15;R();
  vec2 u=(2.*(h+vec2(R(),R())-.5)-P.yz)/P.z;
  T=P.x+R()/65.;
  cam(T);
  // thin lens
  float fd=length(vec3(CX+bend(CZ),.7,CZ)-ca)-1.2;
  float an=6.2832*R(),ra=sqrt(R())*.012;
  vec3 r=normalize(cu*u.x+cv*u.y+cw*fo),fp=ca+r*fd/dot(r,cw);
  vec3 o=ca+(cu*cos(an)+cv*sin(an))*ra;
  vec3 c=min(trace(o,normalize(fp-o)),vec3(12.));
  float fr=dot(cw,vec3(0,0,-1)); // facing the car's nose
  for(float i=-1.;i<2.;i+=2.){
    float bx0=bend(CZ+2.);
    if(fr>0.)c+=flare(u,proj(vec3(CX+bx0+i*.71,.74,CZ+1.98)),vec3(.8,.9,1.1),fr*.22);
    else c+=flare(u,proj(vec3(CX+bend(CZ-2.)+i*.75,.825,CZ-2.25)),vec3(1.,.08,.03),-fr*.06);}
  O=vec4(c,1);}
