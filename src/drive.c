// The small program: full screen with music, Esc or Alt+F4 closes it. Does without the standard library.
#include "engine.h"
#include "music.h"

int _fltused; // the compiler wants this name to exist where floating point is used

static double secondsNow(void)
{
   LARGE_INTEGER ticks, perSecond;
   QueryPerformanceCounter(&ticks);
   QueryPerformanceFrequency(&perSecond);
   return (double)ticks.QuadPart / perSecond.QuadPart;
}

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

static void handleKeys(void)
{
   MSG m;
   while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE))
   {
      int isEscape = (m.message == WM_KEYDOWN) && (m.wParam == VK_ESCAPE);
      int isAltF4 = (m.message == WM_SYSKEYDOWN) && (m.wParam == VK_F4);
      if (isEscape || isAltF4 || (m.message == WM_QUIT))
         ExitProcess(0);
      DispatchMessageA(&m);
   }
}

void start(void)
{
   unpackAll();
   CreateThread(0, 1 << 20, composeSong, 0, 0, 0);
   HDC dc = openFullScreen();
   initPicture();
   disableDriverWait();
   int hasMusic = 0, isStarted = 0;
   double clock = secondsNow(), time = 0;
   for (;;)
   {
      handleKeys();
      double now = secondsNow(), timeBefore = time;
      time += now - clock;
      clock = now;
      if (!isStarted)
      {
         time = timeBefore = 0;
         if (countUntilReady())
         {
            isStarted = 1;
            hasMusic = startMusic();
            clock = secondsNow();
         }
      }
      if (hasMusic)
         time = followMusic(time, timeBefore, updateSecondsHeard());
      drawLive(time, timeBefore);
      showPicture(dc);
   }
}
