#ifndef TEXTGEN_H
#define TEXTGEN_H

#include <stdlib.h>

#define RAND_RANGE(min, max)    ((min) + rand() % ((max) - (min) + 1))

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

char *generateText(int seed, const TextSize *tsz);
char *randomWord(const char *words, const WordsInfo *wi);
void getWordsInfo(WordsInfo *wi, const char *words);
size_t appendStr(char **text, size_t size, const char *add);

#endif
