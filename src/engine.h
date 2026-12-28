// What the small program and the test version share: unpacking, the four picture passes, automatic resolution, timing.
// docs/how-it-works.md has the overview.
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include "opengl.h"
#include <mmsystem.h>
#ifdef PLAIN_TEXT
#include "picture_code.h" // made by the build. Crinkler packs the whole program, so this stays plain text
#else
#include "packed.h" // made by the build: the notes and the picture code, packed into one lump
#include "unpack.h"
#endif
#include "song.h" // made by the build: the synthesizer

// laptops with two graphics chips: ask for the fast one
__declspec(dllexport) const DWORD NvOptimusEnablement = 1;
__declspec(dllexport) const int AmdPowerXpressRequestHighPerformance = 1;

#define FINEST_SCALE .75f // resolution of the scene, as a share of the screen; keepPace() goes lower if needed
#define COARSEST_SCALE .35f
#define GOAL_MS 12.5f // time for one picture: 60 a second leave 16.7 ms
#define EXPOSURE_TIME (1.f / 65) // seconds, for the motion blur
#define PASS_COUNT 4 // scene, blend, motion blur, finish: see realtime.glsl

// Every texture stays at the place with its own number for good; realtime.glsl declares the same numbers. The first
// three passes draw into two textures each: 1 and 2, 3 and 4, 5 and 6. The last one draws onto the screen.
#define LETTERING 0 // team name and number plate
#define LIGHT 6 // finished light with ever smaller copies, for the glow. Last, so that it stays the active one
#define TEXTURE_COUNT 7

static int W, H;
static float scale = FINEST_SCALE;
static GLuint programs[PASS_COUNT], targets[PASS_COUNT];

#ifdef PLAIN_TEXT
static void unpackAll(void)
{
}
#else
extern unsigned char su_data[SONG_SIZE]; // where the synthesizer expects the notes

#define LOOK_BACK 8 // the unpacker looks at up to eight characters before the current one
static unsigned char text[TEXT_SIZE + LOOK_BACK + 1]; // empty places for looking back, the notes, the picture code

static void unpackAll(void)
{
   static Coder coder;
   coder.in = packed;
   coder.out = text + LOOK_BACK;
   unpack(&coder, TEXT_SIZE);
   for (int i = 0; i < SONG_SIZE; i++)
      su_data[i] = text[LOOK_BACK + i];
}
static const char *const pictureCode = (char *)text + LOOK_BACK + SONG_SIZE;
#endif

// Cambria is the font of the original logo and comes with Windows. The letters stand 0.3 of their size apart, as there.
// realtime.glsl knows where in the texture both lines are: change them together.
static void drawLettering(void)
{
   enum
   {
      WIDTH = 2048,
      HEIGHT = 512,
      FONT_SIZE = 139,
      LETTER_SPACING = 42,
      PLATE_LINE = 200
   };

   static const BITMAPINFO format = {{sizeof(BITMAPINFOHEADER), WIDTH, HEIGHT, 1, 32}};
   void *pixels;
   HDC dc = CreateCompatibleDC(0);
   SelectObject(dc, CreateDIBSection(dc, &format, 0, &pixels, 0, 0));
   SelectObject(dc, CreateFontA(-FONT_SIZE, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, ANTIALIASED_QUALITY, 0, "Cambria"));
   SetTextCharacterExtra(dc, LETTER_SPACING);
   SetTextColor(dc, 0xffffff);
   SetBkColor(dc, 0);
   TextOutA(dc, 0, 0, "MIDNIGHT  MACHINE", 17);
   TextOutA(dc, 0, PLATE_LINE, "MM KB 16E", 9);
   GdiFlush();
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, WIDTH, HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
}

static void loadOpenGL(void)
{
   const char *name = FUNCTION_NAMES;
   for (void **function = (void **)&gl; *name; name++)
   {
      *function++ = (void *)wglGetProcAddress(name);
      while (*name)
         name++;
   }
}

static void compilePasses(void)
{
   char head[] = "#version 430\n#define PASS 0\n";
   for (int i = 0; i < PASS_COUNT; i++)
   {
      const char *parts[2] = {head, pictureCode};
      head[sizeof head - 3] = '0' + i;
      programs[i] = gl.glCreateShaderProgramv(GL_FRAGMENT_SHADER, 2, parts);
#ifdef TEST
      GLint linked;
      gl.glGetProgramiv(programs[i], GL_LINK_STATUS, &linked);
      if (!linked)
      {
         static char log[8000];
         gl.glGetProgramInfoLog(programs[i], sizeof log, 0, log);
         fprintf(stderr, "pass %d\n%s\n", i, log);
         ExitProcess(1);
      }
#endif
   }
}

static void createTextures(void)
{
   for (int i = 0; i < TEXTURE_COUNT; i++)
   {
      gl.glActiveTexture(GL_TEXTURE0 + i);
      glBindTexture(GL_TEXTURE_2D, i);
      if (i == LETTERING)
         drawLettering(); // keeps OpenGL's own filter, which leaves small letters crisp
      else
      {
         glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, W, H, 0, GL_RGBA, GL_FLOAT, 0);
         glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
      }
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      gl.glGenerateMipmap(GL_TEXTURE_2D);
   }
}

static void createTargets(void)
{
   static const GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT0 + 1};
   gl.glGenFramebuffers(PASS_COUNT - 1, targets);
   for (int i = 0; i < PASS_COUNT - 1; i++)
   {
      gl.glBindFramebuffer(GL_FRAMEBUFFER, targets[i]);
      gl.glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, i * 2 + 1, 0);
      gl.glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + 1, i * 2 + 2, 0);
      gl.glDrawBuffers(2, attachments);
   }
}

static void initPicture(void)
{
   loadOpenGL();
   compilePasses();
   createTextures();
   createTargets();
}

// Keeps the graphics card's time per picture near the goal by making the scene coarser or finer. Reads the time of the
// picture before and starts the next measurement, which endMeasuring() ends.
static void keepPace(void)
{
   GLuint nanoseconds = 0;
   gl.glGetQueryObjectuiv(1, GL_QUERY_RESULT, &nanoseconds);
   float k = GOAL_MS * 1e6f / (nanoseconds + 1.f);
   k = (k < .9f) ? .9f : (k > 1.1f) ? 1.1f : k;
   scale *= 1 + (k - 1) * ((k < 1) ? .3f : .06f); // quickly coarser, slowly finer
   scale = (scale > FINEST_SCALE) ? FINEST_SCALE : (scale < COARSEST_SCALE) ? COARSEST_SCALE : scale;
   gl.glBeginQuery(GL_TIME_ELAPSED, 1);
}

static void endMeasuring(void)
{
   gl.glEndQuery(GL_TIME_ELAPSED);
}

// sinceStart: seconds, for the opening
static void drawPicture(float time, float timeBefore, float sinceStart)
{
   static float frame;
   float values[2][4] = {{time, timeBefore, frame, scale}, {(float)W, (float)H, EXPOSURE_TIME, sinceStart}};
   for (int pass = 0; pass < PASS_COUNT; pass++)
   {
      gl.glBindFramebuffer(GL_FRAMEBUFFER, targets[pass]);
      gl.glUseProgram(programs[pass]);
      gl.glUniform4fv(0, 1, values[0]);
      gl.glUniform4fv(1, 1, values[1]);
      float edge = pass ? 1 : 2 * scale - 1; // the scene fills only its share of the texture
      glRectf(-1, -1, edge, edge);
      if (pass == 2)
         gl.glGenerateMipmap(GL_TEXTURE_2D); // of LIGHT
   }
   if (++frame >= 4096)
      frame = 0; // stay small so it can run forever
}

#define SCENE_REPEATS 32 // seconds

static void drawLive(double time, double timeBefore)
{
   int repeats = (int)(time / SCENE_REPEATS) * SCENE_REPEATS - SCENE_REPEATS; // keeps the shader's numbers small
   keepPace();
   drawPicture((float)(time - repeats), (float)(timeBefore - repeats), (float)time);
   endMeasuring();
}

// Windows sets the pace: one picture per screen refresh.
static void showPicture(HDC dc)
{
   SwapBuffers(dc);
   DwmFlush();
}

// The driver's own wait for the screen sometimes hangs for seconds on laptops with two graphics chips.
static void disableDriverWait(void)
{
   gl.wglSwapIntervalEXT(0);
}
