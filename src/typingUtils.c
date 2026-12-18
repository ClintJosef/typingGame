#include "safety.h"
#include "typingUtils.h"
#include "draw.h" // IWYU pragma: keep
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

static const UserStats STATE_CONTRIBUTIONS[STATE_COUNT] = {
  [UNTYPED] = { .typed = 0, .correct = 0 },
  [CORRECT] = { .typed = 1, .correct = 1 },
  [INCORRECT] = { .typed = 1, .correct = 0 },
};

void setCheatThreshold(int threshold) {
  cheatThreshold = threshold;
}

// if the user is "typing too fast"
void checkCheating(double wpm) {
  if (wpm > cheatThreshold)
    cheating = true;
}

bool hasCheated(void) {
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
  // unused PagingInfo so that moveX conforms to the MoveFunc type
  (void) paging;

  size_t pageOffset = typing->pageOffset;
  size_t pageMax = pageOffset + typing->pageSize;
  size_t newPos = wrap(userPos + dir, pageOffset, pageMax - 1);

  newPos = skipNewlines(newPos, dir, typing);

  return newPos;
}

// skip leading or trailing (depending on direction) newlines
// returns new user pos
size_t skipNewlines(size_t userPos, int dir, const TypingInfo *typing) {
  while (withinPage(userPos, typing) && typing->text[userPos] == '\n')
    userPos += dir;

  return userPos;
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

  // both pages and lines are 0-indexed
  int pages = 0;
  int lines = 0;
  int col = 1;

  // all non-newline (and non-null) chars
  size_t charCount = len - 1;

  // walk through the text, word-by-word
  const char *ptr = typing->text;
  while (*ptr != '\0') {
    bool eol = false;
    bool wordWrap = false;

    // index of the next space, dot, or newline char
    size_t wordEnd = strcspn(ptr, " .\n");
    char delim = ptr[wordEnd];

    // eol through newline char
    if (delim == '\n') {
      eol = true;
      charCount--;
    }
    // eol through word wrap
    else if (col + wordEnd + 1 > pageWidth)
      eol = wordWrap = true;
    else
      col += wordEnd + 1;

    // end of line
    if (eol) {
      col = 1;

      // next line/page start
      size_t offset = ptr - typing->text;

      // skip starting newline
      if (!wordWrap)
        offset++;

      // next page
      if (pageLines[pages] + 1 >= pageHeight) {
        pages++;
        pageOffsets[pages] = offset;
      }

      // next line
      else
        pageLines[pages]++;
      lines++;
      lineOffsets[lines] = offset;
    }

    // save the wrapped word for the next line
    if (!wordWrap)
      ptr += wordEnd + 1;
  }

  // index of the LAST page/line
  paging->pages = pages;
  paging->lines = lines;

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
    currPage < pages ? paging->pageOffsets[currPage + 1] : typing->textLen - 1;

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

// check if the position is within the current page
bool withinPage(size_t pos, const TypingInfo *typing) {
  size_t pageOffset = typing->pageOffset;
  size_t pageSize = typing->pageSize;

  return pos >= pageOffset && pos - pageOffset <= pageSize;
}

// synchronized update of both char states and user typing stats
void updateCharStateAndStats(size_t pos, CharState state, CharState *states,
                             UserStats *userStats) {
  CharState prevState = states[pos];
  UserStats prev = STATE_CONTRIBUTIONS[prevState];
  UserStats new = STATE_CONTRIBUTIONS[state];

  // discard previous state contributions
  userStats->typed -= prev.typed;
  userStats->correct -= prev.correct;

  // add new state contributions
  userStats->typed += new.typed;
  userStats->correct += new.correct;

  states[pos] = state;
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

  double accuracy = 100.0 * userStats->correct / userStats->typed;
  double progress = 100.0 * userStats->correct / userStats->required;

  // NaN and infinity check because userStats->typed can be 0
  tStats->accuracy = isfinite(accuracy) ? accuracy : 0;
  tStats->progress = userStats->correct < userStats->required ? progress : 100;

  checkCheating(tStats->wpm);
}
