// What the small program and the test version share: pictures, automatic resolution, music.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <GL/gl.h>
#include <mmsystem.h>
#include "packed.h"   // the picture code and the notes, packed into one lump
#include "unpack.h"
#include "../music/song.h"
extern unsigned char su_data[SONG_SIZE];
__declspec(dllexport) const DWORD NvOptimusEnablement=1;   // laptops: use the fast graphics card
__declspec(dllexport) const int AmdPowerXpressRequestHighPerformance=1;
#ifdef TEST
#define TEST_FUNCS F(void,glGetProgramiv,(GLuint,GLenum,GLint*)) F(void,glGetProgramInfoLog,(GLuint,GLsizei,GLsizei*,char*))
#else
#define TEST_FUNCS
#endif
#define FUNCS \
 F(GLuint,glCreateShaderProgramv,(GLenum,GLsizei,const char**)) F(void,glUseProgram,(GLuint)) \
 TEST_FUNCS \
 F(void,glUniform4f,(GLint,float,float,float,float)) F(void,glActiveTexture,(GLenum)) \
 F(void,glGenFramebuffers,(GLsizei,GLuint*)) F(void,glBindFramebuffer,(GLenum,GLuint)) \
 F(void,glFramebufferTexture2D,(GLenum,GLenum,GLenum,GLuint,GLint)) F(void,glDrawBuffers,(GLsizei,const GLenum*)) \
 F(void,glGenQueries,(GLsizei,GLuint*)) F(void,glBeginQuery,(GLenum,GLuint)) F(void,glEndQuery,(GLenum)) F(void,glGetQueryObjectuiv,(GLuint,GLenum,GLuint*)) \
 F(void,glGenerateMipmap,(GLenum)) F(BOOL,wglSwapIntervalEXT,(int))
#define F(r,n,a) r(APIENTRY*n)a;
static struct{FUNCS}gl;                                  // the modern part of OpenGL has to be asked for by name
#undef F
#define F(r,n,a) #n "\0"
static const char NAMES[]=FUNCS;
#undef F
#define SCENE_SCALE .75f
static int W,H;
static GLuint prog[4],tex[8],fbo[5];
static float frame;
static void fail(const char*m){MessageBoxA(0,m,"Drive",MB_ICONERROR);ExitProcess(1);}
static float scale;
static unsigned char text[TEXT_SIZE+9];           // eight empty places in front, for looking back; first the notes, then the picture code
static void unpack_all(void){
  static Coder c;c.in=packed;c.out=text+8;unpack(&c,TEXT_SIZE);
  for(int i=0;i<SONG_SIZE;i++)su_data[i]=text[8+i];}
// The team's name in the real font of the logo, Cambria, which comes with Windows. Spacing as in the splash screen: 0.3 of the size.
static void write_name(void){
  static const BITMAPINFO b={{sizeof(BITMAPINFOHEADER),2048,512,1,32}};void*px;HDC d=CreateCompatibleDC(0);
  SelectObject(d,CreateDIBSection(d,&b,0,&px,0,0));
  SelectObject(d,CreateFontA(-139,0,0,0,400,0,0,0,0,0,0,ANTIALIASED_QUALITY,0,"Cambria"));
  SetTextCharacterExtra(d,42);SetTextColor(d,0xffffff);SetBkColor(d,0);TextOutA(d,0,0,"MIDNIGHT  MACHINE",17);TextOutA(d,0,200,"MM KB 16E",9);GdiFlush();
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2048,512,0,GL_RGBA,GL_UNSIGNED_BYTE,px);gl.glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
}
static void init(void){
  if(!scale)scale=SCENE_SCALE;
  const char*name=NAMES;
  for(void**f=(void**)&gl;*name;name++){*f++=(void*)wglGetProcAddress(name);while(*name)name++;}
  if(!gl.glCreateShaderProgramv)fail("This needs a graphics card with OpenGL 4.3.");
  char head[]="#version 430\n#define PASS 0\n";
  for(int i=0;i<4;i++){
    const char*s[2]={head,(char*)text+8+SONG_SIZE};
    head[sizeof head-3]='0'+i;
    prog[i]=gl.glCreateShaderProgramv(0x8B30,2,s);
#ifdef TEST
    GLint ok;gl.glGetProgramiv(prog[i],0x8B82,&ok);
    if(!ok){static char log[8000];gl.glGetProgramInfoLog(prog[i],8000,0,log);fprintf(stderr,"pass %d\n%s\n",i,log);ExitProcess(1);}
#endif
  }
  // 0,1 scene  2,3 blended picture (now and before)  4 motion  5 finished light
  glGenTextures(7,tex);gl.glActiveTexture(0x84C3);glBindTexture(GL_TEXTURE_2D,tex[6]);write_name();gl.glActiveTexture(0x84C0);gl.glGenFramebuffers(4,fbo);
  for(int i=0;i<6;i++){
    int w=i<2?(int)(W*scale):W,h=i<2?(int)(H*scale):H,exact=i<2||i==4;
    glBindTexture(GL_TEXTURE_2D,tex[i]);
    glTexImage2D(GL_TEXTURE_2D,0,0x881A,w,h,0,GL_RGBA,GL_FLOAT,0);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i==5?GL_LINEAR_MIPMAP_LINEAR:exact?GL_NEAREST:GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,exact?GL_NEAREST:GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    if(i==5)gl.glGenerateMipmap(GL_TEXTURE_2D);
  }
  static const int col[4][2]={{0,1},{2,4},{3,4},{5,-1}};
  GLenum two[2]={0x8CE0,0x8CE1};
  for(int i=0;i<4;i++){gl.glBindFramebuffer(0x8D40,fbo[i]);
    for(int k=0;k<2;k++)if(col[i][k]>=0)gl.glFramebufferTexture2D(0x8D40,0x8CE0+k,GL_TEXTURE_2D,tex[col[i][k]],0);
    gl.glDrawBuffers(col[i][1]<0?1:2,two);}
}
static void bind(int unit,GLuint t){gl.glActiveTexture(0x84C0+unit);glBindTexture(GL_TEXTURE_2D,t);}
static void pass(int i,GLuint target,int w,int h,float t,float tp,float extra){
  gl.glBindFramebuffer(0x8D40,target);glViewport(0,0,w,h);gl.glUseProgram(prog[i]);
  gl.glUniform4f(0,t,tp,frame,scale);gl.glUniform4f(1,(float)W,(float)H,1.f/65,extra);
  glRects(-1,-1,1,1);
}
// Keeps the graphics card's time per picture near the goal by making the scene coarser or finer.
#define GOAL_MS 12.5f
static void steer(float most){
  static GLuint clock[4];static int n;
  if(!n)gl.glGenQueries(4,clock);
  if(n>3){GLuint ns,done;gl.glGetQueryObjectuiv(clock[n&3],0x8867,&done);
    if(done){gl.glGetQueryObjectuiv(clock[n&3],0x8866,&ns);
      float k=GOAL_MS/(ns*1e-6f);k=k<.9f?.9f:k>1.1f?1.1f:k;        // time grows with the square of the scale
      scale*=1+(k-1)*(k<1?.3f:.06f);
      if(scale>most)scale=most;if(scale<.35f)scale=.35f;}}
  gl.glBeginQuery(0x88BF,clock[n++&3]);
}
static void draw(float t,float tp,GLuint target,float since){ // since: seconds from the start, for the opening
  int odd=(int)frame&1;
  pass(0,fbo[0],(int)(W*scale),(int)(H*scale),t,tp,0);
  bind(0,tex[0]);bind(1,tex[1]);bind(2,tex[2+!odd]);
  pass(1,fbo[1+odd],W,H,t,tp,frame==0);
  bind(0,tex[2+odd]);bind(1,tex[4]);
  pass(2,fbo[3],W,H,t,tp,0);
  bind(0,tex[5]);gl.glGenerateMipmap(GL_TEXTURE_2D);
  pass(3,target,W,H,t,tp,since);
  if(++frame>=4098)frame=2; // stay small so it can run forever; even, because pictures alternate, and not 0, which means a fresh start
}
// ---- music: calculated by the synth while the scene already runs. The song is rendered twice in a row; the second
// round, which starts with the echoes of the first, then repeats forever.
static float sound[SU_BUFFER_LENGTH];
static HWAVEOUT wave;static WAVEHDR part[2];
static DWORD WINAPI compose(void*x){(void)x;su_render_song(sound);return 0;}
// Before the start the program draws behind a black screen, so that the graphics card is at full speed and the resolution
// has settled when the logo moves. Ready after a second and a half and with a lead of four seconds of music.
static int ready(void){static int n;return ++n>90&&(sound[44100*2*4]||n>900);}
static int play(void){
  WAVEFORMATEX f={3,2,44100,44100*8,8,32,0};                          // 3 = floating point
  if(waveOutOpen(&wave,WAVE_MAPPER,&f,0,0,CALLBACK_NULL))return 0;       // no sound device: run without
  for(int i=0;i<2;i++){part[i].lpData=(char*)(sound+i*SU_BUFFER_LENGTH/2);part[i].dwBufferLength=sizeof sound/2;
    if(i)part[i].dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP,part[i].dwLoops=~0u;
    waveOutPrepareHeader(wave,part+i,sizeof(WAVEHDR));waveOutWrite(wave,part+i,sizeof(WAVEHDR));}
  return 1;}
static double heard(void){ // seconds of music played so far; the device's own counter overflows after some hours
  static DWORD last;static double all;MMTIME m={TIME_SAMPLES};
  if(waveOutGetPosition(wave,&m,sizeof m))return -1;
  double unit=m.wType==TIME_BYTES?8:1;all+=(DWORD)(m.u.sample-last)/unit;last=m.u.sample;return all/44100;}
