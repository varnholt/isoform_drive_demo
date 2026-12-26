// Plays the song. The synthesizer calculates it while the scene already runs. The song is rendered twice in a row; the
// second round, which starts with the echoes of the first, then repeats forever.
#pragma once
#include "engine.h"

#define SAMPLE_RATE 44100
#define CHANNELS 2
#define WARM_UP_PICTURES 90 // a second and a half
#define GIVE_UP_PICTURES 900 // start without a lead if the music is that slow
#define LEAD_SECONDS 4

static float sound[SU_BUFFER_LENGTH];
static HWAVEOUT wave;
static WAVEHDR rounds[2];

static DWORD WINAPI composeSong(void *unused)
{
   (void)unused;
   su_render_song(sound);
   return 0;
}

// Before the start the program draws behind a black screen, so that the graphics card is at full speed and the
// resolution has settled when the logo moves. Call once per picture.
static int countUntilReady(void)
{
   static int pictures;
   return (++pictures > WARM_UP_PICTURES) &&
          (sound[SAMPLE_RATE * CHANNELS * LEAD_SECONDS] || (pictures > GIVE_UP_PICTURES));
}

// Returns 0 without a sound device; the demo then runs silently.
static int startMusic(void)
{
   const int frameSize = CHANNELS * sizeof(float);
   WAVEFORMATEX format = {3 /* floating point */, CHANNELS, SAMPLE_RATE, SAMPLE_RATE * frameSize, frameSize, 32, 0};
   if (waveOutOpen(&wave, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL))
      return 0;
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
   return 1;
}

// Seconds of music played so far, or -1. Adds up the steps, because the device's own counter overflows after some
// hours.
static double updateSecondsHeard(void)
{
   static DWORD last;
   static double samples;
   MMTIME position = {TIME_SAMPLES};
   if (waveOutGetPosition(wave, &position, sizeof position))
      return -1;
   double unit = (position.wType == TIME_BYTES) ? CHANNELS * sizeof(float) : 1;
   samples += (DWORD)(position.u.sample - last) / unit;
   last = position.u.sample;
   return samples / SAMPLE_RATE;
}

// Pulls the picture's clock gently towards the sound; jumps only when they are far apart, and never goes backwards.
static double followMusic(double time, double timeBefore, double heard)
{
   const double farApart = .25, pull = .05, smallestStep = 1e-4;
   if (heard < 0)
      return time;
   double ahead = heard - time;
   time = ((ahead > farApart) || (ahead < -farApart)) ? heard : time + ahead * pull;
   return (time < timeBefore + smallestStep) ? timeBefore + smallestStep : time;
}
