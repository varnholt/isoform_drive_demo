// Two sets of trust are added up: one for the bits of this character known so far, one for the character before.
// Text packer: guesses every bit from the characters before it, several guesses at once, and learns whom to trust.
// Packing and unpacking share step(), so both make the same guesses. Only + - * / on floats: the same on every
// processor.
#ifndef MASKS
#include "packer_settings.h" // which of the last eight characters each guesser looks at, and the learning speeds
#endif
#ifndef MODELS
#define MODELS (sizeof masks / sizeof *masks)
#endif
#ifndef SLOT_BITS
#define SLOT_BITS 20
#endif
#define SLOTS (1 << SLOT_BITS)

typedef struct
{
   float p, n;
} Guess;

static Guess slots[24][SLOTS];
static float trust[512][24][2], ease[4097]; // ease: turns a probability into evidence, ln(p/(1-p))

static float likely(float x)
{ // and back
   x = 1 - x / 1024;
   for (int i = 0; i < 10; i++)
      x *= x;
   return 1 / (1 + x);
}

typedef struct
{
   const unsigned char *in;
   unsigned char *out;
   unsigned lo, hi, x;
} Coder;
static void unpack(Coder *c, int size
#ifdef PACK
                   ,
                   const unsigned char *text, double *bits
#endif
)
{
   int k = 0;
   unsigned word = 0; // stands for the letters since the last digit or sign
   for (int i = -2047; i < 2048; i++)
   {
      float e = i / 256.f;
      for (; k <= likely(e) * 4096; k++)
         ease[k] = e;
   }
   for (; k < 4097; k++)
      ease[k] = 8;
   for (unsigned i = 0; i < 512 * 24 * 2; i++)
      trust[0][0][i] = START;
   c->hi = ~0u;
#ifndef PACK
   for (int i = 0; i < 4; i++)
      c->x = c->x << 8 | *c->in++;
#endif
   for (int at = 0; at < size; at++)
   {
      unsigned ch = 1, past[24];
      for (unsigned m = 0; m < MODELS; m++)
      {
         unsigned h = m;
         for (int b = 0; b < 8; b++)
            if (masks[m] >> b & 1)
               h = (h + c->out[at - 1 - b] + 1) * 0x2F0B4C47u, h ^= h >> 15;
         if (masks[m] >> 8)
            h = (h + word) * 0x2F0B4C47u, h ^= h >> 15;
         past[m] = h;
      }
      float(*const trustBefore)[2] = trust[256 + c->out[at - 1]];
      while (ch < 256)
      {
         Guess *g[24];
         float in[24][2], sum = 0;
         for (unsigned m = 0; m < MODELS; m++)
         {
            unsigned h = (past[m] + ch) * 0x9E3779B1u;
            Guess *s = g[m] = &slots[m][h >> (32 - SLOT_BITS)];
            float p = s->p + .5f;
            in[m][0] = s->n > 0 ? ease[(int)(p * 4095.99f)] : 0;
            in[m][1] = (p - .5f) * s->n * SURE;
            for (int j = 0; j < 2; j++)
               sum += in[m][j] * (trust[ch][m][j] + trustBefore[m][j]);
         }
         sum = sum > 11 ? 11 : sum < -11 ? -11 : sum;
         float p = likely(sum);
         unsigned mid = c->lo + (unsigned)((c->hi - c->lo) * (double)p);
         int bit;
#ifdef PACK
         bit = text[at] >> (__builtin_clz(ch) - 24) & 1;
         *bits -= __builtin_log2(bit ? p : 1 - p);
#else
         bit = c->x <= mid;
#endif
         if (bit)
            c->hi = mid;
         else
            c->lo = mid + 1;
         while (!((c->lo ^ c->hi) >> 24))
         {
#ifdef PACK
            EMIT(c->hi >> 24);
#else
            c->x = c->x << 8 | *c->in++;
#endif
            c->lo <<= 8;
            c->hi = c->hi << 8 | 255;
         }
         for (unsigned m = 0; m < MODELS; m++)
         {
            Guess *s = g[m];
            for (int j = 0; j < 2; j++)
               {
               float change = in[m][j] * (bit - p) * LEARN;
               trust[ch][m][j] += change;
               trustBefore[m][j] += change;
            }
            s->p += (bit - .5f - s->p) / (s->n + FIRST);
            if (s->n < LIMIT)
               s->n++;
         }
         ch = ch * 2 + bit;
      }
      c->out[at] = ch;
      word = (ch & 64) ? (word + ch) * 0x3D4D51CBu : 0;
   }
}
