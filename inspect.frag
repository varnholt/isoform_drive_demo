#version 430
uniform vec4 P; // time, width, height, pass
out vec4 O;
float T;uint S;
int M;       // material: 0 concrete 1 road 2 paint 3 glass 4 tyre 5 rim 6 lamp 7 tail 8 head 9 sign 10 metal
float CZ;    // car z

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
const float ROOF[13]=float[](.88,.975,1.075,1.19,1.28,1.32,1.325,1.265,1.12,.95,.78,.6,.4);
const float DECK[13]=float[](.95,.985,.95,.90,.88,.88,.88,.89,.92,.93,.83,.70,.52);
const float SHOULDER[13]=float[](.88,.95,.99,1.005,.95,.90,.88,.875,.89,.945,.915,.77,.56);
#define CURVE(A,z) curve(A[I-1],A[I],A[I+1],A[I+2],f)
float curve(float a,float b,float c,float d,float f){return b+.5*f*(c-a+f*(2.*a-5.*b+4.*c-d+f*(3.*(b-c)+d-a)));}
float rhomb(vec2 p,vec2 r){p=abs(p)/r;return p.x+p.y-1.;}

float car(vec3 p){           // origin on the road under the middle, +z is forward
  p.x=abs(p.x);
  float z=p.z,x=p.x,y=p.y,d=1e9,e,f=clamp((z+2.4)/.4,1.,10.99);
  int I=int(f),m=2;f=clamp((z+2.4)/.4,.5,11.5)-float(I);
  float arch=exp(-pow(abs(z)-1.36,2.)*5.),
    top=mix(CURVE(DECK,z),CURVE(SHOULDER,z),smoothstep(.3,.78,x)),
    up=max(y-.6,0.),low=max(.52-y,0.),
    wid=.945+.05*arch-.9*up*up-.30*low*(1.-arch)-.05*max(z-1.5,0.),
    tail=-z-2.34+.16*x*x+.10*max(.62-y,0.)-.05*smoothstep(.8,.97,y)+.03,
    nose=z-2.38+.52*x*x+.35*max(y-.45,0.);
  e=smx(smx(y-top,x-wid,.13),smx(smx(tail,nose,.01),.17-y,.05),.12);
  // cabin: leaning sides, narrowing towards the tail; it stops inside the body
  float c=smx(y-CURVE(ROOF,z)+.10*x*x,(x-.80+.05*z*z*step(z,0.)+.10*max(z-.2,0.)+.60*(y-.88))*.86,.13);
  c=max(max(c,.75-y),abs(z)-2.);
  float b=-smx(-e,-c,.025);
  if(c<e)m=3;
  // details that follow the surface: only their colour changes
  if(z<-1.8&&c>e){
    float k=min(rhomb(vec2(x-.75,y-.825),vec2(.185,.062)),rhomb(vec2(x-.41,y-.83),vec2(.155,.048)));
    if(k<0.)m=k<-.22?7:3;
    if(y<.53-.6*max(x-.78,0.))m=4;
  }
  if(z>1.4){
    vec2 h=vec2(x-.71,z-1.93);h=vec2(dot(h,vec2(.42,-.907)),dot(h,vec2(.907,.42)));
    float k=rhomb(h,vec2(.34,.10));
    if(k<0.&&y>.5)m=abs(h.y+.012)<.014&&h.x>-.2&&h.x<.2?8:3;
    if(z>1.95&&y<.40-.10*smoothstep(.45,.15,x)-.25*max(x-.75,0.))m=4;
    if(x<.27&&abs(z-1.55-.25*x*x)<.05)m=4;
  }
  if(x>.7){
    if(abs(y-.625+.06*(z-.7))<.016&&abs(z-.72)<.27)m=4;                  // blade behind the front wheel
    e=y-.49+.42*(z+.88);
    if(abs(e)<.045*smoothstep(-.52,-1.15,z)&&abs(z+.86)<.29)m=4,b+=.03;     // intake before the rear wheel
    if(abs(z)<1.&&y<.255)m=4;                                            // sill
  }
  // door gaps
  if(x>.6&&y>.25&&m==2)b+=.008*smoothstep(.010,.0,min(abs(z-.80+.12*(y-.5)),abs(z+.62-.25*(y-.6)*(y-.6))));
  // wheel arches, mouth and the hollow of the diffuser
  vec3 w=vec3(x-.86,y-.36,abs(z)-1.39);
  float r=length(w.yz);
  b=smx(b,.395-r-step(x,.5),.02);
  b=smx(b,-bx(p-vec3(.45,.285,2.3),vec3(.3,.05,.3)),.03);
  b=smx(b,-bx(p-vec3(0,.23,-2.3),vec3(.80,.09,.22)),.03);
  U(d,b*.7,m);
  // diffuser fins, front lip, plate, mirrors
  U(d,bx(vec3(abs(x-.4)-.19,y-.24,z+2.17),vec3(.008,.10,.12)),4);
  U(d,bx(p-vec3(0,.15,2.12-.45*x*x),vec3(.93,.012,.24))*.8,4);
  U(d,bx(p-vec3(0,.43,-2.31),vec3(.26,.055,.012)),12);
  U(d,(length((p-vec3(1.03,.985,.55))*vec3(1,1.8,1.35))-.125)*.55,2);
  U(d,bx(p-vec3(.92,.91,.55),vec3(.08,.012,.03)),4);
  // racing parts: rear wing with end plates and struts, fins beside the front bumper
  e=bx(p-vec3(0,1.215-.03*x*x+.10*(z+2.42),-2.42),vec3(1.0,.008,.15))-.008;
  e=min(e,bx(p-vec3(1.02,1.19,-2.42),vec3(.008,.10,.19))-.004);
  e=min(e,bx(p-vec3(.39,1.10,-2.28+.5*(y-1.1)),vec3(.012,.13,.05)));
  U(d,e*.9,4);
  U(d,bx(vec3(x-.93+.3*max(z-1.95,0.),abs(y-.42+.12*(z-1.95))-.05,z-1.97),vec3(.07,.006,.13))*.9,4);
  // wheels
  e=smx(r-.36,abs(w.x)-.125,.04);
  U(d,max(e,-max(r-.285,.04-w.x)),4);
  float a=mod(atan(w.z,w.y)+CZ/.36,1.2566)-.6283;
  a=abs(a)-.17*smoothstep(.05,.27,r);                                    // five split spokes
  e=max(max(abs(r*sin(a))-.013-.02*(.28-r),r-.285),abs(w.x-.05-.09*r)-.016);
  e=min(e,max(r-.05,abs(w.x-.06)-.02));
  U(d,min(e,max(abs(r-.28)-.010,abs(w.x-.04)-.08)),5);
  U(d,max(r-.2,abs(w.x-.0)-.012),10);                                     // brake disc
  return d;
}

float map(vec3 p){
  M=0;
  p.x-=bend(p.z);
  vec3 q=vec3(abs(p.x),p.yz);
  float d=5.-p.y,e,z;
  U(d,14.-q.x,0);
  U(d,13.86+.012*sin(p.z*9.)+.05*noise(p.zy*vec2(.9,.35))-q.x+9.*step(3.9,p.y),11);
  U(d,bx(vec3(q.x-14.,p.y-3.95,0),vec3(.22,.05,1.)),10);
  U(d,bx(vec3(q.x-14.,p.y,0),vec3(.75,.16,1.))-.02,0);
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
  U(d,bx(vec3(q.x-14.,p.y-2.5,z),vec3(.09,.2,.4)),9);
  q=p-vec3(1.95,0,CZ);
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
    if(m==4)a=vec3(.015),ro=.5;
    if(m==5)a=vec3(.05),ro=.2,f0=.3;
    if(m==10)a=vec3(.28),ro=.35,f0=.35;
    if(m==12)a=vec3(.7);
    vec3 em=vec3(0);
    if(m==6)em=WARM*22.;
    if(m==7)em=vec3(4.2,.05,.03)*(.35+1.6*smoothstep(.022,.008,abs(q.y-.828)));
    if(m==8)em=vec3(9.,10.,12.);
    if(m==9){em=vec3(.05,1.5,.45);vec2 u=vec2(abs(mod(p.z,45.)-12.),q.y-2.5);
      if(u.x<.26&&abs(u.y)<.05||u.x<.07&&u.y>.0&&u.y<.2)em=vec3(2.);}
    if(m>5&&m<10){if(spec||m>6)col+=th*min(em,cap);break;}
    // glossy or diffuse bounce
    float F=f0+(1.-f0)*pow(1.-max(dot(n,-r),0.),5.)*(1.-ro);
    o=p+n*.004;
    float u=6.2832*R(),z=2.*R()-1.;
    vec3 s=vec3(sqrt(1.-z*z)*vec2(cos(u),sin(u)),z);
    if(R()<F){r=normalize(reflect(r,n)+s*ro*ro*R());if(dot(r,n)<0.)r=reflect(r,n);
      if(m==5||m==10)th*=a+.4;
      spec=true;if(ro>.3)cap=5.;}
    else{
      th*=a;
      // one random lamp
      float zc=floor(p.z/5.)+floor(R()*7.)-3.;
      vec3 l=vec3((R()<.5?-1.:1.)*(2.45+(R()<.5?-1.15:1.15))+(R()-.5)*.48,4.92,zc*5.+2.5+(R()-.5)*1.24);l.x+=bend(l.z);
      vec3 v=l-o;float d2=dot(v,v),L=sqrt(d2);v/=L;
      float c=max(dot(n,v),0.)*max(v.y,0.);
      if(c>0.&&march(o,v,L-.05)>L-.06)col+=th*WARM*22.*c/d2*(.37*28./3.1416);
      // headlight beams on the road, no shadow test needed ahead of the car
      v=q-vec3(1.95,.6,CZ+2.2);
      if(v.z>0.){c=length(v);col+=th*vec3(9.,10.,12.)*3.*smoothstep(.55,.0,length(v.xy/vec2(1.6,1.)+vec2(0,.06*c))/c)*max(dot(n,-v/c),0.)/(1.+c*c)*2.;}
      r=normalize(n+s*.999);spec=false;}
  }
  return col;}

vec3 ca,cu,cv,cw;float fo;
vec2 proj(vec3 p){p-=ca;float z=dot(p,cw);return z>0.?vec2(dot(p,cu),dot(p,cv))/z*fo:vec2(99);}
void cam(float t){
  float s=floor(t/4.),k=fract(t/4.);
  CZ=t*62.;
  vec3 c=vec3(1.95,0,CZ),a,b;
  if(s<1.)a=vec3(-9.,.75,0),b=vec3(0,.68,0),fo=3.3;else if(s<2.)a=vec3(-1.9,1.05,-8.),b=vec3(0,.62,0),fo=3.6;
  else if(s<3.)a=vec3(-4.2,1.15,6.5),b=vec3(0,.6,0),fo=3.;else a=vec3(-4.2,1.9,-6.),b=vec3(0,.6,0),fo=2.9;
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
  T=P.x;
  cam(T);
  // thin lens
  float fd=length(vec3(1.95+bend(CZ),.7,CZ)-ca)-1.2;
  float an=6.2832*R(),ra=sqrt(R())*.012;
  vec3 r=normalize(cu*u.x+cv*u.y+cw*fo),fp=ca+r*fd/dot(r,cw);
  vec3 o=ca+(cu*cos(an)+cv*sin(an))*ra;
  vec3 c=min(trace(o,normalize(fp-o)),vec3(12.));
  float fr=dot(cw,vec3(0,0,-1)); // facing the car's nose
  for(float i=-1.;i<2.;i+=2.){
    float bx0=bend(CZ+2.);
    if(fr>0.)c+=flare(u,proj(vec3(1.95+bx0+i*.71,.74,CZ+1.98)),vec3(.8,.9,1.1),0.);
    else c+=flare(u,proj(vec3(1.95+bend(CZ-2.)+i*.75,.825,CZ-2.25)),vec3(1.,.08,.03),0.);}
  O=vec4(c,1);}
