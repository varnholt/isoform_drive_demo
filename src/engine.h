// What the small program and the test version share: unpacking, the four picture passes, automatic resolution, timing.
// docs/how-it-works.md has the overview.
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include "opengl.h"
#include <mmsystem.h>
#ifdef CRINKLER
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

enum
{
   PASS_SCENE,
   PASS_BLEND, // mix with the pictures before, which removes grain and jagged edges
   PASS_MOTION_BLUR,
   PASS_FINISH, // glow, flares, logo, title, film look
   PASS_COUNT
};

enum
{
   TEXTURE_SCENE, // light and distance
   TEXTURE_SCENE_MOTION, // where each point was one picture ago
   TEXTURE_BLENDED, // two of them: this picture and the one before take turns
   TEXTURE_BLENDED_OTHER,
   TEXTURE_MOTION,
   TEXTURE_LIGHT, // finished light with ever smaller copies, for the glow
   DRAWN_TEXTURE_COUNT,
   TEXTURE_LETTERING = DRAWN_TEXTURE_COUNT, // team name and number plate
   TEXTURE_COUNT
};

#define LETTERING_UNIT 3 // must match "binding=3" in realtime.glsl

static int W, H;
static float scale;
static float frame;
static GLuint programs[PASS_COUNT], textures[TEXTURE_COUNT + 1], targets[PASS_COUNT + 1];

static void fail(const char *message)
{
   MessageBoxA(0, message, "Drive", MB_ICONERROR);
   ExitProcess(1);
}

#ifdef CRINKLER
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

static void clampTexture(void)
{
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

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
   gl.glGenerateMipmap(GL_TEXTURE_2D);
   clampTexture();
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
   if (!gl.glCreateShaderProgramv)
      fail("This needs a graphics card with OpenGL 4.3.");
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
   glGenTextures(TEXTURE_COUNT, textures);
   gl.glActiveTexture(GL_TEXTURE0 + LETTERING_UNIT);
   glBindTexture(GL_TEXTURE_2D, textures[TEXTURE_LETTERING]);
   drawLettering();
   gl.glActiveTexture(GL_TEXTURE0);
   gl.glGenFramebuffers(PASS_COUNT, targets);
   for (int i = 0; i < DRAWN_TEXTURE_COUNT; i++)
   {
      int isScene = i < TEXTURE_BLENDED, isExact = isScene || (i == TEXTURE_MOTION);
      int w = isScene ? (int)(W * scale) : W, h = isScene ? (int)(H * scale) : H;
      glBindTexture(GL_TEXTURE_2D, textures[i]);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, 0);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                      (i == TEXTURE_LIGHT) ? GL_LINEAR_MIPMAP_LINEAR
                      : isExact            ? GL_NEAREST
                                           : GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isExact ? GL_NEAREST : GL_LINEAR);
      clampTexture();
      if (i == TEXTURE_LIGHT)
         gl.glGenerateMipmap(GL_TEXTURE_2D);
   }
}

static void createTargets(void)
{
   // what each target draws into: the scene, the blended picture (two that take turns), the finished light
   static const int outputs[PASS_COUNT][2] = {{TEXTURE_SCENE, TEXTURE_SCENE_MOTION},
                                              {TEXTURE_BLENDED, TEXTURE_MOTION},
                                              {TEXTURE_BLENDED_OTHER, TEXTURE_MOTION},
                                              {TEXTURE_LIGHT, -1}};
   GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT0 + 1};
   for (int i = 0; i < PASS_COUNT; i++)
   {
      gl.glBindFramebuffer(GL_FRAMEBUFFER, targets[i]);
      for (int k = 0; k < 2; k++)
         if (outputs[i][k] >= 0)
            gl.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + k, GL_TEXTURE_2D, textures[outputs[i][k]],
                                      0);
      gl.glDrawBuffers((outputs[i][1] < 0) ? 1 : 2, attachments);
   }
}

static void initPicture(void)
{
   if (!scale)
      scale = FINEST_SCALE;
   loadOpenGL();
   compilePasses();
   createTextures();
   createTargets();
}

static void bindTexture(int unit, GLuint texture)
{
   gl.glActiveTexture(GL_TEXTURE0 + unit);
   glBindTexture(GL_TEXTURE_2D, texture);
}

// extra: for PASS_BLEND whether to forget the past, for PASS_FINISH the seconds since the start
static void drawPass(int pass, GLuint target, int w, int h, float time, float timeBefore, float extra)
{
   gl.glBindFramebuffer(GL_FRAMEBUFFER, target);
   glViewport(0, 0, w, h);
   gl.glUseProgram(programs[pass]);
   gl.glUniform4f(0, time, timeBefore, frame, scale);
   gl.glUniform4f(1, (float)W, (float)H, EXPOSURE_TIME, extra);
   glRects(-1, -1, 1, 1);
}

// Keeps the graphics card's time per picture near the goal by making the scene coarser or finer. Starts a measurement
// that endMeasuring() ends; results are read four pictures later, because waiting for them would cost time.
static void keepPace(void)
{
   static GLuint clocks[4];
   static int n;
   if (!n)
      gl.glGenQueries(4, clocks);
   if (n > 3)
   {
      GLuint nanoseconds, done;
      gl.glGetQueryObjectuiv(clocks[n & 3], GL_QUERY_RESULT_AVAILABLE, &done);
      if (done)
      {
         gl.glGetQueryObjectuiv(clocks[n & 3], GL_QUERY_RESULT, &nanoseconds);
         float k = GOAL_MS / (nanoseconds * 1e-6f);
         k = (k < .9f) ? .9f : (k > 1.1f) ? 1.1f : k;
         scale *= 1 + (k - 1) * ((k < 1) ? .3f : .06f); // quickly coarser, slowly finer
         if (scale > FINEST_SCALE)
            scale = FINEST_SCALE;
         if (scale < COARSEST_SCALE)
            scale = COARSEST_SCALE;
      }
   }
   gl.glBeginQuery(GL_TIME_ELAPSED, clocks[n++ & 3]);
}

static void endMeasuring(void)
{
   gl.glEndQuery(GL_TIME_ELAPSED);
}

// sinceStart: seconds, for the opening
static void drawPicture(float time, float timeBefore, GLuint target, float sinceStart)
{
   int odd = (int)frame & 1;
   drawPass(PASS_SCENE, targets[0], (int)(W * scale), (int)(H * scale), time, timeBefore, 0);
   bindTexture(0, textures[TEXTURE_SCENE]);
   bindTexture(1, textures[TEXTURE_SCENE_MOTION]);
   bindTexture(2, textures[TEXTURE_BLENDED + !odd]);
   drawPass(PASS_BLEND, targets[1 + odd], W, H, time, timeBefore, frame == 0);
   bindTexture(0, textures[TEXTURE_BLENDED + odd]);
   bindTexture(1, textures[TEXTURE_MOTION]);
   drawPass(PASS_MOTION_BLUR, targets[3], W, H, time, timeBefore, 0);
   bindTexture(0, textures[TEXTURE_LIGHT]);
   gl.glGenerateMipmap(GL_TEXTURE_2D);
   drawPass(PASS_FINISH, target, W, H, time, timeBefore, sinceStart);
   if (++frame >= 4098)
      frame = 2; // stay small so it can run forever; even, because pictures alternate; not 0, which means a fresh start
}

#define SCENE_REPEATS 32 // seconds

static void drawLive(double time, double timeBefore)
{
   int repeats = (int)(time / SCENE_REPEATS) * SCENE_REPEATS - SCENE_REPEATS; // keeps the shader's numbers small
   keepPace();
   drawPicture((float)(time - repeats), (float)(timeBefore - repeats), 0, (float)time);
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
   if (gl.wglSwapIntervalEXT)
      gl.wglSwapIntervalEXT(0);
}
