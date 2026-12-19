#include "ansi.h"
#include "draw.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// you can do this? coool (designated initializers)

const Color STATE_COLORS[STATE_COUNT] = {
  [UNTYPED] = ITALIC FAINT,
  [INCORRECT] = RED,
  [CORRECT] = GREEN
};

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
void updateDisplay(size_t userPos, const TypingInfo *typing,
                   const PagingInfo *paging, const Box *box) {
  moveCursor(box->y, box->x + 1);
  displayPageInfo(typing, paging);
  displayInput(userPos, typing, box);
}

// colorizes each character based on their typing state
// does not write past the box
void displayInput(size_t userPos, const TypingInfo *typing, const Box *box) {
  static constexpr size_t CURSOR_CHAR_LEN = sizeof(CURSOR_COLOR " " RESET);
  static constexpr size_t CHAR_LEN = sizeof(ITALIC FAINT " " RESET);
  static constexpr size_t BORDER_LEN = sizeof("\n│");

  const char *text = typing->text;
  const char *userInput = typing->userInput;
  size_t pageSize = typing->pageSize;
  size_t pageOffset = typing->pageOffset;
  size_t pageEnd = pageSize + pageOffset;

  // box stuff
  size_t pageWidth = box->width - 2;
  size_t pageHeight = box->height - 2;
  size_t currCol = 1;
  size_t currLine = 1;

  // text buffer
  // buffer size: colored chars + newlines + borders + cursor
  size_t bufSize = (pageSize - 1) * CHAR_LEN + BORDER_LEN * (pageHeight - 1) +
                   CURSOR_CHAR_LEN;
  char buf[bufSize];
  char *bufPtr = buf;
  memset(buf, 0, bufSize);

  // skip leading newlines
  size_t start = skipNewlines(pageOffset, 1, typing);
  if (userPos < start)
    userPos = start;

  for (size_t i = start; i < pageEnd; i++) {
    // handle wraparound
    size_t wordEnd = strcspn(text + i, " .");
    if (currCol + wordEnd >= pageWidth || text[i] == '\n') {
      currCol = 1;
      currLine++;

      // gotta redraw the border when moving to the next line
      if (currLine <= pageHeight)
        bufPtr += snprintf(bufPtr, BORDER_LEN, "\n│");
      if (text[i] == '\n')
        continue;
    }
    currCol++;

    // actually displaying the text
    bool atCursor = userPos == i;
    bool untyped = typing->charStates[i] == UNTYPED;
    bool covered = isblank(userInput[i]) && !isblank(text[i]);

    Color color = COLOR_OF(typing->charStates[i]);
    char c = !untyped && !covered ? userInput[i] : text[i];

    // custom cursor
    if (atCursor)
      bufPtr += snprintf(bufPtr, CURSOR_CHAR_LEN, CURSOR_COLOR "%c" RESET, text[i]);

    // colorize char
    else
      bufPtr += snprintf(bufPtr, CHAR_LEN, "%s%c" RESET, color, c);
  }

  // show the buffer
  moveCursor(box->y + 1, box->x + 1);
  printf("%s", buf);
}

void displayPageInfo(const TypingInfo *typing, const PagingInfo *paging) {
  static int prevDigits = 1;

  size_t currPage = typing->currPage + 1;
  TEXTF("┤Page %zu of %zu├", currPage, paging->pages + 1);

  // redraw the lines to the right since the box borders arent redrawn
  int currDigits = DIGITS(currPage);
  for (int i = 0; i < prevDigits - currDigits; i++)
    TEXTF("%s", "─");
  prevDigits = currDigits;
}

void displayTypingStats(const TypingStats *tStats) {
  eraseLine();
  TEXTF("Wpm: %.0lf, Avg Wpm: %.0lf, Accuracy: %.0lf%%, Progress: %.0lf%%",
        tStats->wpm, tStats->avgWpm, tStats->accuracy, tStats->progress);
}

void displayTime(const char *fmtTime) {
  TEXTF("Elapsed: %s\n", fmtTime);
}
