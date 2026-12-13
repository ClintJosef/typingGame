#include "ansi.h"
#include "draw.h"
#include "safety.h"
#include "termUtils.h"
#include "typingUtils.h"
#include <ctype.h>
#include <math.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// max wpm limit before it thinks user is cheating (can be set)
static int cheatThreshold = INT32_MAX;
static _Atomic(bool) cheating = false;

void setCheatThreshold(int threshold) {
  cheatThreshold = threshold;
}

// if the user is "typing too fast"
void checkCheating(double wpm) {
  if (wpm > cheatThreshold)
    cheating = true;
}

bool isCheating(void) {
  return cheating;
}

// if user typed the whole text correctly
bool hasWon(const UserStats *userStats) {
  return userStats->correct >= userStats->required;
}

// move cursor up/down
size_t moveY(size_t userPos, int dir, const TypingInfo *typing,
             const PagingInfo *paging) {
  static int savedCol = 0;
  static int currPage = 0;

  size_t textLen = typing->textLen;

  // line range of the current page
  int page = typing->currPage;
  int firstLine = findLine(paging->pageOffsets[page], paging);
  int lastLine = firstLine + paging->pageLines[page];

  // save column only within the same page
  if (currPage != page)
    savedCol = 0;
  currPage = page;

  // user position
  size_t line = findLine(userPos, paging);
  int col = userPos - paging->lineOffsets[line];
  int lineLen = getLineLength(line, textLen, paging);
  if (lineLen > savedCol)
    savedCol = col;

  // go to next/prev line thats not just a newline char
  int newLine = line;
  do {
    newLine = wrap(newLine + dir, firstLine, lastLine);
  }
  while ((lineLen = getLineLength(newLine, textLen, paging)) < 2);

  // if the line is too short (or if exactly on a newline)
  // move to the end of the line instead and save the column
  size_t newPos = paging->lineOffsets[newLine];
  if (lineLen < savedCol || typing->text[newPos + col] == '\n') {
    savedCol = col;
    newPos += lineLen - 2;
  }
  else
    newPos += savedCol;

  return newPos;
}

// move cursor left/right
size_t moveX(size_t userPos, int dir, const TypingInfo *typing,
             const PagingInfo *paging) {
  size_t pageOffset = paging->pageOffsets[typing->currPage];
  size_t newPos = wrap(userPos + dir, pageOffset,
                       pageOffset + typing->pageSize - 1);

  // skip untypeable characters
  while (!isprint(typing->text[newPos]))
    newPos = wrap(newPos + dir, pageOffset, pageOffset + typing->pageSize - 1);

  return newPos;
}

// wrap around a range using modulo
// didnt know where else to put this
int wrap(int a, int min, int max) {
  int range = max - min + 1;
  /*
    1. (a - min) % range ensures a > -range
    2. + range ensures a >= 0
    3. % range ensures 0 <= a < range
    4. + min ensures min <= a < range + min

    since range is inclusive of max, this becomes:
    min <= a <= max
  */
  return min + ((a - min) % range + range) % range;
}

// basically calculates text metadata (PagingInfo and TypingInfo's page)
// returns the count of non-newline characters
size_t getPages(PagingInfo *paging, TypingInfo *typing, const Box *box) {
  int pageHeight = box->height - 2;
  int pageWidth = box->width - 2;
  size_t len = typing->textLen;
  size_t maxPages = len / pageHeight + 1;

  size_t *lineOffsets = callocOrFatal(len + 1, sizeof(size_t));
  size_t *pageOffsets = callocOrFatal(maxPages, sizeof(size_t));
  int *pageLines = callocOrFatal(maxPages, sizeof(int));

  // start at page 0, line 0, at offset 0
  int pages = 1;
  int lines = 1;
  int col = 0;

  // all typeable chars
  size_t charCount = 0;

  for (size_t i = 0; i < len; i++) {
    bool eol = false;

    // ex. "word " <- index of the ' ' (or the '.' at the end of a sentence)
    size_t wordEnd = strcspn(typing->text + i, " .\n") + 1;
    bool wordWrap = false;

    // eol through newline char
    if (typing->text[i] == '\n')
      eol = true;
    else {
      col++;
      if (isprint(typing->text[i]))
        charCount++;

      // eol through line wraparound (cols reached)
      wordWrap = col + wordEnd >= pageWidth;
      eol = wordWrap || col >= pageWidth;
    }

    // end of line
    if (eol) {
      col = 0;

      // next line/page start
      size_t offset = i + (wordWrap ? 0 : 1);

      // next page
      if (pageLines[pages - 1] + 1 >= pageHeight) {
        pageOffsets[pages] = offset;
        pageLines[pages] = 0;
        pages++;
      }
      // next line
      else
        pageLines[pages - 1]++;

      lines++;
      lineOffsets[lines - 1] = offset;
    }
  }

  // started at 0
  paging->pages = pages - 1;
  paging->lines = lines - 1;

  paging->pageOffsets = pageOffsets;
  paging->lineOffsets = lineOffsets;
  paging->pageLines = pageLines;

  // update current page
  getPage(typing, paging);

  return charCount;
}

// update current page
void getPage(TypingInfo *typing, const PagingInfo *paging) {
  int currPage = typing->currPage;
  int pages = paging->pages;
  size_t offset = paging->pageOffsets[currPage];
  size_t end =
    currPage < pages ? paging->pageOffsets[currPage + 1] : typing->textLen;

  typing->pageOffset = offset;
  typing->pageSize = end - offset;
}

// find line based on index using binary search
// works because an offset array is already sorted
int findLine(size_t pos, const PagingInfo *paging) {
  int left = 0;
  int right = paging->lines;
  int mid;

  while (left <= right) {
    mid = (left + right) / 2;

    if (paging->lineOffsets[mid] <= pos)
      left = mid + 1;
    else
      right = mid - 1;
  }

  // return last line before pos
  return left - 1;
}

int getLineLength(int line, size_t textLen, const PagingInfo *paging) {
  size_t start = paging->lineOffsets[line];
  size_t end = line < paging->lines ? paging->lineOffsets[line + 1] : textLen;

  return end - start;
}

void calculateTypingStats(TypingStats *tStats, const UserStats *userStats,
                          double elapsedTime) {
  // pretty useful
  static double prevTime = 0;
  static double prevTyped = 0;

  // for delta wpm
  double dt = elapsedTime - prevTime;
  double dTyped = userStats->typed - prevTyped;
  // values are saved for the next function call
  prevTime = elapsedTime;
  prevTyped = userStats->typed;

  // arbitrary 5-letter words per minute
  tStats->wpm = (double)dTyped / 5 / dt * 60;
  tStats->avgWpm = (double)userStats->typed / 5 / elapsedTime * 60;

  double accuracy = (double)userStats->correct / userStats->typed * 100;
  tStats->progress = (double)userStats->typed / userStats->required * 100;
  // NaN and infinity check because userStats->typed can be 0
  tStats->accuracy = isfinite(accuracy) ? accuracy : 0;

  checkCheating(tStats->wpm);
}
