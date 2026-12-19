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
typedef struct {
  size_t col;
  size_t line;
  char c;
  Color color;
} Cell;

#define EQUAL_CELLS(x, y) ( \
  (x).col == (y).col && \
  (x).line == (y).line && \
  (x).c == (y).c && \
  (x).color == (y).color \
)

extern const Color STATE_COLORS[STATE_COUNT];

void drawBox(const Box *box);
void clearBox(const Box *box);
void updateDisplay(size_t userPos, const TypingInfo *typing,
                   const PagingInfo *paging, const Box *box);
size_t renderInput(Cell *buf, size_t userPos,
                   const TypingInfo *typing, const Box *box);
void displayTypingStats(const TypingStats *tStats);
void displayPageInfo(const TypingInfo *typing, const PagingInfo *paging);
void displayInput(size_t bufSize, Cell *prevBuf, const Cell *buf,
                  const Box *box);
void displayTime(const char *fmtTime);

#endif
