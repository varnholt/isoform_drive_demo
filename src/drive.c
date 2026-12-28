// The small program: full screen with music, Esc or Alt+F4 closes it. Does without the standard library.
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

static double timeToLeave;

// fades out first; at once if nothing has been shown yet
static void leave(void)
{
   if (!timeNow)
      ExitProcess(0);
   if (timeToLeave)
      return;
   timeToLeave = timeNow + FADE_SECONDS;
   fadeMusicOut();
}

static void handleKeys(void)
{
   MSG m;
   while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE))
   {
      int isEscape = (m.message == WM_KEYDOWN) && (m.wParam == VK_ESCAPE);
      int isAltF4 = (m.message == WM_SYSKEYDOWN) && (m.wParam == VK_F4);
      if (isEscape || isAltF4)
         leave();
      else
         DispatchMessageA(&m);
   }
}

void start(void)
{
   unpackAll();
   composeSong();
   HDC dc = openFullScreen();
   initPicture();
   disableDriverWait();
   for (;;)
   {
      handleKeys();
      moveClock();
      if (timeToLeave)
      {
         brightness = (float)(timeToLeave - timeNow) / FADE_SECONDS;
         if (brightness <= 0)
            ExitProcess(0);
      }
      drawLive(timeNow, timeBefore);
      showPicture(dc);
   }
}
