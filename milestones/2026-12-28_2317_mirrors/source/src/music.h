// Plays the song. The synthesizer calculates it while the scene already runs. The song is rendered twice in a row; the
// second round, which starts with the echoes of the first, then repeats forever.
#pragma once
#include "engine.h"

#define SAMPLE_RATE 44100
#define CHANNELS 2
#define WARM_UP_PICTURES 90 // a second and a half
#define LEAD_SECONDS 4
#define FADE_SECONDS 1.5f // at the end

static float sound[SU_BUFFER_LENGTH];
static HWAVEOUT wave;
static WAVEHDR rounds[2];

static void composeSong(void)
{
   CreateThread(0, 0, (LPTHREAD_START_ROUTINE)su_render_song, sound, 0, 0); // it takes one pointer, as threads do
}

// Without a sound device this does nothing and the demo runs silently.
static void startMusic(void)
{
   enum
   {
      FRAME_SIZE = CHANNELS * sizeof(float)
   };
   static const WAVEFORMATEX format = {3 /* floating point */, CHANNELS, SAMPLE_RATE, SAMPLE_RATE * FRAME_SIZE,
                                       FRAME_SIZE, 32, 0};
   waveOutOpen(&wave, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL);
   for (int i = 0; i < 2; i++)
   {
      rounds[i].lpData = (char *)(sound + i * SU_BUFFER_LENGTH / 2);
      rounds[i].dwBufferLength = sizeof sound / 2;
      if (i)
      {
         rounds[i].dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
         rounds[i].dwLoops = ~0u;
      }
      waveOutPrepareHeader(wave, rounds + i, sizeof(WAVEHDR));
      waveOutWrite(wave, rounds + i, sizeof(WAVEHDR));
   }
}

static MMTIME position = {TIME_SAMPLES}; // what is being heard
static double timeNow, timeBefore; // seconds since the start, now and one picture ago

// Call once per picture. At first time stands still: the program draws behind a black screen, so that the graphics
// card is at full speed, the resolution has settled and the music has its lead when the logo moves.
// Later the clock is pulled gently towards the sound.
static void moveClock(void)
{
   static int pictures;
   static DWORD before;
   const double ticksPerSecond = 1e7, pull = .05; // Windows 10 and 11 always count ten million a second
   int isStarted = pictures > WARM_UP_PICTURES;
   if (!isStarted && sound[SAMPLE_RATE * CHANNELS * LEAD_SECONDS] && (++pictures > WARM_UP_PICTURES))
      startMusic();
   LARGE_INTEGER ticks;
   QueryPerformanceCounter(&ticks);
   timeBefore = timeNow;
   if (isStarted)
      timeNow += (int)(ticks.LowPart - before) / ticksPerSecond;
   before = ticks.LowPart;
   if (!waveOutGetPosition(wave, &position, sizeof position))
      timeNow += (position.u.sample / (double)SAMPLE_RATE - timeNow) * pull;
}

// Turns down the sound that is about to be played. Leaves the Windows volume alone, which would be remembered.
static inline void fadeMusicOut(void)
{
   const DWORD round = SU_BUFFER_LENGTH / 2 / CHANNELS, count = (DWORD)(FADE_SECONDS * SAMPLE_RATE);
   for (DWORD i = 0; i < 2 * count; i++) // the second half is silence, in case the program closes a little late
   {
      DWORD at = position.u.sample + i;
      if (at >= round)
         at = round + at % round; // the second round repeats
      for (int channel = 0; channel < CHANNELS; channel++)
         sound[at * CHANNELS + channel] *= (i < count) ? 1 - (float)i / count : 0;
   }
}
