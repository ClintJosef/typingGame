#include "ansi.h"
#include "draw.h"
#include "safety.h"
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
// const pointer to const char arrays
const char *const MODE_REPRS[MODE_COUNT] = {
  [NAVIGATE] = "NAVIGATE",
  [INPUT] = "INPUT",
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
void updateDisplay(size_t userPos, Mode mode, const TypingInfo *typing,
                   const PagingInfo *paging, const Box *box) {
  static Cell *prev = {};
  static Cell *curr = {};
  static size_t prevPage = 0;
  static size_t bufSize = 0;
  static bool bufInitialized = false;

  // reset buffers on page flip
  if (prevPage != typing->currPage) {
    prevPage = typing->currPage;
    bufInitialized = false;
  }

  // allocate buffers
  if (!bufInitialized) {
    if (typing->pageSize != bufSize) {
      free(prev);
      free(curr);
      bufSize = typing->pageSize;
      prev = callocOrFatal(bufSize, sizeof(Cell));
      curr = callocOrFatal(bufSize, sizeof(Cell));
    }

    // reuse memory if the size is the same
    else {
      memset(prev, 0, sizeof(Cell) * bufSize);
      memset(curr, 0, sizeof(Cell) * bufSize);
    }
    bufInitialized = true;
  }

  // buffer text
  // renderSize is how many cells that actually need to be drawn
  size_t renderSize = renderInput(curr, userPos, mode, typing, box);

  // show everything
  moveCursor(box->y, box->x + 1);
  displayPageInfo(typing, paging);
  displayInput(renderSize, prev, curr, box);
  displayMode(mode, box);
}

// colorizes each character based on their typing state
// buffer does not go past the box
// assumes the buffer can hold every cell in the current page
// returns the count of non-newline cells that werent ignored
size_t renderInput(Cell *buf, size_t userPos, Mode mode,
                   const TypingInfo *typing, const Box *box) {
  const char *cursorColor = (mode == INPUT) ? CURSOR_COLOR : BLOCK_COLOR;

  const char *text = typing->text;
  const char *userInput = typing->userInput;
  size_t pageOffset = typing->pageOffset;
  size_t pageEnd = typing->pageSize + pageOffset;

  // box stuff
  size_t pageWidth = box->width - 2;
  size_t currCol = 1;
  size_t currLine = 1;

  // skip leading newlines
  size_t start = skipNewlines(pageOffset, 1, typing);
  size_t bufPos = 0;

  for (size_t i = start; i < pageEnd; i++) {
    bufPos = i - start;

    // handle wraparound
    size_t wordEnd = strcspn(text + i, " .\n");
    bool wordWrap = currCol + wordEnd >= pageWidth;
    if (wordWrap || text[i] == '\n') {
      currCol = 1;
      currLine++;

      // ignore newlines (cells contain their positions anyway)
      if (text[i] == '\n')
        continue;
    }

    // actually displaying the text
    CharState state = typing->charStates[i];

    bool atCursor = userPos == i;
    bool untyped = typing->charStates[i] == UNTYPED;
    bool covered = isblank(userInput[i]) && !isblank(text[i]);

    char c = !untyped && !covered ? userInput[i] : text[i];
    Color color = atCursor ? cursorColor : STATE_COLORS[state];

    // colorize char or the cursor
    buf[bufPos] = (Cell) {
      .c = c,
      .color = color,
      .col = currCol,
      .line = currLine,
    };

    currCol++;
  }

  return bufPos;
}

// show the buffer
void displayInput(size_t bufSize, Cell *prevBuf, const Cell *buf,
                  const Box *box) {
  for (size_t i = 0; i < bufSize; i++) {
    const Cell *currCell = &buf[i];
    Cell *prevCell = &prevBuf[i];

    // only draw the differences
    if (!EQUAL_CELLS(*currCell, *prevCell)) {
      // move to the current cell
      size_t line = currCell->line;
      size_t col = currCell->col;
      moveCursor(box->y + line, box->x + col);

      printf("%s%c" RESET, currCell->color, currCell->c);
    }

    // update the previous cell
    *prevCell = *currCell;
  }
}

void displayPageInfo(const TypingInfo * typing, const PagingInfo * paging) {
  static int prevDigits = 1;

  size_t currPage = typing->currPage + 1;
  TEXTF("┤Page %zu of %zu├", currPage, paging->maxPageIndex + 1);

  // redraw the lines to the right since the box borders arent redrawn
  int currDigits = DIGITS(currPage);
  for (int i = 0; i < prevDigits - currDigits; i++)
    TEXTF("%s", "─");
  prevDigits = currDigits;
}

void displayMode(Mode mode, const Box *box) {
  static int prevLen = 0;

  // bottom of the box, one to the right
  size_t bottomY = box->height + box->y;
  moveCursor(bottomY, box->x + 1);

  const char *modeStr = MODE_REPRS[mode];
  TEXTF("┤%s├", modeStr);

  // redraw lines to the right (again)
  int currLen = strlen(modeStr);
  for (int i = 0; i < prevLen - currLen; i++)
    TEXTF("%s", "─");
  prevLen = currLen;
}

void displayTypingStats(const TypingStats * tStats) {
  eraseLine();
  TEXTF("Wpm: %.0lf, Avg Wpm: %.0lf, Accuracy: %.0lf%%, Progress: %.0lf%%",
        tStats->wpm, tStats->avgWpm, tStats->accuracy, tStats->progress);
}

void displayTime(const char *fmtTime) {
  TEXTF("Elapsed: %s\n", fmtTime);
}
