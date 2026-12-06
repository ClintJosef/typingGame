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

// display all text-related stuff
void updateDisplay(size_t pos, const TypingInfo *typing,
                   const DisplayInfo *disp, const Box *box) {
  moveCursor(box->y, box->x + 1);
  if (disp->pages >= 1)
    displayPageInfo(typing, disp);
  displayInput(pos, typing, disp, box);
}

// colorizes each character based on their typing state
// does not write past the box
void displayInput(size_t pos, const TypingInfo *typing,
                  const DisplayInfo *disp, const Box *box) {
  // assuming getPage was called
  const char *text = typing->page;
  char *userInput = typing->userInput;
  int currPage = typing->currPage;
  int pageSize = typing->pageSize;
  size_t userOffset = disp->pageOffsets[currPage];

  // box stuff
  int width = box->width;
  int linePos = 0;
  int line = 1;
  moveCursor(box->y + 1, box->x + 1);

  size_t userPos;

  // skip trailing newlines
  int start = 0;
  while (text[start] == '\n')
    start++;
  if (pos - userOffset < start)
    pos += start;

  for (int i = start; i < pageSize; i++) {
    userPos = i + userOffset;

    // handle box wraparound
    size_t wordEnd = strcspn(text + i, " .") + 1;
    if (linePos + wordEnd >= width - 2 || text[i] == '\n') {
      linePos = 1;
      line++;

      moveCursor(line + box->y, box->x + 1);
      if (text[i] == '\n') {
        linePos--;
        continue;
      }
    }
    else
      linePos++;

    bool atCursor = userPos == pos;
    bool untyped = typing->charStates[userPos] == UNTYPED;
    bool covered = isblank(userInput[userPos]) && !isblank(text[i]);

    Color color = getCharColor(typing->charStates[userPos]);
    // show original text if either untyped or wouldve been covered by a space
    char c = !untyped && !covered ? userInput[userPos] : text[i];

    // custom cursor
    if (atCursor)
      TEXTF(BOLD UNDERLINE "%c", text[i]);

    else
      // override the text color
      printf("%s%c" RESET, color, c);
  }
}

void displayPageInfo(const TypingInfo *typing, const DisplayInfo *disp) {
  static int prevDigits = 1;

  int currPage = typing->currPage + 1;
  TEXTF("┤Page %d of %d├", currPage, disp->pages + 1);

  // since we're not clearing the box borders we have to redraw the lines to the right
  int currDigits = DIGITS(currPage);
  for (int i = 0; i < prevDigits - currDigits; i++)
    TEXTF("%s", "─");
  prevDigits = currDigits;

  printf("\r\n");
}

void displayTypingStats(const TypingStats *tStats) {
  eraseLine();
  TEXTF("Wpm: %.0lf, Avg Wpm: %.0lf, Accuracy: %.0lf%%, Progress: %.0lf%%",
        tStats->wpm, tStats->avgWpm, tStats->accuracy, tStats->progress);
}

void displayTime(double seconds) {
  TEXTF("Time taken: %.1lfs\n", seconds);
}
