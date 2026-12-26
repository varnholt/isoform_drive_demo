// The test version of the program.
//   drive_test.exe                full screen, Esc closes it
//   drive_test.exe window         1280x720 window
//   drive_test.exe window silent  the same without music
//   drive_test.exe song FILE      only calculates the music, writes it as raw 32-bit floats
//   drive_test.exe film FROM TO FPS W H FILE   writes raw RGB pictures and prints the time per picture.
//                                 FILE can be "stdout", or "-" to only measure
// Environment:
//   SCALE=.6     holds the resolution of the scene still instead of adapting it
//   INTRO=1      film mode shows the opening too
//   EACH=1       film mode prints the time of every picture
//   TRACE=FILE   live: writes the timing of the first 900 pictures, for tests/frame_times.py
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TEST
#include "engine.h"
#include "music.h"

#define FILM_WARM_UP 16 // pictures before the first one, so that blending has settled
#define LONG_AFTER_START 99 // seconds: the opening is over
#define TRACED_PICTURES 900

static double ticksPerMs;

static double msNow(void)
{
   LARGE_INTEGER ticks;
   QueryPerformanceCounter(&ticks);
   return ticks.QuadPart / ticksPerMs;
}

static LRESULT CALLBACK handleMessage(HWND window, UINT message, WPARAM a, LPARAM b)
{
   int isEscape = (message == WM_KEYDOWN) && (a == VK_ESCAPE);
   if ((message == WM_CLOSE) || (message == WM_DESTROY) || isEscape)
   {
      PostQuitMessage(0);
      return 0;
   }
   if ((message == WM_SETCURSOR) && (LOWORD(b) == HTCLIENT) && (GetWindowLong(window, GWL_STYLE) & WS_POPUP))
   {
      SetCursor(0);
      return 1;
   }
   return DefWindowProcA(window, message, a, b);
}

static HWND openWindow(int hasFrame, int isVisible)
{
   WNDCLASSA c = {.style = CS_OWNDC,
                  .lpfnWndProc = handleMessage,
                  .hInstance = GetModuleHandleA(0),
                  .hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW),
                  .lpszClassName = "drive"};
   RegisterClassA(&c);
   DWORD style = hasFrame ? WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX : WS_POPUP;
   int corner = hasFrame ? 80 : 0;
   RECT r = {0, 0, W, H};
   AdjustWindowRect(&r, style, 0);
   return CreateWindowA("drive", "Drive", style | (isVisible ? WS_VISIBLE : 0), corner, corner, r.right - r.left,
                        r.bottom - r.top, 0, 0, c.hInstance, 0);
}

static HDC startOpenGL(HWND window)
{
   PIXELFORMATDESCRIPTOR format = {sizeof format, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
                                   PFD_TYPE_RGBA, 32};
   HDC dc = GetDC(window);
   SetPixelFormat(dc, ChoosePixelFormat(dc, &format), &format);
   wglMakeCurrent(dc, wglCreateContext(dc));
   return dc;
}

static int writeSong(const char *path)
{
   double before = msNow();
   composeSong(0);
   fprintf(stderr, "128 s of music in %.1f s\n", (msNow() - before) / 1000);
   FILE *file = fopen(path, "wb");
   if (!file)
      return 1;
   fwrite(sound, sizeof sound, 1, file);
   fclose(file);
   return 0;
}

static FILE *openFilm(const char *path)
{
   if (!strcmp(path, "-"))
      return 0;
   if (strcmp(path, "stdout"))
      return fopen(path, "wb");
   _setmode(1, _O_BINARY);
   return stdout;
}

static GLuint createFilmTarget(void)
{
   GLuint texture, target;
   glGenTextures(1, &texture);
   bindTexture(0, texture);
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
   gl.glGenFramebuffers(1, &target);
   gl.glBindFramebuffer(GL_FRAMEBUFFER, target);
   gl.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
   return target;
}

static void writePicture(FILE *file, unsigned char *pixels)
{
   glReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, pixels);
   for (int y = H; y--;) // OpenGL has the lowest line first
      fwrite(pixels + y * W * 3, 3, W, file);
}

static int renderFilm(float from, float to, float fps, const char *path)
{
   int isScaleFixed = getenv("SCALE") != 0, hasIntro = getenv("INTRO") != 0, printEach = getenv("EACH") != 0;
   int count = (int)((to - from) * fps + .5);
   FILE *file = openFilm(path);
   unsigned char *pixels = malloc(W * H * 3);
   GLuint target = createFilmTarget();
   double sum = 0, slowest = 0;
   fprintf(stderr, "%s\n", glGetString(GL_RENDERER));
   glPixelStorei(GL_PACK_ALIGNMENT, 1);
   for (int i = -FILM_WARM_UP; i < count; i++)
   {
      float sinceStart = from + i / fps, time = sinceStart + ((from < 1) ? SCENE_REPEATS : 0);
      glFinish();
      double before = msNow();
      if (!isScaleFixed)
         keepPace();
      drawPicture(time, time - 1 / fps, target, hasIntro ? sinceStart : LONG_AFTER_START);
      if (!isScaleFixed)
         endMeasuring();
      glFinish();
      double ms = msNow() - before;
      if (i < 0)
         continue;
      sum += ms;
      if (ms > slowest)
         slowest = ms;
      if (printEach)
         fprintf(stderr, "%.2f %.1f %.3f\n", sinceStart, ms, scale);
      if (file)
         writePicture(file, pixels);
   }
   fprintf(stderr, "%d pictures %dx%d, average %.1f ms, slowest %.1f ms\n", count, W, H, sum / count, slowest);
   if (file)
      fclose(file);
   return 0;
}

// Columns: time, ms since the last picture, ms the scene moved on, ms the sound is ahead, ms spent drawing, scale
static void tracePicture(double time, double sinceLast, double step, double soundAhead, double drawing)
{
   static FILE *file;
   static int pictures;
   if (!file)
      file = fopen(getenv("TRACE"), "w");
   if (!file || (pictures++ >= TRACED_PICTURES))
      exit(0);
   fprintf(file, "%.4f %.2f %.2f %.1f %.2f %.3f\n", time, sinceLast, step, soundAhead, drawing, scale);
}

static void showSpeed(HWND window, double time)
{
   static double shown;
   static int pictures;
   pictures++;
   if (time - shown < 1)
      return;
   char title[64];
   sprintf(title, "Drive - %.0f pictures per second", pictures / (time - shown));
   SetWindowTextA(window, title);
   shown = time;
   pictures = 0;
}

static void handleMessages(void)
{
   MSG m;
   while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE))
   {
      if (m.message == WM_QUIT)
         ExitProcess(0);
      DispatchMessageA(&m);
   }
}

static void runLive(HWND window, HDC dc, int isSilent)
{
   int isTraced = getenv("TRACE") != 0, hasMusic = 0, isStarted = 0;
   double clock = msNow(), time = 0;
   for (;;)
   {
      handleMessages();
      double now = msNow(), sinceLast = now - clock, timeBefore = time;
      time += sinceLast / 1000;
      clock = now;
      if (!isStarted)
      {
         time = timeBefore = 0;
         if (isSilent || countUntilReady())
         {
            isStarted = 1;
            hasMusic = !isSilent && startMusic();
            clock = msNow();
         }
      }
      if (hasMusic)
         time = followMusic(time, timeBefore, updateSecondsHeard());
      drawLive(time, timeBefore);
      double drawing = msNow() - now;
      showPicture(dc);
      if (isTraced && isStarted)
         tracePicture(time, sinceLast, (time - timeBefore) * 1000, hasMusic ? (updateSecondsHeard() - time) * 1000 : 0,
                      drawing);
      showSpeed(window, time);
   }
}

int main(int count, char **arguments)
{
   const char *mode = (count > 1) ? arguments[1] : "";
   int isFilm = (count > 7) && !strcmp(mode, "film"), isWindow = !strcmp(mode, "window");
   int isSilent = (count > 2) && !strcmp(arguments[2], "silent");
   LARGE_INTEGER ticksPerSecond;
   QueryPerformanceFrequency(&ticksPerSecond);
   ticksPerMs = ticksPerSecond.QuadPart / 1000.;
   unpackAll();
   if ((count > 2) && !strcmp(mode, "song"))
      return writeSong(arguments[2]);
   if (count > 1 && !isFilm && !isWindow)
   {
      fprintf(stderr, "unknown arguments, see the top of src/drive_test.c\n");
      return 1;
   }
   if (!isFilm && !isSilent)
      CreateThread(0, 1 << 20, composeSong, 0, 0, 0);
   SetProcessDPIAware();
   W = isFilm ? atoi(arguments[5]) : isWindow ? 1280 : GetSystemMetrics(SM_CXSCREEN);
   H = isFilm ? atoi(arguments[6]) : isWindow ? 720 : GetSystemMetrics(SM_CYSCREEN);
   if (getenv("SCALE"))
      scale = (float)atof(getenv("SCALE"));
   HWND window = openWindow(isWindow, !isFilm);
   HDC dc = startOpenGL(window);
   initPicture();
   if (isFilm)
      return renderFilm((float)atof(arguments[2]), (float)atof(arguments[3]), (float)atof(arguments[4]), arguments[7]);
   disableDriverWait();
   runLive(window, dc, isSilent);
   return 0;
}
