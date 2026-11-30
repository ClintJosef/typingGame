#include "ansi.h"
#include "draw.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdlib.h>

// you can do this? coool (designated initializers)
const Color STATE_COLORS[] = {
  [UNTYPED] = FAINT,
  [INCORRECT] = RED,
  [CORRECT] = GREEN
};

// draw box, inclusive borders
void drawBox(const Box *box) {
  // draw top
  moveCursor(box->y, box->x);
  printf("┌");
  for (int i = 0; i < box->width - 2; i++)
    printf("─");
  printf("┐");

  // draw walls
  for (int i = 0; i < box->height - 2; i++) {
    moveCursor(box->y + i + 1, box->x);
    printf("│%*s│", box->width - 2, "");
  }

  // draw bottom
  moveCursor(box->y + box->height - 1, box->x);
  printf("└");
  for (int i = 0; i < box->width - 2; i++)
    printf("─");
  printf("┘");
}

Color getCharColor(CharState state) {
  return STATE_COLORS[state];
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
  char *text = typing->page;
  int currPage = typing->currPage;
  int pageSize = typing->pageSize;
  size_t userOffset = disp->pageOffsets[currPage];

  // box stuff
  int width = box->width;
  int linePos = 0;
  int line = 1;
  moveCursor(box->y + 1, box->x + 1);

  size_t userPos;
  bool atCursor, untyped, covered;

  // skip trailing newlines
  int start = 0;
  while (text[start] == '\n')
    start++;
  if (pos - userOffset < start)
    pos += start;

  for (int i = start; i < pageSize; i++) {
    userPos = i + userOffset;

    // handle box wraparound
    if (linePos++ >= width - 2 || text[i] == '\n') {
      linePos = 1;
      line++;

      moveCursor(line + box->y, box->x + 1);
      if (text[i] == '\n') {
        linePos--;
        continue;
      }
    }

    atCursor = userPos == pos;
    untyped = typing->charStates[userPos] == UNTYPED;
    covered = isblank(typing->userInput[userPos]) && !isblank(text[i]);

    // custom cursor
    if (atCursor)
      printf(BOLD UNDERLINE "%c", text[i]);

    // colorize user userInput (green/red)
    else if (!untyped && !covered)
      printf("%s%c", getCharColor(typing->charStates[userPos]),
             typing->userInput[userPos]);

    // show original text if untyped
    // or if it wouldve been covered by a space
    else
      printf(ITALIC FAINT "%c", text[i]);

    resetModes();
  }
}

void displayPageInfo(const TypingInfo *typing, const DisplayInfo *disp) {
  printf("┤Page %d of %d├\r\n", typing->currPage + 1, disp->pages + 1);
}

void displayTypingStats(const TypingStats *tStats) {
  static const char fmt[] =
    "Wpm: " BOLD "%.0lf" RESET
    ", Avg Wpm: " BOLD "%.0lf" RESET
    ", Accuracy: " BOLD "%.0lf%%" RESET
    ", Progress: " BOLD "%.0lf%%" RESET;
  eraseLine();
  printf(fmt, tStats->wpm, tStats->avgWpm, tStats->accuracy, tStats->progress);
}

void displayTime(double seconds) {
  eraseLine();
  printf("Time taken: " BOLD "%.1lf" RESET "s\n", seconds);
}
