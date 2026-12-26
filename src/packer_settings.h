// Found by "search", see docs/improving.md: which of the last eight characters each guesser looks at,
// and how quickly they learn.
static const unsigned char masks[] = {0, 1, 3, 105, 19, 154, 52, 2, 6, 5, 193, 1, 1, 200, 3, 10, 0, 25, 7, 128};
#define MASKS
#define START 0.0573f
#define SURE 0.0729f
#define LEARN 0.00108f
#define FIRST 1.0500f
#define LIMIT 3
