#include "ansi.h"
#include "draw.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// you can do this? coool (designated initializers)
const Color STATE_COLORS[] = {
  [UNTYPED] = ITALIC FAINT,
  [INCORRECT] = RED,
  [CORRECT] = GREEN
};

Color getCharColor(CharState state) {
  return STATE_COLORS[state];
}

// inclusive borders
void drawBox(const Box *box) {
  // draw top
  moveCursor(box->y, box->x);
  TEXTF("%s", "┌");
  for (int i = 0; i < box->width - 2; i++)
    TEXTF("%s", "─");
  TEXTF("%s", "┐");

  // draw walls
  for (int i = 0; i < box->height - 2; i++) {
    moveCursor(box->y + i + 1, box->x);
    TEXTF("│%*s│", box->width - 2, "");
  }

  // draw bottom
  moveCursor(box->y + box->height - 1, box->x);
  TEXTF("%s", "└");
  for (int i = 0; i < box->width - 2; i++)
    TEXTF("%s", "─");
  TEXTF("%s", "┘");

  moveCursor(box->y + 1, box->x + 1);
}

// clear inside the borders
void clearBox(const Box *box) {
  for (int i = 1; i < box->height - 1; i++) {
    moveCursor(box->y + i, box->x + 1);
    TEXTF("%*s", box->width - 2, "");
  }

  moveCursor(box->y + 1, box->x + 1);
}

// paginglay all text-related stuff
void updateDisplay(size_t userPos, const TypingInfo *typing,
                   const PagingInfo *paging, const Box *box) {
  moveCursor(box->y, box->x + 1);
  paginglayPageInfo(typing, paging);
  paginglayInput(userPos, typing, paging, box);
}

// colorizes each character based on their typing state
// does not write past the box
void paginglayInput(size_t userPos, const TypingInfo *typing,
                  const PagingInfo *paging, const Box *box) {
  const char *text = typing->text;
  const char *userInput = typing->userInput;
  int pageSize = typing->pageSize;
  size_t pageOffset = typing->pageOffset;
  size_t pageEnd = pageSize + pageOffset;

  // box stuff
  int width = box->width;
  int currCol = 0;
  int currLine = 1;
  moveCursor(box->y + 1, box->x + 1);

  // skip leading newlines
  size_t start = pageOffset;
  while (text[start] == '\n')
    start++;
  if (userPos < start)
    userPos = start;

  for (size_t i = start; i < pageEnd; i++) {
    // handle wraparound
    int nextWord = strcspn(text + i, " .\n");
    if (currCol + nextWord >= width - 2 || text[i] == '\n') {
      currCol = 1;
      currLine++;

      moveCursor(currLine + box->y, box->x + 1);
      if (text[i] == '\n') {
        currCol--;
        continue;
      }
    }
    currCol++;

    // actually paginglaying the text
    bool atCursor = userPos == i;
    bool untyped = typing->charStates[i] == UNTYPED;
    bool covered = isblank(userInput[i]) && !isblank(text[i]);

    Color color = getCharColor(typing->charStates[i]);
    char c = !untyped && !covered ? userInput[i] : text[i];

    // custom cursor
    if (atCursor)
      TEXTF(BOLD UNDERLINE "%c", text[i]);

    else
      // override the text color
      printf("%s%c" RESET, color, c);
  }
}

void paginglayPageInfo(const TypingInfo *typing, const PagingInfo *paging) {
  static int prevDigits = 1;

  int currPage = typing->currPage + 1;
  TEXTF("┤Page %d of %d├", currPage, paging->pages + 1);

  // since we're not clearing the box borders we have to redraw the lines to the right
  int currDigits = DIGITS(currPage);
  for (int i = 0; i < prevDigits - currDigits; i++)
    TEXTF("%s", "─");
  prevDigits = currDigits;
}

void paginglayTypingStats(const TypingStats *tStats) {
  eraseLine();
  TEXTF("Wpm: %.0lf, Avg Wpm: %.0lf, Accuracy: %.0lf%%, Progress: %.0lf%%",
        tStats->wpm, tStats->avgWpm, tStats->accuracy, tStats->progress);
}

void paginglayTime(const char *fmtTime) {
  TEXTF("Elapsed: %s\n", fmtTime);
}
