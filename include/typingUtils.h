#ifndef TYPINGUTILS_H
#define TYPINGUTILS_H

#include <stdlib.h>
#include <stdbool.h>

// forward declare Box struct from draw.h
typedef struct Box Box;

// UNTYPED = 0 for calloc (just to be safe)
typedef enum : unsigned char {
  UNTYPED = 0,
  INCORRECT,
  CORRECT,
  STATE_COUNT,
} CharState;

// game's input mode
typedef enum : unsigned char {
  INPUT = 0,
  NAVIGATE,
  MODE_COUNT,
} Mode;

typedef struct {
  size_t correct;
  size_t typed;
  size_t required;
} UserStats;

typedef struct {
  double wpm;
  double avgWpm;
  double progress;
  double accuracy;
} TypingStats;

typedef struct {
  CharState *charStates;
  const char *text;
  char *userInput;
  size_t textLen;
  size_t pageOffset;
  size_t currPage;
  size_t pageSize;
} TypingInfo;

typedef struct {
  size_t *pageOffsets;
  size_t *lineOffsets;
  size_t *pageLines;
  size_t textOffset;
  size_t maxPageIndex;
  size_t maxLineIndex;
} PagingInfo;

typedef struct {
  size_t pos;
  size_t prevPos;
  size_t savedCol;
} Cursor;

// woah function pointer
typedef void (*MoveFunc)(Cursor *, int,
                         const TypingInfo *, const PagingInfo *);

void setCheatThreshold(int threshold);
void checkCheating(double wpm);
bool hasWon(const UserStats *userStats);
bool hasCheated(void);

void moveX(Cursor *cursor, int dir,
           const TypingInfo *typing, const PagingInfo *paging);
void moveY(Cursor *cursor, int dir,
           const TypingInfo *typing, const PagingInfo *paging);
size_t skipNewlines(size_t userPos, int dir, const TypingInfo *typing);
long long wrap(long long a, long long min, long long max);

size_t getPages(PagingInfo *paging, TypingInfo *typing, const Box *box);
void getPage(TypingInfo *typing, const PagingInfo *paging);
size_t getPageSize(const TypingInfo *typing, const PagingInfo *paging);
size_t findLine(size_t pos, const PagingInfo *paging);
size_t getLineColumn(size_t pos, const PagingInfo *paging);
size_t getLineLength(size_t line, size_t textLen, const PagingInfo *paging);
bool withinPage(size_t pos, const TypingInfo *typing);

void updateCharStateAndStats(size_t pos, CharState state, CharState *states,
                             UserStats *userStats);
void calculateTypingStats(TypingStats *tStats, const UserStats *userStats,
                          double elapsedTime);

#endif
