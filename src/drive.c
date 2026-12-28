// The small program: full screen with music, Esc closes it. Does without the standard library.
#include "engine.h"
#include "music.h"

int _fltused; // the compiler wants this name to exist where floating point is used

static HDC openFullScreen(void)
{
   static const PIXELFORMATDESCRIPTOR format = {.dwFlags = PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER};
   SetProcessDPIAware();
   W = GetSystemMetrics(SM_CXSCREEN);
   H = GetSystemMetrics(SM_CYSCREEN);
   HDC dc = GetDC(CreateWindowExA(0, "static", 0, WS_POPUP | WS_VISIBLE, 0, 0, W, H, 0, 0, 0, 0));
   ShowCursor(0);
   SetPixelFormat(dc, ChoosePixelFormat(dc, &format), &format);
   wglMakeCurrent(dc, wglCreateContext(dc));
   return dc;
}

void start(void)
{
   unpackAll();
   composeSong();
   HDC dc = openFullScreen();
   initPicture();
   disableDriverWait();
   while (!GetAsyncKeyState(VK_ESCAPE))
   {
      MSG message;
      PeekMessageA(&message, 0, 0, 0, PM_REMOVE); // or Windows thinks the program hangs
      moveClock();
      drawLive(timeNow, timeBefore);
      showPicture(dc);
   }
   ExitProcess(0);
}
