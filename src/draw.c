#include "ansi.h"
#include "draw.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdlib.h>

void drawBox(const Box *box) {
  // draw top
  moveCursor(box->y, box->x);
  printf("┌");
  for (int i = 0; i < box->width; i++)
    printf("─");
  printf("┐");

  // draw walls
  for (int i = 0; i < box->height; i++) {
    printf("\n");
    moveCursor(box->y + i + 1, box->x);
    printf("│%*s│", box->width, "");
  }

  // draw bottom
  printf("\n");
  moveCursor(box->y + box->height, box->x);
  printf("└");
  for (int i = 0; i < box->width; i++)
    printf("─");
  printf("┘");

  // move to topleft corner within the box
  moveCursor(box->y + 1, box->x + 1);
}

// display all text-related stuff
void updateDisplay(size_t pos, const TypingInfo *typing,
                   const DisplayInfo *disp, const Box *box) {
  moveCursor(box->y, box->x + 1);
  if (disp->pages >= 1)
    displayPageInfo(typing, disp);
  moveCursor(box->y + 1, box->x + 1);
  displayInput(pos, typing, disp, box);
}

// colorizes each character based their typing state
// does not write past the screen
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
    if (linePos++ >= width || text[i] == '\n') {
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
      printf("%s%s%c", BOLD, UNDERLINE, text[i]);

    // colorize user userInput (green/red)
    else if (!untyped && !covered)
      printf("%s%c", getCharColor(typing->charStates[userPos]),
             typing->userInput[userPos]);

    // show original text if untyped
    // or if it wouldve been covered by a space
    else
      printf("%s%s%c", ITALIC, FAINT, text[i]);

    resetModes();
  }
}

void displayPageInfo(const TypingInfo *typing, const DisplayInfo *disp) {
  printf("Page %d of %d\r\n", typing->currPage + 1, disp->pages + 1);
}

void displayTypingStats(const TypingStats *tStats) {
  static char fmt[] =
    "Wpm: %.0lf, Avg Wpm: %.0lf, Accuracy: %.0lf%%, Progress: %.0lf%%";
  eraseLine();
  printf(fmt, tStats->wpm, tStats->avgWpm, tStats->accuracy, tStats->progress);
}

void displayTime(double seconds) {
  eraseLine();
  printf("Time taken: %.1lfs\n", seconds);
}
