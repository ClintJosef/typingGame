#ifndef TYPINGUTILS_H
#define TYPINGUTILS_H

#include <stdlib.h>
#include <stdbool.h>

// forward declare Box struct from draw.h
typedef struct Box Box;

// UNTYPED = 0 for calloc (just to be safe)
typedef enum { UNTYPED = 0, INCORRECT, CORRECT } CharState;

typedef struct {
  const char *untyped;
  const char *incorrect;
  const char *correct;
} Colors;

typedef struct {
  int correct;
  int typed;
  size_t textLen;
} UserStats;

typedef struct {
  double wpm;
  double avgWpm;
  double progress;
  double accuracy;
} TypingStats;

typedef struct {
  char *userInput;
  char *text;
  size_t textLen;
  int currPage;
  int pageSize;
  char *page;
  CharState *charStates;
} TypingInfo;

typedef struct {
  int textOffset;
  int pages;
  int lines;
  int pageHeight;
  int *pageLines;
  size_t *pageOffsets;
  size_t *lineOffsets;
} DisplayInfo;

extern const Colors COLORS;

void setCheatThreshold(int threshold);
void setCheating(void);
bool isCheating(void);

const char *getCharColor(CharState charState);
size_t getPages(DisplayInfo *disp, const TypingInfo *typing, const Box *box);
void getPage(TypingInfo *typing, const DisplayInfo *disp);
int getPageSize(const TypingInfo *typing, const DisplayInfo *disp);
int findLine(size_t pos, const DisplayInfo *disp);
int getLineLength(int line, size_t textLen, const DisplayInfo *disp);
void calculateTypingStats(TypingStats *tStats, const UserStats *userStats,
                          double elapsedTime);

#endif
