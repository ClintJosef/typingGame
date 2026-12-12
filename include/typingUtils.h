#ifndef TYPINGUTILS_H
#define TYPINGUTILS_H

#include <stdlib.h>
#include <stdbool.h>

// forward declare Box struct from draw.h
typedef struct Box Box;

// UNTYPED = 0 for calloc (just to be safe)
typedef enum { UNTYPED = 0, INCORRECT, CORRECT } CharState;

typedef struct {
  size_t correct;
  size_t typed;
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
  const char *text;
  size_t textLen;
  int currPage;
  int pageSize;
  const char *page;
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

// woah function pointer
typedef size_t (*MoveFunc)(size_t, int, const TypingInfo *,
                           const DisplayInfo *);

void setCheatThreshold(int threshold);
void checkCheating(double wpm);
bool hasWon(const UserStats *userStats);
bool isCheating(void);

size_t moveX(size_t pos, int dir, const TypingInfo *typing,
             const DisplayInfo *disp);
size_t moveY(size_t pos, int dir, const TypingInfo *typing,
             const DisplayInfo *disp);
int wrap(int a, int min, int max);

size_t getPages(DisplayInfo *disp, TypingInfo *typing, const Box *box);
void getPage(TypingInfo *typing, const DisplayInfo *disp);
int getPageSize(const TypingInfo *typing, const DisplayInfo *disp);
int findLine(size_t pos, const DisplayInfo *disp);
int getLineLength(int line, size_t textLen, const DisplayInfo *disp);
void calculateTypingStats(TypingStats *tStats, const UserStats *userStats,
                          double elapsedTime);

#endif
