// The test version of the program.
//   autobahn.exe                full screen, Esc closes it
//   autobahn.exe window         1280x720 window
//   autobahn.exe window silent  the same without music
//   TRACE=FILE autobahn.exe     writes the timing of the first 900 pictures to FILE
//   autobahn.exe song FILE      only calculates the music, writes it as raw 32-bit floats
//   autobahn.exe film T0 T1 FPS W H FILE   writes raw RGB pictures (FILE can be stdout) and prints the time per picture
#include <math.h>
#include <stdio.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#define TEST
#include "core.h"
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
  if(m==WM_CLOSE||m==WM_DESTROY||(m==WM_KEYDOWN&&a==VK_ESCAPE)){PostQuitMessage(0);return 0;}
  if(m==WM_SETCURSOR&&LOWORD(b)==HTCLIENT&&(GetWindowLong(w,GWL_STYLE)&WS_POPUP)){SetCursor(0);return 1;}
  return DefWindowProcA(w,m,a,b);
}
int main(int n,char**v){
  int film=n>7&&!strcmp(v[1],"film"),win=n>1&&!film,quiet=n>2&&!strcmp(v[2],"silent"),music=0;
  unpack_all();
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
  WNDCLASSA c={CS_OWNDC,proc,0,0,GetModuleHandleA(0),0,LoadCursorA(0,(LPCSTR)IDC_ARROW),0,0,"a"};RegisterClassA(&c);
  DWORD st=win?WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX:WS_POPUP;RECT r={0,0,W,H};AdjustWindowRect(&r,st,0);
  HWND w=CreateWindowA("a","Autobahn",st|(film?0:WS_VISIBLE),win?80:0,win?60:0,r.right-r.left,r.bottom-r.top,0,0,c.hInstance,0);
  HDC dc=GetDC(w);PIXELFORMATDESCRIPTOR p={sizeof p,1,PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER,PFD_TYPE_RGBA,32};
  SetPixelFormat(dc,ChoosePixelFormat(dc,&p),&p);wglMakeCurrent(dc,wglCreateContext(dc));
  init();
  LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);
  if(film){
    fprintf(stderr,"%s\n",glGetString(GL_RENDERER));
    float t0=(float)atof(v[2]),t1=(float)atof(v[3]),fps=(float)atof(v[4]);
    FILE*o=!strcmp(v[7],"stdout")?_setmode(1,0x8000),stdout:strcmp(v[7],"-")?fopen(v[7],"wb"):0;unsigned char*px=malloc(W*H*3);
    GLuint tt,ff;glGenTextures(1,&tt);bind(0,tt);glTexImage2D(GL_TEXTURE_2D,0,0x8058,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
    gl.glGenFramebuffers(1,&ff);gl.glBindFramebuffer(0x8D40,ff);gl.glFramebufferTexture2D(0x8D40,0x8CE0,GL_TEXTURE_2D,tt,0);
    double sum=0,top=0;int cnt=0,warm=16,k,all=(int)((t1-t0)*fps+.5);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    for(k=-warm;k<all;k++){
      float t=t0+k/fps;if(t0<1)t+=32; // the scene repeats every 32 s
      glFinish();QueryPerformanceCounter(&a);
      if(!getenv("SCALE"))steer(SCENE_SCALE);
      draw(t,t-1/fps,ff,getenv("INTRO")?t0+k/fps:99);if(!getenv("SCALE"))gl.glEndQuery(0x88BF);glFinish();QueryPerformanceCounter(&b);
      double ms=(b.QuadPart-a.QuadPart)*1e3/f.QuadPart;
      if(k>=0){sum+=ms;cnt++;if(ms>top)top=ms;if(getenv("EACH"))fprintf(stderr,"%.2f %.1f %.3f\n",t0+k/fps,ms,scale);
        if(o){glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,px);for(int y=H;y--;)fwrite(px+y*W*3,3,W,o);}}
    }
    fprintf(stderr,"%d pictures %dx%d, average %.1f ms, slowest %.1f ms\n",cnt,W,H,sum/cnt,top);
    if(o)fclose(o);return 0;
  }
  if(gl.wglSwapIntervalEXT)gl.wglSwapIntervalEXT(0); // the driver's own wait sometimes hangs for seconds on laptops with two graphics chips
  int started=0;
  double mark=0,worst=0;int cnt=0;
  QueryPerformanceCounter(&a);double t=0,tp;MSG m;
  for(;;){
    while(PeekMessageA(&m,0,0,0,1)){if(m.message==WM_QUIT)ExitProcess(0);DispatchMessageA(&m);}
    QueryPerformanceCounter(&b);
    double dt=(double)(b.QuadPart-a.QuadPart)/f.QuadPart,h;a=b;
    tp=t;t+=dt;
    if(!started){t=tp=0;if(quiet||ready()){started=1;if(!quiet)music=play();QueryPerformanceCounter(&a);}}
    if(music&&(h=heard())>=0){                                            // follow the sound: gently, never backwards
      double e=h-t;if(fabs(e)>.25)t=h>tp?h:tp;else t+=e*.05;
      if(fabs(e)>worst)worst=fabs(e);
      if(t<tp+1e-4)t=tp+1e-4;}
    double k=(int)(t/32)*32-32;                                            // the scene repeats every 16 s: keep numbers small
    steer(SCENE_SCALE);draw((float)(t-k),(float)(tp-k),0,(float)t);gl.glEndQuery(0x88BF);
    LARGE_INTEGER c1;QueryPerformanceCounter(&c1);
    SwapBuffers(dc);DwmFlush();
    if(getenv("TRACE")&&started){static FILE*o;static int k;if(!o)o=fopen(getenv("TRACE"),"w");   // every picture: since the last, drawn time step, sound minus picture, scale
      if(k++<900)fprintf(o,"%.4f %.2f %.2f %.1f %.2f %.3f\n",t,dt*1e3,(t-tp)*1e3,music?(heard()-t)*1e3:0,(double)(c1.QuadPart-b.QuadPart)*1e3/f.QuadPart,scale);else exit(0);} // Windows sets the pace: one picture per screen refresh
    cnt++;if(t-mark>=1){char s[96];sprintf(s,"Autobahn - %.0f pictures per second%s",cnt/(t-mark),getenv("SYNC")?"":"");
      if(getenv("SYNC"))sprintf(s+strlen(s),", music %.2f s, off by up to %.0f ms",music?heard():0,worst*1e3);
      SetWindowTextA(w,s);mark=t;cnt=0;worst=0;}
  }
}
