#ifndef TEXTGEN_H
#define TEXTGEN_H

#include <stdlib.h>

#define RAND_RANGE(min, max)    ((min) + drand48() * ((max) - (min) + 1))
#define MIN(x, y)               ((x) < (y) ? (x) : (y))
#define CREATE_STRING(s) (String) { \
    (char *) s, \
    sizeof(s) - 1, \
    sizeof(s) - 1 \
  }

typedef struct {
  char *str;
  size_t size;
  size_t len;
} String;

typedef struct {
  size_t lastLine;
  size_t *lineOffsets;
  size_t *lineLengths;
} WordsInfo;

typedef struct {
  int paragraphs;
  int minSntn;
  int maxSntn;
  int minWordSntn;
  int maxWordSntn;
} TextSize;

String generateText(size_t seed, const TextSize *tsz);
String randomWord(const String *words, const WordsInfo *wi);
void getWordsInfo(WordsInfo *wi, const String *words);
void concat(String *dest, const String *src);
void concatRaw(String *dest, const char *src, size_t srcSize);
String substring(const String *src, size_t start, size_t end);

#endif
