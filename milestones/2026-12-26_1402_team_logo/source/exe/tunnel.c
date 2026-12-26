// The small program: full screen with music, Esc or Alt+F4 closes it. Does without the standard library.
int _fltused;
#include "core.h"
static double now(void){LARGE_INTEGER a,f;QueryPerformanceCounter(&a);QueryPerformanceFrequency(&f);return (double)a.QuadPart/f.QuadPart;}
void start(void){
  static const PIXELFORMATDESCRIPTOR p={.dwFlags=PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER};
  unpack_all();
  CreateThread(0,1<<20,compose,0,0,0);
  SetProcessDPIAware();
  HDC dc=GetDC(CreateWindowExA(0,"static",0,WS_POPUP|WS_VISIBLE,0,0,W=GetSystemMetrics(SM_CXSCREEN),H=GetSystemMetrics(SM_CYSCREEN),0,0,0,0));
  ShowCursor(0);
  SetPixelFormat(dc,ChoosePixelFormat(dc,&p),&p);wglMakeCurrent(dc,wglCreateContext(dc));
  init();
  if(gl.wglSwapIntervalEXT)gl.wglSwapIntervalEXT(0);     // the driver's own wait sometimes hangs for seconds on laptops with two graphics chips
  draw(32,32-1/60.f,0,0);glFinish();frame=0;               // get the driver warmed up before the music starts
  int music=play();
  double a=now(),t=0;
  for(;;){
    MSG m;
    while(PeekMessageA(&m,0,0,0,PM_REMOVE)){
      if(m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE||m.message==WM_SYSKEYDOWN&&m.wParam==VK_F4||m.message==WM_QUIT)ExitProcess(0);
      DispatchMessageA(&m);}
    double b=now(),tp=t,h;t+=b-a;a=b;
    if(music&&(h=heard())>=0){                           // follow the sound: gently, never backwards
      double e=h-t;t=e>.25||e<-.25?h:t+e*.05;
      if(t<tp+1e-4)t=tp+1e-4;}
    int k=(int)(t/32)*32-32;                             // the scene repeats every 16 s: keep numbers small
    steer(SCENE_SCALE);draw((float)(t-k),(float)(tp-k),0,(float)t);gl.glEndQuery(0x88BF);
    SwapBuffers(dc);DwmFlush();}                         // Windows sets the pace: one picture per screen refresh
}
