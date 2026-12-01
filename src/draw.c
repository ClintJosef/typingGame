#include "ansi.h"
#include "draw.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdlib.h>

// you can do this? coool (designated initializers)
const Color STATE_COLORS[] = {
  [UNTYPED] = ITALIC FAINT_TEXT,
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
    if (linePos++ >= width - 2 || text[i] == '\n') {
      linePos = 1;
      line++;

      moveCursor(line + box->y, box->x + 1);
      if (text[i] == '\n') {
        linePos--;
        continue;
      }
    }

    bool atCursor = userPos == pos;
    bool untyped = typing->charStates[userPos] == UNTYPED;
    bool covered = isblank(userInput[userPos]) && !isblank(text[i]);

    Color color = getCharColor(typing->charStates[userPos]);
    // show original text if either untyped or wouldve been covered by a space
    char c = !untyped && !covered ? userInput[userPos] : text[i];

    // custom cursor
    if (atCursor)
      printf(BOLD UNDERLINE "%c", text[i]);

    else
      printf("%s%c", color, c);

    resetModes();
  }
}

void displayPageInfo(const TypingInfo *typing, const DisplayInfo *disp) {
  printf("┤Page %d of %d├\r\n", typing->currPage + 1, disp->pages + 1);
}

void displayTypingStats(const TypingStats *tStats) {
  eraseLine();
  printf("Wpm: %.0lf, Avg Wpm: %.0lf, Accuracy: %.0lf%%, Progress: %.0lf%%",
         tStats->wpm, tStats->avgWpm, tStats->accuracy, tStats->progress);
}

void displayTime(double seconds) {
  printf("Time taken: %.1lfs\n", seconds);
}
