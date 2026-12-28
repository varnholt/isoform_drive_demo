#version 430
uniform vec4 P; // time, width, height, pass
out vec4 O;
float T;uint S;
// CAR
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
    if(m==22)a=vec3(0.),ro=0.,f0=.8;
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
