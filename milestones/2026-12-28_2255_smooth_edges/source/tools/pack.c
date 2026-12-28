// Packs the notes and the picture code, and looks for ways to pack them better. Runs in build/.
//   pack TEXT OUT.h NOTES                          writes NOTES followed by TEXT, packed, as C
//   search TEXT search SECONDS NOTES SEED          looks for better settings, prints a new packer_settings.h
//   search names SECONDS NOTES SEED OUT            looks for better short names in demo.tpl, for tools/shrink.py
// "search" is the same program, built to be faster and a little less exact.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_GUESSERS 24
#define MAX_TEXT (1 << 20)
#define LOOK_BACK 8

// The settings are variables here, so that they can be tried out; in the demo they are constants.
static unsigned masks[MAX_GUESSERS] = {0, 1, 3, 7, 15, 31, 63, 2, 6, 5, 14};
static unsigned guesserCount = 11;
static float START = .3f, SURE = .35f, LEARN = .02f, FIRST = 1.6f, LIMIT = 30;
static float *const numbers[] = {&START, &SURE, &LEARN, &FIRST, &LIMIT};
static const char *const numberNames[] = {"START", "SURE", "LEARN", "FIRST", "LIMIT"};
#define NUMBER_COUNT 5
#define SETTINGS_FILE "../src/packer_settings.h"

static unsigned char packed[MAX_TEXT];
static int packedSize;
#define MASKS
#define EMIT(b) packed[packedSize++] = (b)
#define PACK
#define MODELS guesserCount
#include "unpack.h"

static unsigned char text[MAX_TEXT];
static int textSize;

static int readFile(const char *path, unsigned char *target, int space)
{
   FILE *file = fopen(path, "rb");
   if (!file)
   {
      fprintf(stderr, "cannot read %s\n", path);
      exit(1);
   }
   int size = (int)fread(target, 1, space, file);
   fclose(file);
   return size;
}

// Packs the text and returns the exact size in bytes, with fractions so that a search notices small gains.
static double packText(void)
{
   static unsigned char unpacked[MAX_TEXT + LOOK_BACK];
   Coder coder = {.out = unpacked + LOOK_BACK};
   double bits = 0;
   packedSize = 0;
   memset(slots, 0, sizeof slots[0] * guesserCount);
   memset(unpacked, 0, sizeof unpacked);
   unpack(&coder, textSize, text, &bits);
   for (int i = 0; i < 4; i++)
   {
      EMIT(coder.hi >> 24);
      coder.hi <<= 8;
   }
   while (packedSize && !packed[packedSize - 1])
      packedSize--; // zeros at the end come for free
   return bits / 8;
}

static void printSettings(void)
{
   printf("// Found by \"search\", see docs/improving.md: which of the last eight characters each guesser looks at,\n"
          "// and how quickly they learn.\n");
   printf("static const unsigned short masks[] = {");
   for (unsigned i = 0; i < guesserCount; i++)
      printf("%s%u", i ? ", " : "", masks[i]);
   printf("};\n#define MASKS\n");
   printf("#define START %.4ff\n#define SURE %.4ff\n#define LEARN %.5ff\n#define FIRST %.4ff\n#define LIMIT %.0f\n",
          START, SURE, LEARN, FIRST, LIMIT);
}

static void loadSettings(void)
{
   FILE *file = fopen(SETTINGS_FILE, "r");
   char line[999], name[20];
   float value;
   if (!file)
      return;
   while (fgets(line, sizeof line, file))
   {
      char *list = strchr(line, '{');
      if (list)
      {
         guesserCount = 0;
         do
            masks[guesserCount++] = strtoul(list + 1, &list, 10);
         while (*list == ',');
      }
      else if (sscanf(line, "#define %19s %f", name, &value) == 2)
      {
         for (int i = 0; i < NUMBER_COUNT; i++)
            if (!strcmp(name, numberNames[i]))
               *numbers[i] = value;
      }
   }
   fclose(file);
}

static void changeSettingsAtRandom(void)
{
   int what = rand() % 10;
   if (what < 3)
      *numbers[rand() % NUMBER_COUNT] *= .7f + rand() % 600 / 1000.f;
   else if ((what < 4) && (guesserCount < 20))
      masks[guesserCount++] = rand() % 512;
   else if ((what < 5) && (guesserCount > 4))
   {
      masks[rand() % guesserCount] = masks[guesserCount - 1];
      guesserCount--;
   }
   else if (what < 8)
      masks[rand() % guesserCount] ^= 1 << rand() % 9;
   else
      masks[rand() % guesserCount] = rand() % 512;
   LIMIT = roundf((LIMIT > 250) ? 250 : LIMIT);
   FIRST = (FIRST < 1.02f) ? 1.02f : FIRST;
}

static void searchSettings(int seconds, int seed)
{
   srand(seed);
   double best = packText() + guesserCount; // each guesser costs a byte itself
   fprintf(stderr, "%d -> %.1f\n", textSize, best);
   time_t end = time(0) + seconds;
   while (time(0) < end)
   {
      unsigned oldMasks[MAX_GUESSERS], oldCount = guesserCount;
      float oldNumbers[NUMBER_COUNT];
      memcpy(oldMasks, masks, sizeof masks);
      for (int i = 0; i < NUMBER_COUNT; i++)
         oldNumbers[i] = *numbers[i];
      changeSettingsAtRandom();
      double size = packText() + guesserCount;
      if (size < best)
      {
         best = size;
         continue;
      }
      memcpy(masks, oldMasks, sizeof masks);
      guesserCount = oldCount;
      for (int i = 0; i < NUMBER_COUNT; i++)
         *numbers[i] = oldNumbers[i];
   }
   fprintf(stderr, "best %.1f with %u guessers\n", best, guesserCount);
   printSettings();
}

// ---- names. demo.tpl, written by tools/shrink.py, is the picture code with gaps instead of names:
// number of names, length of the body, a first name for each, a table saying which must differ, and the body, in which
// a zero followed by FIRST_GAP + number marks a gap.
#define FIRST_GAP 0xE000
#define LETTER_COUNT 53
static const char LETTERS[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
static int nameCount, bodyLength, notesSize;
static unsigned char *names, *mustDiffer;
static unsigned short body[1 << 18];

static void loadTemplate(void)
{
   static unsigned char file[MAX_TEXT];
   readFile("demo.tpl", file, sizeof file);
   nameCount = ((int *)file)[0];
   bodyLength = ((int *)file)[1];
   names = file + 8;
   mustDiffer = names + nameCount;
   memcpy(body, mustDiffer + nameCount * nameCount, bodyLength * sizeof *body);
}

static void fillNamesIn(void)
{
   textSize = notesSize;
   for (int i = 0; i < bodyLength; i++)
   {
      if (body[i])
      {
         text[textSize++] = body[i];
         continue;
      }
      int name = names[body[++i] - FIRST_GAP];
      if (name < 128)
         text[textSize++] = name;
      else // from 128 on: two letters
      {
         text[textSize++] = 'a' + (name - 128) / 8;
         text[textSize++] = 'a' + (name - 128) % 8;
      }
   }
}

static void changeNameAtRandom(void)
{
   int k = rand() % nameCount, old = names[k], new;
   do
      new = (rand() % 4) ? names[rand() % nameCount] : LETTERS[rand() % LETTER_COUNT];
   while (new == old);
   names[k] = new;
   for (int i = 0; i < nameCount; i++) // whoever clashes with the new name takes the old one
      if (mustDiffer[k * nameCount + i] && (names[i] == new))
         names[i] = old;
}

static int areNamesValid(void)
{
   for (int i = 0; i < nameCount; i++)
      for (int j = 0; j < i; j++)
         if (mustDiffer[i * nameCount + j] && (names[i] == names[j]))
            return 0;
   return 1;
}

static void searchNames(int seconds, int seed, const char *out)
{
   unsigned char oldNames[999];
   int tries = 0;
   srand(seed * 7919);
   fillNamesIn();
   double best = packText(), before = best;
   time_t end = time(0) + seconds;
   while (time(0) < end)
   {
      memcpy(oldNames, names, nameCount);
      for (int changes = 1 + rand() % 2; changes--;)
         changeNameAtRandom();
      double size = best + 1;
      if (areNamesValid())
      {
         fillNamesIn();
         size = packText();
         tries++;
      }
      if (size <= best)
         best = size;
      else
         memcpy(names, oldNames, nameCount);
   }
   FILE *file = fopen(out, "w");
   for (int i = 0; i < nameCount; i++)
      fprintf(file, "%d ", names[i]);
   fclose(file);
   printf("%.1f -> %.1f in %d tries, %s\n", before, best, tries, out);
}

static void writePacked(const char *name, const char *out)
{
   double size = packText();
   fprintf(stderr, "%s: %d -> %d bytes (%.1f)\n", name, textSize, packedSize, size);
   FILE *file = fopen(out, "w");
   fprintf(file, "#define TEXT_SIZE %d\n#define SONG_SIZE %d\nstatic const unsigned char packed[]={", textSize,
           notesSize);
   for (int i = 0; i < packedSize; i++)
      fprintf(file, "%d,", packed[i]);
   fprintf(file, "0};\n");
   fclose(file);
}

int main(int count, char **arguments)
{
   int isNames = (count == 6) && !strcmp(arguments[1], "names");
   int isSettings = (count == 6) && !strcmp(arguments[2], "search");
   if (!isNames && !isSettings && (count != 4))
   {
      fprintf(stderr, "see the top of tools/pack.c\n");
      return 1;
   }
   loadSettings();
   textSize = notesSize = readFile(arguments[isSettings ? 4 : 3], text, 99999);
   if (isNames)
   {
      loadTemplate();
      searchNames(atoi(arguments[2]), atoi(arguments[4]), arguments[5]);
      return 0;
   }
   textSize += readFile(arguments[1], text + textSize, 99999);
   if (isSettings)
      searchSettings(atoi(arguments[3]), atoi(arguments[5]));
   else
      writePacked(arguments[1], arguments[2]);
   return 0;
}
