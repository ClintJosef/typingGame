#ifndef DRAW_H
#define DRAW_H

#include <math.h> // IWYU pragma: keep

#define DIGITS(x)       (log10(x) + 1)
#define COLOR_OF(state) STATE_COLORS[state]

// forward declared in typingUtils.h
struct Box {
  int x;
  int y;
  int width;
  int height;
};

#include "typingUtils.h"

typedef const char *Color;
extern const Color STATE_COLORS[STATE_COUNT];

void drawBox(const Box *box);
void clearBox(const Box *box);
void updateDisplay(size_t userPos, const TypingInfo *typing,
                   const PagingInfo *paging, const Box *box);
void displayPageInfo(const TypingInfo *typing, const PagingInfo *paging);
void displayInput(size_t userPos, const TypingInfo *typing,
                  const PagingInfo *paging, const Box *box);
void displayTypingStats(const TypingStats *tStats);
void displayTime(const char *fmtTime);

#endif
