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

#define LOG(fmt, ...)   fprintf(stderr, fmt __VA_OPT__(,) __VA_ARGS__)

// max wpm limit before it thinks user is cheating (can be set)
static int cheatThreshold = INT32_MAX;
static _Atomic(bool) cheating = false;

// how each typing state should modify the stats
static constexpr UserStats STATE_CONTRIBUTIONS[STATE_COUNT] = {
  [UNTYPED] = { .typed = 0, .correct = 0 },
  [CORRECT] = { .typed = 1, .correct = 1, .rawTyped = 1 },
  [INCORRECT] = { .typed = 1, .correct = 0, .rawTyped = 1 },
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
void moveY(Cursor *cursor, int dir,
           const TypingInfo *typing, const PagingInfo *paging) {
  size_t textLen = typing->textLen;
  size_t page = typing->currPage;
  size_t firstLine = findLine(paging->pageOffsets[page], paging);
  size_t lastLine = firstLine + paging->pageLines[page];

  // user position
  size_t line = findLine(cursor->pos, paging);
  size_t lineLen = getLineLength(line, textLen, paging);
  size_t col = cursor->pos - paging->lineOffsets[line];

  // reset savedCol on horizontal movement
  if (findLine(cursor->prevPos, paging) == line)
    cursor->savedCol = col;

  // go to next/prev line thats not just a newline char
  size_t newLine = line;
  do {
    newLine = wrap(newLine + dir, firstLine, lastLine);
  }
  while ((lineLen = getLineLength(newLine, textLen, paging)) < 2);

  // new line position
  size_t newPos = paging->lineOffsets[newLine];

  // new (saved?) column position
  if (lineLen < col) {
    cursor->savedCol = col;
    newPos += lineLen - 1;
  }
  else
    newPos += cursor->savedCol;

  // skip trailing newlines
  cursor->pos = skipNewlines(newPos, -1, typing);
}

// move cursor left/right
void moveX(Cursor *cursor, int dir,
           const TypingInfo *typing, const PagingInfo *paging) {
  // unused PagingInfo so moveX conforms to the MoveFunc type
  (void) paging;

  size_t pageOffset = typing->pageOffset;
  size_t pageEnd = pageOffset + typing->pageSize;
  size_t newPos = wrap(cursor->pos + dir, pageOffset, pageEnd - 2);

  cursor->prevPos = cursor->pos;
  cursor->pos = skipNewlines(newPos, dir, typing);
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
long long wrap(long long a, long long min, long long max) {
  long long range = max - min + 1;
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

// returns the offset of the next space, '.' or newline after ptr
// wraps if that would go over the remaining space on the line
size_t wordEndWrapped(const char *ptr, size_t lineWidth, size_t col) {
  size_t wordEnd = strcspn(ptr, " .\n");

  return wrap(wordEnd, 0, lineWidth - col);
}

// basically calculates text metadata (PagingInfo and TypingInfo's page)
// returns the count of non-newline characters
size_t getPages(PagingInfo *paging, TypingInfo *typing, const Box *box) {
  size_t pageHeight = box->height - 2;
  size_t pageWidth = box->width - 2;
  size_t len = typing->textLen;
  size_t maxPages = len / pageHeight + 1;

  size_t *lineOffsets = callocOrFatal(len + 1, sizeof(size_t));
  size_t *pageOffsets = callocOrFatal(maxPages, sizeof(size_t));
  size_t *pageLines = callocOrFatal(maxPages, sizeof(size_t));

  // both pages and lines are 0-indexed
  size_t pageIndex = 0;
  size_t lineIndex = 0;
  size_t col = 1;

  // all non-newline (and non-null) chars
  size_t charCount = len - 1;

  // walk through the text, word-by-word
  const char *ptr = typing->text;
  while (*ptr != '\0') {
    bool eol = false;
    bool wordWrap = false;

    // index of the next space, dot, or newline char
    size_t wordEnd = wordEndWrapped(ptr, pageWidth, col);
    char delim = ptr[wordEnd];

    // eol through newline char
    if (delim == '\n') {
      eol = true;
      charCount--;
    }
    // eol through word wrap
    else if (col + wordEnd > pageWidth)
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
      if (pageLines[pageIndex] + 1 >= pageHeight) {
        pageIndex++;
        pageOffsets[pageIndex] = offset;
      }

      // next line
      else
        pageLines[pageIndex]++;
      lineIndex++;
      lineOffsets[lineIndex] = offset;
    }

    // save the wrapped word for the next line
    if (!wordWrap)
      ptr += wordEnd + 1;
  }

  // index of the LAST page/line
  paging->maxPageIndex = pageIndex;
  paging->maxLineIndex = lineIndex;

  paging->pageOffsets = pageOffsets;
  paging->lineOffsets = lineOffsets;
  paging->pageLines = pageLines;

  // update current page
  getPage(typing, paging);

  return charCount;
}

// update current page
void getPage(TypingInfo *typing, const PagingInfo *paging) {
  size_t currPage = typing->currPage;
  size_t lastPage = paging->maxPageIndex;
  size_t offset = paging->pageOffsets[currPage];
  size_t end =
    currPage < lastPage ? paging->pageOffsets[currPage + 1] : typing->textLen - 1;

  // make sure the pages dont start/end with a newline
  while (typing->text[offset] == '\n')
    offset++;
  while (typing->text[end - 1] == '\n')
    end--;

  typing->pageOffset = offset;
  typing->pageSize = end - offset + 1;
}

// find line based on index using binary search
// works because an offset array is already sorted
size_t findLine(size_t pos, const PagingInfo *paging) {
  size_t left = 0;
  size_t right = paging->maxLineIndex;

  // no lines
  if (right == 0)
    return 0;

  size_t mid;
  while (left <= right) {
    mid = (left + right) / 2;

    if (paging->lineOffsets[mid] <= pos)
      left = mid + 1;
    else
      right = mid - 1;
  }

  // return the last line that starts before pos
  return left - 1;
}

size_t getLineLength(size_t line, size_t textLen, const PagingInfo *paging) {
  size_t start = paging->lineOffsets[line];
  size_t lastLine = paging->maxLineIndex;
  size_t end = line < lastLine ? paging->lineOffsets[line + 1] : textLen - 1;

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

  // dont subtract from this stat
  userStats->rawTyped += new.rawTyped;

  states[pos] = state;
}

void calculateTypingStats(TypingStats *tStats, const UserStats *userStats,
                          double elapsedTime) {
  static double prevTime = 0;
  static double prevTyped = 0;

  // NaN and infinity check because userStats->typed can be 0
  double accuracy = 100.0 * userStats->correct / userStats->typed;
  tStats->accuracy = isfinite(accuracy) ? accuracy : 0;

  double progress = 100.0 * userStats->correct / userStats->required;
  tStats->progress = userStats->correct < userStats->required ? progress : 100;
  // no need to calculate the wpm
  if (tStats->progress >= 100)
    goto check;

  // for delta wpm
  double dt = elapsedTime - prevTime;
  double dTyped = userStats->rawTyped - prevTyped;
  prevTime = elapsedTime;
  prevTyped = userStats->rawTyped;

  // arbitrary 5-letter words per minute
  tStats->wpm = (double)dTyped / 5 / dt * 60;
  tStats->avgWpm = (double)userStats->rawTyped / 5 / elapsedTime * 60;

check:
  checkCheating(tStats->wpm);
}
