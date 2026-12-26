// Autobahn: runs the scene in real time.
//   autobahn.exe                full screen, Esc closes it
//   autobahn.exe window         1280x720 window
//   autobahn.exe window silent  the same without music
//   autobahn.exe song FILE      only calculates the music, writes it as raw 32-bit floats
//   autobahn.exe film T0 T1 FPS W H FILE   writes raw RGB pictures and prints the time per picture
// Built with -DTINY it only knows full screen, and does without the standard library.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <GL/gl.h>
#include <mmsystem.h>
#ifdef TINY
int _fltused;
#define fabs __builtin_fabs
#else
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif
#include "shader.h"
#include "../music/song.h"
__declspec(dllexport) DWORD NvOptimusEnablement=1;   // laptops: use the fast graphics card
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance=1;
#define F(r,n,a) typedef r(APIENTRY*T_##n)a;static T_##n n;
#define FUNCS \
 F(GLuint,glCreateShaderProgramv,(GLenum,GLsizei,const char**)) F(void,glUseProgram,(GLuint)) \
 F(void,glGetProgramiv,(GLuint,GLenum,GLint*)) F(void,glGetProgramInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
 F(void,glUniform4f,(GLint,float,float,float,float)) F(void,glActiveTexture,(GLenum)) \
 F(void,glGenFramebuffers,(GLsizei,GLuint*)) F(void,glBindFramebuffer,(GLenum,GLuint)) \
 F(void,glFramebufferTexture2D,(GLenum,GLenum,GLenum,GLuint,GLint)) F(void,glDrawBuffers,(GLsizei,const GLenum*)) \
 F(void,glGenQueries,(GLsizei,GLuint*)) F(void,glBeginQuery,(GLenum,GLuint)) F(void,glEndQuery,(GLenum)) F(void,glGetQueryObjectuiv,(GLuint,GLenum,GLuint*)) \
 F(void,glGenerateMipmap,(GLenum)) F(BOOL,wglSwapIntervalEXT,(int))
FUNCS
#undef F
#define SCENE_SCALE .75f
static int W,H;
static GLuint prog[4],tex[8],fbo[5];
static float frame;
static void fail(const char*m){MessageBoxA(0,m,"Autobahn",MB_ICONERROR);ExitProcess(1);}
static float scale=SCENE_SCALE;
static void init(void){
#define F(r,n,a) n=(T_##n)wglGetProcAddress(#n);
  FUNCS
#undef F
  if(!glCreateShaderProgramv)fail("This needs a graphics card with OpenGL 4.3.");
  static char head[]="#version 430\n#define PASS 0\n";
  for(int i=0;i<4;i++){
    const char*s[2]={head,SRC};GLint ok;
    head[sizeof head-3]='0'+i;
    prog[i]=glCreateShaderProgramv(0x8B30,2,s);
    glGetProgramiv(prog[i],0x8B82,&ok);
    if(!ok){static char log[8000];glGetProgramInfoLog(prog[i],8000,0,log);
#ifndef TINY
      fprintf(stderr,"pass %d\n%s\n",i,log);
#endif
      fail(log);}
  }
  // 0,1 scene  2,3 blended picture (now and before)  4 motion  5 finished light
  glGenTextures(6,tex);glGenFramebuffers(4,fbo);
  for(int i=0;i<6;i++){
    int w=i<2?(int)(W*scale):W,h=i<2?(int)(H*scale):H,exact=i<2||i==4;
    glBindTexture(GL_TEXTURE_2D,tex[i]);
    glTexImage2D(GL_TEXTURE_2D,0,0x881A,w,h,0,GL_RGBA,GL_FLOAT,0);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i==5?GL_LINEAR_MIPMAP_LINEAR:exact?GL_NEAREST:GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,exact?GL_NEAREST:GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    if(i==5)glGenerateMipmap(GL_TEXTURE_2D);
  }
  static const int col[4][2]={{0,1},{2,4},{3,4},{5,-1}};
  GLenum two[2]={0x8CE0,0x8CE1};
  for(int i=0;i<4;i++){glBindFramebuffer(0x8D40,fbo[i]);
    for(int k=0;k<2;k++)if(col[i][k]>=0)glFramebufferTexture2D(0x8D40,0x8CE0+k,GL_TEXTURE_2D,tex[col[i][k]],0);
    glDrawBuffers(col[i][1]<0?1:2,two);}
}
static void bind(int unit,GLuint t){glActiveTexture(0x84C0+unit);glBindTexture(GL_TEXTURE_2D,t);}
static void pass(int i,GLuint target,int w,int h,float t,float tp,int reset){
  glBindFramebuffer(0x8D40,target);glViewport(0,0,w,h);glUseProgram(prog[i]);
  glUniform4f(0,t,tp,frame,scale);glUniform4f(1,(float)W,(float)H,1.f/65,(float)reset);
  glRects(-1,-1,1,1);
}
// Keeps the graphics card's time per picture near the goal by making the scene coarser or finer.
#define GOAL_MS 12.5f
static void steer(float most){
  static GLuint clock[4];static int n;
  if(!n)glGenQueries(4,clock);
  if(n>3){GLuint ns,done;glGetQueryObjectuiv(clock[n&3],0x8867,&done);
    if(done){glGetQueryObjectuiv(clock[n&3],0x8866,&ns);
      float k=GOAL_MS/(ns*1e-6f);k=k<.9f?.9f:k>1.1f?1.1f:k;        // time grows with the square of the scale
      scale*=1+(k-1)*(k<1?.3f:.06f);
      if(scale>most)scale=most;if(scale<.35f)scale=.35f;}}
  glBeginQuery(0x88BF,clock[n++&3]);
}
static void draw(float t,float tp,GLuint target){
  int odd=(int)frame&1;
  pass(0,fbo[0],(int)(W*scale),(int)(H*scale),t,tp,0);
  bind(0,tex[0]);bind(1,tex[1]);bind(2,tex[2+!odd]);
  pass(1,fbo[1+odd],W,H,t,tp,frame==0);
  bind(0,tex[2+odd]);bind(1,tex[4]);
  pass(2,fbo[3],W,H,t,tp,0);
  bind(0,tex[5]);glGenerateMipmap(GL_TEXTURE_2D);
  pass(3,target,W,H,t,tp,0);
  if(++frame>=4098)frame=2; // stay small so it can run forever; even, because pictures alternate, and not 0, which means a fresh start
}
// ---- music: calculated by the synth while the scene already runs. The song is rendered twice in a row; the second
// round, which starts with the echoes of the first, then repeats forever.
static float sound[SU_BUFFER_LENGTH];
static HWAVEOUT wave;static WAVEHDR part[2];
static DWORD WINAPI compose(void*x){(void)x;su_render_song(sound);return 0;}
static int play(void){
  WAVEFORMATEX f={3,2,44100,44100*8,8,32,0};                          // 3 = floating point
  for(int i=0;i<400&&!sound[44100*2*4];i++)Sleep(5);                     // a lead of four seconds is plenty
  if(waveOutOpen(&wave,WAVE_MAPPER,&f,0,0,CALLBACK_NULL))return 0;       // no sound device: run without
  for(int i=0;i<2;i++){part[i].lpData=(char*)(sound+i*SU_BUFFER_LENGTH/2);part[i].dwBufferLength=sizeof sound/2;
    if(i)part[i].dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP,part[i].dwLoops=~0u;
    waveOutPrepareHeader(wave,part+i,sizeof(WAVEHDR));waveOutWrite(wave,part+i,sizeof(WAVEHDR));}
  return 1;}
static double heard(void){ // seconds of music played so far; the device's own counter overflows after some hours
  static DWORD last;static double all;MMTIME m={TIME_SAMPLES};
  if(waveOutGetPosition(wave,&m,sizeof m))return -1;
  double unit=m.wType==TIME_BYTES?8:1;all+=(DWORD)(m.u.sample-last)/unit;last=m.u.sample;return all/44100;}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
  if(m==WM_CLOSE||m==WM_DESTROY||(m==WM_KEYDOWN&&a==VK_ESCAPE)){PostQuitMessage(0);return 0;}
  if(m==WM_SETCURSOR&&LOWORD(b)==HTCLIENT&&(GetWindowLong(w,GWL_STYLE)&WS_POPUP)){SetCursor(0);return 1;}
  return DefWindowProcA(w,m,a,b);
}
#ifdef TINY
void start(void){
  int win=0,film=0,music;
  CreateThread(0,1<<20,compose,0,0,0);
  SetProcessDPIAware();
  W=GetSystemMetrics(SM_CXSCREEN);H=GetSystemMetrics(SM_CYSCREEN);
#else
int main(int n,char**v){
  int film=n>7&&!strcmp(v[1],"film"),win=n>1&&!film,quiet=n>2&&!strcmp(v[2],"silent"),music=0;
  if(n>2&&!strcmp(v[1],"song")){LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);compose(0);QueryPerformanceCounter(&b);
    fprintf(stderr,"128 s of music in %.1f s\n",(double)(b.QuadPart-a.QuadPart)/f.QuadPart);
    FILE*o=fopen(v[2],"wb");fwrite(sound,sizeof sound,1,o);fclose(o);return 0;}
  if(!film&&!quiet)CreateThread(0,1<<20,compose,0,0,0);
  SetProcessDPIAware();
  W=GetSystemMetrics(SM_CXSCREEN);H=GetSystemMetrics(SM_CYSCREEN);
  if(win)W=1280,H=720;
  if(film)W=atoi(v[5]),H=atoi(v[6]);
  // scale is the finest scene resolution; steer() goes lower where a picture would take too long
  if(getenv("SCALE"))scale=(float)atof(getenv("SCALE"));
#endif
  WNDCLASSA c={CS_OWNDC,proc,0,0,GetModuleHandleA(0),0,LoadCursorA(0,(LPCSTR)IDC_ARROW),0,0,"a"};RegisterClassA(&c);
  DWORD st=win?WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX:WS_POPUP;RECT r={0,0,W,H};AdjustWindowRect(&r,st,0);
  HWND w=CreateWindowA("a","Autobahn",st|(film?0:WS_VISIBLE),win?80:0,win?60:0,r.right-r.left,r.bottom-r.top,0,0,c.hInstance,0);
  HDC dc=GetDC(w);PIXELFORMATDESCRIPTOR p={sizeof p,1,PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER,PFD_TYPE_RGBA,32};
  SetPixelFormat(dc,ChoosePixelFormat(dc,&p),&p);wglMakeCurrent(dc,wglCreateContext(dc));
  init();
  LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);
#ifndef TINY
  if(film){
    fprintf(stderr,"%s\n",glGetString(GL_RENDERER));
    float t0=(float)atof(v[2]),t1=(float)atof(v[3]),fps=(float)atof(v[4]);
    FILE*o=strcmp(v[7],"-")?fopen(v[7],"wb"):0;unsigned char*px=malloc(W*H*3);
    GLuint tt,ff;glGenTextures(1,&tt);bind(0,tt);glTexImage2D(GL_TEXTURE_2D,0,0x8058,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
    glGenFramebuffers(1,&ff);glBindFramebuffer(0x8D40,ff);glFramebufferTexture2D(0x8D40,0x8CE0,GL_TEXTURE_2D,tt,0);
    double sum=0,top=0;int cnt=0,warm=16,k,all=(int)((t1-t0)*fps+.5);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    for(k=-warm;k<all;k++){
      float t=t0+k/fps;if(t0<1)t+=32; // the scene repeats every 32 s
      glFinish();QueryPerformanceCounter(&a);
      if(!getenv("SCALE"))steer(SCENE_SCALE);
      draw(t,t-1/fps,ff);if(!getenv("SCALE"))glEndQuery(0x88BF);glFinish();QueryPerformanceCounter(&b);
      double ms=(b.QuadPart-a.QuadPart)*1e3/f.QuadPart;
      if(k>=0){sum+=ms;cnt++;if(ms>top)top=ms;if(getenv("EACH"))fprintf(stderr,"%.2f %.1f %.3f\n",t0+k/fps,ms,scale);
        if(o){glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,px);for(int y=H;y--;)fwrite(px+y*W*3,3,W,o);}}
    }
    fprintf(stderr,"%d pictures %dx%d, average %.1f ms, slowest %.1f ms\n",cnt,W,H,sum/cnt,top);
    if(o)fclose(o);return 0;
  }
#endif
  if(wglSwapIntervalEXT)wglSwapIntervalEXT(0); // the driver's own wait sometimes hangs for seconds on laptops with two graphics chips
  draw(32,32-1/60.f,0);glFinish();frame=0;                                // get the driver warmed up before the music starts
#ifdef TINY
  music=play();
#else
  if(!quiet)music=play();
  double mark=0,worst=0;int cnt=0;
#endif
  QueryPerformanceCounter(&a);double t=0,tp;MSG m;
  for(;;){
    while(PeekMessageA(&m,0,0,0,1)){if(m.message==WM_QUIT)ExitProcess(0);DispatchMessageA(&m);}
    QueryPerformanceCounter(&b);
    double dt=(double)(b.QuadPart-a.QuadPart)/f.QuadPart,h;a=b;
    tp=t;t+=dt;
    if(music&&(h=heard())>=0){                                            // follow the sound: gently, never backwards
      double e=h-t;if(fabs(e)>.25)t=h>tp?h:tp;else t+=e*.05;
#ifndef TINY
      if(fabs(e)>worst)worst=fabs(e);
#endif
      if(t<tp+1e-4)t=tp+1e-4;}
    double k=(int)(t/32)*32-32;                                            // the scene repeats every 16 s: keep numbers small
    steer(SCENE_SCALE);draw((float)(t-k),(float)(tp-k),0);glEndQuery(0x88BF);
    SwapBuffers(dc);DwmFlush(); // Windows sets the pace: one picture per screen refresh
#ifndef TINY
    cnt++;if(t-mark>=1){char s[96];sprintf(s,"Autobahn - %.0f pictures per second%s",cnt/(t-mark),getenv("SYNC")?"":"");
      if(getenv("SYNC"))sprintf(s+strlen(s),", music %.2f s, off by up to %.0f ms",music?heard():0,worst*1e3);
      SetWindowTextA(w,s);mark=t;cnt=0;worst=0;}
#endif
  }
}
