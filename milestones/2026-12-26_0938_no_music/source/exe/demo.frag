// Passes: 0 scene, 1 blend with earlier pictures, 2 motion blur, 3 glow, flares and film look
layout(location=0) uniform vec4 P;   // time, time of the picture before, picture number, scene scale
layout(location=1) uniform vec4 Z;   // output width and height, exposure time, reset
layout(binding=0) uniform sampler2D A;
layout(binding=1) uniform sampler2D B;
layout(binding=2) uniform sampler2D C;
layout(location=0) out vec4 O;
layout(location=1) out vec4 O1;
int M;       // material: 0 concrete 1 road 2 paint 3 glass 4 tyre 5 rim 6 lamp 7 tail 8 head 9 sign 10 metal
float CZ;    // car z
bool hollow=false; // set once a ray has passed through a window: the cabin then has an inside

float smx(float a,float b,float k){float h=max(k-abs(a-b),0.)/k;return max(a,b)+h*h*k*.25;}
float bx(vec3 p,vec3 b){p=abs(p)-b;return length(max(p,0.))+min(max(p.x,max(p.y,p.z)),0.);}
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){vec2 i=floor(p),f=p-i;f*=f*(3.-2.*f);
  return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);}
float fbm(vec2 p){return noise(p)*.5+noise(p*2.1)*.25+noise(p*4.3)*.125+noise(p*9.)*.06;}
float bend(float z){return sin((z+CZ)*.01269331)*6.;}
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
  float th=atan(w.z,w.y),tread=smoothstep(.350,.356,r);
  e=smx(r-.36,abs(w.x)-.132+.35*max(r-.315,0.),.035);
  e+=tread*(.006*smoothstep(.006,.002,abs(abs(abs(w.x)-.045)-.022))+.0025*smoothstep(.35,.7,sin(th*64.+w.x*30.)));
  e+=.003*smoothstep(.003,.001,abs(r-.322));
  U(d,max(e,-max(r-.306,-.09-w.x))*.8,15);
  float a=mod(th+CZ*.170085,1.2566)-.6283,                                     // turns slower than it should, so the spokes stay readable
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
  float dr=mod(th+CZ*.170085+r*9.,.3142)-.1571;
  e=max(r-.222,abs(w.x+.035)-.014);
  e=max(e,.0045-length(vec2(r*dr,mod(r,.036)-.018)));
  U(d,max(e,.085-r),21);
  U(d,max(r-.09,abs(w.x+.035)-.024),4);
  e=max(max(abs(r-.208)-.046,abs(w.x+.030)-.038),max(abs(w.y-.01)-.125,w.z));
  U(d,(e+.006*smoothstep(.006,.0,abs(abs(w.y-.01)-.045)))*.8-.003,16);
  return d;
}


// All positions are relative to the car along the tunnel: +z forward, CZ is how far the car has come.
const float SPEED=61.875,LOOP=990.;    // one lap of 16 s: everything in the tunnel repeats after this many metres
// noise that repeats: r is the number of cells per lap, or a huge number where it need not repeat
float tile(vec2 p,vec2 r){vec2 i=floor(p),f=p-i,a=mod(i,r),b=mod(i+1.,r);f*=f*(3.-2.*f);
  return mix(mix(hash(a),hash(vec2(b.x,a.y)),f.x),mix(hash(vec2(a.x,b.y)),hash(b),f.x),f.y);}
float dirt(vec2 p,vec2 r){return tile(p,r)*.5+tile(p*2.,r*2.)*.25+tile(p*4.,r*4.)*.125+tile(p*9.,r*9.)*.06;}
vec3 ca,cu,cv,cw;float fo;

// The music has 6 bars per lap: the front view (8 s) and the nose (13.33 s) fall on the first beat of a bar.
// Camera stations: time, eye (from the car), target, zoom. Behind the car, close along its side looking ahead,
// round the nose to the front view, and back at wheel height. Looking ahead also hides that nobody is driving.
const int N=13;
const float KT[N+1]=float[](0.0,3.2,4.5,5.6,6.5,7.3,8.5,11.2,12.3,13.0,13.7,14.5,15.2,16.);
const vec3 KE[N]=vec3[](vec3(-3.3,0.42,-7),vec3(-2.5,0.7,-5.1),vec3(-1.95,0.66,-2.9),vec3(-1.62,0.62,-0.7),vec3(-1.7,0.56,1.2),vec3(-2.15,0.5,3.2),vec3(-2.75,0.5,5.3),vec3(-3.3,0.62,6.3),vec3(-2.35,0.44,3.9),vec3(-1.85,0.38,2.2),vec3(-1.64,0.36,0.5),vec3(-1.68,0.36,-1.8),vec3(-2.2,0.38,-4.1));
const vec4 KA[N]=vec4[](vec4(-0.35,0.85,0,2.3),vec4(-0.35,0.82,0,2.2),vec4(-0.85,0.68,1.6,1.6),vec4(-0.95,0.62,3.8,1.35),vec4(-0.5,0.56,3.6,1.3),vec4(-0.15,0.6,2.1,1.3),vec4(-0.25,0.68,0,2),vec4(-0.25,0.7,0,2.3),vec4(-0.2,0.58,1.7,1.45),vec4(-0.45,0.5,2.9,1.3),vec4(-0.85,0.5,3.9,1.35),vec4(-0.95,0.52,2.4,1.4),vec4(-0.65,0.7,0.6,1.8));
void cam(float t){
  CZ=mod(t*SPEED,LOOP);
  float c=mod(t,16.);int i=0;while(i<N-1&&c>=KT[i+1])i++;
  int h=(i+N-1)%N,j=(i+1)%N,k=(i+2)%N;
  float d=KT[i+1]-KT[i],d0=KT[h+1]-KT[h],d1=KT[j+1]-KT[j],f=(c-KT[i])/d,g=f*f*(3.-2.*f);
  float m0=d*f*(1.-f)*(1.-f),m1=-d*f*f*(1.-f);
  vec3 a=mix(KE[i],KE[j],g)+m0*(KE[j]-KE[h])/(d+d0)+m1*(KE[k]-KE[i])/(d+d1);
  vec4 b=mix(KA[i],KA[j],g)+m0*(KA[j]-KA[h])/(d+d0)+m1*(KA[k]-KA[i])/(d+d1);
  a+=.006*vec3(sin(t*31.0232275),sin(t*36.9137137),0);
  a.x+=CX+bend(a.z);b.x+=CX+bend(b.z);
  ca=a;fo=b.w;cw=normalize(b.xyz-a);cu=normalize(cross(vec3(.03*sin(t*.7854),1,0),cw));cv=cross(cw,cu);}
vec2 proj(vec3 p){p-=ca;float z=dot(p,cw);return z>0.?vec2(dot(p,cu),dot(p,cv))/z*fo:vec2(99);}
vec2 jit(float n){return fract(n*vec2(.7548777,.5698403)+.5)-.5;}
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}

#if PASS==0
bool nocar=false;
float map(vec3 p){           // everything but road and ceiling, which are solved exactly
  M=0;
  float zz=p.z+CZ,e,z,d;
  p.x-=bend(p.z);
  vec3 q=vec3(abs(p.x),p.yz);
  d=4.95-q.x;
  if(q.x>3.6){
    U(d,4.86+.012*sin(zz*8.9995523)+.05*tile(vec2(zz,p.y)*vec2(.9,.35),vec2(891,1e5))-q.x+9.*step(3.9,p.y),11);
    U(d,bx(vec3(q.x-5.,p.y-3.95,0),vec3(.22,.05,1.)),10);
    U(d,bx(vec3(q.x-5.,p.y,0),vec3(.75,.16,1.))-.02,0);
    z=mod(zz,66.)-33.;
    e=length(vec2(q.x-4.35,p.y-4.35))-.33;
    U(d,max(max(e,-.05-e),abs(z)-.9),10);
    z=mod(zz,45.)-12.;
    U(d,bx(vec3(q.x-4.8,p.y-2.5,z),vec3(.09,.2,.4)),9);
  }else d=min(d,4.0-q.x+.25);
  z=mod(zz,5.)-2.5;
  float x=abs(q.x-2.45)-1.15;
  U(d,bx(vec3(abs(x)-.17,p.y-4.97,z),vec3(.075,.03,.62)),6);
  if(!nocar){
    q=p-vec3(CX,0,0);
    e=bx(q-vec3(0,.65,0),vec3(1.2,.75,2.7));
    if(e<.3){int m=M;e=car(q);if(e<d)d=e;else M=m;}else d=min(d,e);
  }
  return d;
}
float leave; // where the ray leaves the box around the car
bool carbox(vec3 o,vec3 r){ // can this ray touch the car at all? (room for the bend of the tunnel)
  o-=vec3(CX+bend(0.),.70,0);vec3 k=vec3(1.62,.95,2.85),n=-o/r,s=abs(k/r),a=n-s,b=n+s;
  leave=min(min(b.x,b.y),b.z);return max(max(a.x,a.y),a.z)<leave&&leave>0.;}
float march(vec3 o,vec3 r,float m){
  nocar=!hollow&&!carbox(o,r);
  float t=.01,d,f=r.y<0.?-o.y/r.y:(5.-o.y)/r.y;
  f=min(f,m);
  for(int i=0;i<120&&t<f;i++){d=map(o+r*t);if(d<.0007*t+.0004)return t;t+=d*.92;}
  M=f<m?r.y<0.?1:0:-1;
  return f;}
vec3 nor(vec3 p,float t){
  if(M==1)return vec3(0,1,0);
  if(M==0&&p.y>4.99)return vec3(0,-1,0);
  float h=max(.0015,.0006*t);vec3 n=vec3(0);
  for(int i=0;i<4;i++){vec3 e=vec3(i&1,i>>1,((i>>1)^i)&1)*2.-1.;n+=e*map(p+e*h);}
  return normalize(n);}
float occ(vec3 p,vec3 n,float j){ // how open the surroundings are, 0..1
  float s=0.,w=.55,h=.05+.05*j;vec3 v=normalize(n+vec3(0,.35,0));
  for(int i=0;i<5;i++){vec3 q=p+v*h;float d=min(min(map(q),q.y),5.-q.y);s+=w*max(0.,1.-d/h);w*=.62;h*=2.05;}
  return clamp(1.-s*.85,0.,1.);}
uint S;
float R1(){S=S*747796405u+2891336453u;uint w=((S>>((S>>28)+4u))^S)*277803737u;return float((w>>22)^w)/4294967295.;}
vec3 ball(){float u=6.2832*R1(),z=2.*R1()-1.;return vec3(sqrt(1.-z*z)*vec2(cos(u),sin(u)),z);}
const vec3 WARM=vec3(1.,.93,.80);

// One surface point: its own glow plus the light it sends back towards the viewer. k returns the mirror share.
vec3 shade(vec3 p,vec3 r,float t,int m,vec3 n,float ao,out float k,bool first){
  vec3 q=p;q.x-=bend(p.z);
  float zz=p.z+CZ,far=smoothstep(3.,25.,t),ro=.6,f0=.03,x=abs(q.x);
  k=0.;
  if(m==6)return WARM*(first?22.:22.);
  if(m==8)return vec3(9.,10.,12.);
  if(m==9){vec2 u=vec2(abs(mod(zz,45.)-12.),q.y-2.5);
    return u.x<.26&&abs(u.y)<.05||u.x<.07&&u.y>.0&&u.y<.2?vec3(2.):vec3(.05,1.5,.45);}
  if(m==7){float k=tailLight(vec2(abs(q.x-CX),q.y));
    return vec3(4.,.045,.03)*(.035+1.5*smoothstep(.060,.025,abs(k+.27))+.25*smoothstep(-.35,-.6,k)+1.2*smoothstep(.0055,.0025,abs(q.y-.828))*step(k,-.45));}
  vec3 a=vec3(.33,.31,.29),c=vec3(0),sp=vec3(0),pick=c,pick2=c;float sum=0.;
  if(m==0)a*=.22*(.55+.6*dirt(vec2(zz,p.y)*vec2(.6,1.7)+p.x*.3,vec2(594,1e5)));
  if(m==11){
    a=mix(vec3(.50,.50,.49),vec3(.42,.28,.035),step(.68,fract(zz/11.)))*(.12+.75*dirt(vec2(zz,p.y)*vec2(.6,1.7)+q.x*.3,vec2(594,1e5)))*(.75+.25*(1.-far)*sin(p.y*70.)*sin(zz*60.0012464))*smoothstep(-.6,1.2,p.y);
    if(abs(fract(zz/2.2)-.5)>.494)a*=.3;
    ro=.42;f0=.12;}
  if(m==1){
    float h=mix(tile(vec2(q.x,zz)*90.,vec2(1e5,89100)),.5,far),b=dirt(vec2(q.x,zz)*vec2(1.6,.1212121),vec2(1e5,120));
    a=vec3(.034,.035,.038)*(.55+.9*b)*(.72+.56*h);
    if(x<.085||abs(x-3.95)<.07)a=vec3(.62)*(.65+.4*h);
    ro=.5;f0=.03;}
  if(m==2)a=vec3(.80,.17,.008),ro=.02,f0=.07;
  if(m==3)a=vec3(.004),ro=.0,f0=.07;
  if(m==13)a=vec3(.010,.012,.014),ro=.0,f0=.09;
  if(m==21)a=vec3(.30),ro=.4,f0=.4;
  if(m==17)a=vec3(.045,.045,.05);
  if(m==18)a=vec3(.55,.13,.015),ro=.5;
  if(m==19)a=vec3(0),ro=0.,f0=.05;
  if(m==20)a=vec3(.02),ro=.05,f0=.05;
  if(m==14)a=vec3(.35,.008,.008),ro=.1;
  if(m==15)a=vec3(.018),ro=.55;
  if(m==16)a=vec3(.75,.40,.01),ro=.2;
  if(m==4)a=vec3(.014),ro=.22,f0=.045;
  if(m==5)a=vec3(.045,.046,.05),ro=.38,f0=.14;
  if(m==10)a=vec3(.28),ro=.35,f0=.35;
  if(m==12)a=vec3(.7);
  float F=f0+(1.-f0)*pow(1.-max(dot(n,-r),0.),5.)*(1.-ro);
  if(ro<.03||m==1&&first)k=F;
  // the lamps around this point: four rows, five fittings each
  float z0=(floor(zz/5.)+.5)*5.-zz,al=ro*ro+.03,a2=al*al;
  for(int i=0;i<20;i++){
    vec3 l=vec3(vec4(-3.6,-1.3,1.3,3.6)[i&3]-q.x,4.94-q.y,z0+float((i>>2)-2)*5.);
    float zl=clamp(0.,l.z-.62,l.z+.62);l.z=mix(l.z,zl,.6);
    float d2=dot(l,l)+.05;l/=sqrt(d2);
    float g=max(dot(n,l),0.)*max(l.y,0.)/d2;
    c+=g;sum+=g;if(first){if(R1()*sum<g)pick=l*sqrt(d2);if(R1()*sum<g)pick2=l*sqrt(d2);}
    if(ro>.1&&m!=1){vec3 h=normalize(l-r);float u=dot(n,h);u=u*u*(a2-1.)+1.;sp+=g*a2/(u*u)*.25/max(.15,dot(n,-r));}
  }
  c*=WARM*22.*.37/3.1416;sp*=WARM*22.*.37/3.1416*F;
  if(first){ // shadow of the car: look towards lamps picked by how much light they give
    int rays=m>1&&m!=11?2:1;float open=1.; // two on the car itself, where grain would show
    if(sum>0.&&!hollow)for(int i=0;i<rays;i++){
      vec3 l=(i<1?pick:pick2)+vec3((R1()-.5)*.48,0,(R1()-.5)*1.24),o=p+n*(.004+.0008*t);float e=length(l);l/=e;
      e=min(e-.1,(4.6-o.y)/max(l.y,.01));
      if(carbox(o,l)&&(e=min(e,leave),march(o,l,e)<e-.01))open-=1./float(rays);}
    c*=open;
  }else c*=mix(ao,1.,.1);
  // light that has bounced off walls and road
  c+=vec3(.42,.38,.31)*mix(.22,.72,.5+.5*n.y)*ao;
  // the car's own lights on their surroundings
  vec3 v=q-vec3(CX,.6,2.2);
  if(v.z>0.){float e=length(v);c+=vec3(9.,10.,12.)*6.*smoothstep(.55,.0,length(v.xy/vec2(1.6,1.)+vec2(0,.06*e))/e)*max(dot(n,-v/e),0.)/(1.+e*e);}
  v=vec3(CX+clamp(q.x-CX,-.75,.75),.83,-2.45)-q;
  if(v.z>0.){float e=dot(v,v)+.06;vec3 l=v/sqrt(e);c+=vec3(1.,.012,.008)*.14*max(dot(n,l),0.)*max(l.z,0.)/e;
    vec3 h=normalize(l-r);float u=dot(n,h);u=u*u*(a2-1.)+1.;if(ro>.1&&m!=1)sp+=vec3(1.,.012,.008)*F*.12*max(dot(n,l),0.)*max(l.z,0.)/e*a2/(u*u)/max(.15,dot(n,-r));}
  return a*c*(1.-F)+sp*ao;
}
void main(){
  vec2 R=floor(Z.xy*P.w);
  S=uint(gl_FragCoord.x)*1973u+uint(gl_FragCoord.y)*37940992u+uint(P.z)*26699u;R1();S^=S>>15;R1();
  cam(P.x);
  vec2 u=(2.*(gl_FragCoord.xy+jit(P.z))-R)/R.y;
  vec3 r=normalize(cu*u.x+cv*u.y+cw*fo),o=ca,th=vec3(1),c=vec3(0),ro,rr,rt=vec3(0),fog=vec3(.045,.043,.038);
  float j=ign(gl_FragCoord.xy+5.588238*mod(P.z,64.)),t0=0.,k;int m0=0;bool own=false;vec3 p0;
  // seen directly, then through a window, then in the paint or glass
  for(int b=0;b<3;b++){
    float t=march(o,r,190.),f=exp(-t*.012);
    if(M<0){c+=th*fog;if(b==0)t0=t,p0=o+r*t;}
    else{
      vec3 p=o+r*t;int m=M;
      if(b==0){t0=t;p0=p;m0=m;own=abs(p.z)<2.7&&(m>1&&m<6||m==7||m==8||m>11||m==10&&p.y<1.6);}
      vec3 n=nor(p,t);
      bool lit=m>5&&m<10;
      float ao=lit?1.:b==2?1.:hollow?.45:occ(p,n,j);
      vec3 e=shade(p,r,t,m,n,ao,k,b==0);
      if(b==2)e/=1.+(m0==1?.45+.1*t0:.05)*max(e.x,max(e.y,e.z));
      c+=th*(fog*(1.-f)+f*e);
      if(b==0&&k>0.){rt=th*f*k*(m==1?1.:mix(.35,1.,ao));ro=p+n*.006;rr=reflect(r,n);if(m==1){rr=normalize(rr+ball()*.25*R1());rr.y=abs(rr.y);}}
      if(b==0&&m==19){th*=f*(1.-k)*vec3(.40,.44,.46);hollow=true;o=p+r*.012;continue;}
    }
    if(b==2||rt.x+rt.y+rt.z<.002)break;
    b=1;hollow=false;th=rt;o=ro;r=rr;
  }
  // where was this point one picture ago?
  float cz=CZ,s=p0.x-bend(p0.z);
  vec2 now=proj(p0);vec3 p1=p0;float dn=dot(p0-ca,cw);
  cam(P.y);
  float adv=cz-CZ;if(adv<0.)adv+=LOOP;
  if(!own)p0.z+=adv;
  p0.x=s+bend(p0.z);
  // road that passes under the camera was behind it one picture ago: follow it only part of the way
  float dp=dot(p0-ca,cw),part=dp<dn*.4?clamp(dn*.6/(dn-dp),.01,1.):1.;
  vec2 v=(now-proj(mix(p1,p0,part)))/part*vec2(Z.y/Z.x,1)*.5;
  O=vec4(min(c,vec3(30.)),t0);O1=vec4(v,own?1.:0.,0);
}
#endif

#if PASS==1
// A: scene colour and distance, B: motion, C: the result so far
vec3 enc(vec3 c){return c/(1.+max(c.x,max(c.y,c.z)));}
vec3 dec(vec3 c){return c/max(1.-max(c.x,max(c.y,c.z)),.001);}
vec3 hist(vec2 u){ // sharp lookup into the picture before
  vec2 s=Z.xy,p=u*s,c=floor(p-.5)+.5,f=p-c;
  vec2 w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f),w=w1+w2;
  vec2 a=(c-1.)/s,b=(c+w2/w)/s,d=(c+2.)/s;
  vec3 r=textureLod(C,b,0.).xyz*w.x*w.y;float q=w.x*w.y;
  r+=textureLod(C,vec2(b.x,a.y),0.).xyz*w.x*w0.y+textureLod(C,vec2(b.x,d.y),0.).xyz*w.x*w3.y+textureLod(C,vec2(a.x,b.y),0.).xyz*w0.x*w.y+textureLod(C,vec2(d.x,b.y),0.).xyz*w3.x*w.y;
  q+=w.x*(w0.y+w3.y)+w.y*(w0.x+w3.x);
  return max(r/q,0.);}
void main(){
  vec2 u=gl_FragCoord.xy/Z.xy,R=floor(Z.xy*P.w),p=u*R-jit(P.z);
  ivec2 i=ivec2(floor(p));
  vec3 s=vec3(0),m=s,q=s,lo=vec3(9),hi=s;float w=0.,near=1e9;vec3 v=s;
  for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){
    ivec2 k=clamp(i+ivec2(x,y),ivec2(0),ivec2(R)-1);
    vec4 a=texelFetch(A,k,0);vec3 c=enc(a.xyz);vec2 d=vec2(k)+.5-p;
    float g=exp(-dot(d,d)*2.2/max(P.w*P.w,.3)*.6);
    s+=c*g;w+=g;m+=c;q+=c*c;lo=min(lo,c);hi=max(hi,c);
    if(a.w<near)near=a.w,v=texelFetch(B,k,0).xyz;
  }
  s/=w;m/=9.;q=sqrt(max(q/9.-m*m,0.));
  vec2 h=u-v.xy;
  float al=mix(v.z>.5?.06:.09,.16,clamp(length(v.xy*Z.xy)/30.,0.,1.));
  vec2 d=u*R-jit(P.z);d=fract(d)-.5;
  al*=mix(1.,exp(-dot(d,d)*4.)*1.4,.7);
  if(Z.w>0.||any(lessThan(h,vec2(0)))||any(greaterThan(h,vec2(1))))al=1.;
  vec3 o=hist(h);
  float e=v.z>.5?mix(4.,1.5,clamp(length(v.xy*Z.xy)/6.,0.,1.)):1.5; // the car hardly moves in the picture: trust the past more
  o=clamp(o,m-e*q,m+e*q);if(e<2.)o=clamp(o,lo,hi);
  O=vec4(mix(o,s,al),v.z);O1=vec4(v,near);
}
#endif

#if PASS==2
// A: blended picture (packed), B: motion
void main(){
  vec2 u=gl_FragCoord.xy/Z.xy;
  vec4 v=textureLod(B,u,0.);
  vec2 s=v.xy*Z.z/max(P.x-P.y,1e-4);
  float l=length(s*Z.xy);
  s*=min(1.,Z.x*.12/max(l,1.));l=min(l,Z.x*.12);
  vec3 c=vec3(0);float w=0.,j=ign(gl_FragCoord.xy+5.588238*mod(P.z,64.));
  int n=l<.7?1:int(clamp(l*.6,4.,20.));
  for(int i=0;i<n;i++){
    vec2 h=n<2?u:u+s*((float(i)+j)/float(n)-.5);
    vec4 a=textureLod(A,clamp(h,vec2(0),vec2(1)),0.);
    float g=abs(a.w-v.z)>.5||h!=clamp(h,0.,1.)?0.:1.;
    a.xyz=a.xyz/max(1.-max(a.x,max(a.y,a.z)),.12);
    c+=a.xyz*g;w+=g;
  }
  if(w<.5){c=textureLod(A,u,0.).xyz;c/=max(1.-max(c.x,max(c.y,c.z)),.12);w=1.;}
  O=vec4(c/w,v.z);
}
#endif

#if PASS==3
// A: finished light with smaller copies of itself
vec3 soft(vec2 u,float l){vec2 s=vec2(textureSize(A,int(l))),p=u*s-.5,f=fract(p);p-=f;
  vec2 a=f*f,b=a*f,w0=(1.-f)*(1.-f)*(1.-f)/6.,w3=b/6.,w1=(4.-6.*a+3.*b)/6.,w2=1.-w0-w1-w3,g=w0+w1,h=w2+w3;
  vec2 x=(p+w1/g-.5)/s,y=(p+1.5+w3/h)/s;
  return (textureLod(A,x,l).xyz*g.x+textureLod(A,vec2(y.x,x.y),l).xyz*h.x)*g.y+(textureLod(A,vec2(x.x,y.y),l).xyz*g.x+textureLod(A,y,l).xyz*h.x)*h.y;}
vec3 flare(vec2 u,vec2 l,vec3 c,float w){
  if(l.x>9.)return vec3(0);
  vec2 d=u-l;float r=length(d);
  vec3 o=c*(.006/(r*r+.004)+ .10*exp(-abs(d.y)*170.)*exp(-abs(d.x)*1.6)*vec3(.5,.8,1.6));
  for(float i=0.;i<5.;i++){float a=length(u+l*(i*.45-.5));
    o+=c*.010*smoothstep(.06+.05*i,.05+.045*i,a)*(vec3(.6)+.4*cos(i*2.+vec3(0,2,4)));}
  return o*w;}
void main(){
  vec2 u=gl_FragCoord.xy/Z.xy,e=(2.*gl_FragCoord.xy-Z.xy)/Z.y,k=u*2.-1.;
  vec4 a=textureLod(A,u,0.);vec3 c=a.xyz,g=vec3(0);
  if(a.w<.5){c=g;for(int i=0;i<4;i++)c+=textureLod(A,u+(vec2(i&1,i>>1)-.5)*1.2/Z.xy,0.).xyz*.25;} // the blurred background may be a touch softer
  for(float i=2.;i<8.;i++)g+=soft(u,i)*vec3(1.05,1.,.95);
  c+=g*.017;
  cam(P.x);
  float fr=-cw.z;
  for(float i=-1.;i<2.;i+=2.){
    if(fr>0.)c+=flare(e,proj(vec3(CX+bend(2.)+i*.71,.74,1.98)),vec3(.8,.9,1.1),fr*.22);
    else c+=flare(e,proj(vec3(CX+bend(-2.)+i*.75,.825,-2.25)),vec3(1.,.08,.03),-fr*.06);}
  c*=1.9*(1.-.25*dot(k,k));
  c=pow(clamp(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14),0.,1.),vec3(1./2.2));
  c+=(fract(sin(dot(gl_FragCoord.xy+mod(P.z,97.)*3.7,vec2(12.9898,78.233)))*43758.5453)-.5)*.022;
  O=vec4(c,1);
}
#endif
