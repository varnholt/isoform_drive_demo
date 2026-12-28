// Found by "search", see docs/improving.md: which of the last eight characters each guesser looks at,
// and how quickly they learn.
static const unsigned short masks[] = {0, 256, 3, 105, 26, 154, 52, 2, 6, 5, 193, 1, 200, 10, 9, 7, 128, 257, 273, 0, 145};
#define MASKS
#define START 0.0230f
#define SURE 0.2256f
#define LEARN 0.00068f
#define FIRST 1.0251f
#define LIMIT 2
