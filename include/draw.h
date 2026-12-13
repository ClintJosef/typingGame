#ifndef DRAW_H
#define DRAW_H

#include "termUtils.h"
#include "typingUtils.h"
#include "ansi.h"
#include <math.h>

#define DIGITS(x)   (log10(x) + 1)

// forward declared in typingUtils.h
struct Box {
  int x;
  int y;
  int width;
  int height;
};

typedef const char *Color;
extern const Color STATE_COLORS[];

Color getCharColor(CharState state);
void drawBox(const Box *box);
void clearBox(const Box *box);
void updateDisplay(size_t userPos, const TypingInfo *typing,
                   const PagingInfo *paging, const Box *box);
void paginglayPageInfo(const TypingInfo *typing, const PagingInfo *paging);
void paginglayInput(size_t userPos, const TypingInfo *typing,
                  const PagingInfo *paging, const Box *box);
void paginglayTypingStats(const TypingStats *tStats);
void paginglayTime(const char *fmtTime);

#endif
