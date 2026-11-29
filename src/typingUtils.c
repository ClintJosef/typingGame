#include "ansi.h"
#include "draw.h"
#include "termUtils.h"
#include "typingUtils.h"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>

const Colors COLORS = {
  .untyped = "\033[2m", .incorrect = "\033[31m", .correct = "\033[38;5;76m"
};

// max wpm limit before it thinks user is cheating (can be set)
static int cheatThreshold = INT32_MAX;
static _Atomic(bool) cheating = false;

void setCheatThreshold(int threshold) {
  cheatThreshold = threshold;
}

void setCheating(void) {
  cheating = true;
}

bool isCheating(void) {
  return cheating;
}

const char *getCharColor(CharState charState) {
  switch (charState) {
  case INCORRECT:
    return COLORS.incorrect;
    break;
  case CORRECT:
    return COLORS.correct;
    break;
  default:
    return COLORS.untyped;
  }
}

// basically calculates text metadata (DisplayInfo)
// returns the count of non-newline characters
size_t getPages(DisplayInfo *disp, const TypingInfo *typing, const Box *box) {
  int pageHeight = box->height - 2;
  int pageWidth = box->width;
  size_t len = typing->textLen;
  size_t maxPages = len / pageHeight;

  size_t *lineOffsets = calloc(len, sizeof(size_t));
  size_t *pageOffsets = calloc(maxPages, sizeof(size_t));
  int *pageLines = calloc(maxPages, sizeof(int));

  // page 0 line 0 at offset of 0
  // count up from there
  int pages = 1;
  int lines = 1;
  int col = 0;

  // all non-newline chars
  size_t charCount = 0;

  for (size_t i = 0; i < len; i++) {
    bool eol = false;

    // eol through newline char
    if (typing->text[i] == '\n')
      eol = true;
    else {
      col++;
      charCount++;

      // eol through line wraparound (cols reached)
      eol = col >= pageWidth;
    }

    // end of line
    if (eol) {
      col = 0;

      // next line/page start
      size_t offset = i + 1;

      // next page
      if (pageLines[pages - 1] >= pageHeight) {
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

  // since pages start at page 0, these are both 1 extra by the end of the loop
  disp->pages = pages - 1;
  disp->lines = lines - 1;

  disp->pageOffsets = pageOffsets;
  disp->lineOffsets = lineOffsets;
  disp->pageLines = pageLines;
  disp->pageHeight = pageHeight;

  return charCount;
}

// update current page
void getPage(TypingInfo *typing, const DisplayInfo *disp) {
  int currPage = typing->currPage;
  int pages = disp->pages;
  size_t offset = disp->pageOffsets[currPage];
  size_t end =
    currPage < pages ? disp->pageOffsets[currPage + 1] : typing->textLen;

  typing->page = &typing->text[offset];
  typing->pageSize = end - offset;
}

// find line based on index using binary search
// works because an offset array is already sorted
int findLine(size_t pos, const DisplayInfo *disp) {
  int left = 0;
  int right = disp->lines;
  int mid;

  while (left <= right) {
    mid = (left + right) / 2;

    if (disp->lineOffsets[mid] <= pos)
      left = mid + 1;
    else
      right = mid - 1;
  }

  // return last line whose offset <= pos
  return left - 1;
}

int getLineLength(int line, size_t textLen, const DisplayInfo *disp) {
  size_t start = disp->lineOffsets[line];
  size_t end = line < disp->lines ? disp->lineOffsets[line + 1] : textLen;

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

  tStats->accuracy = (double)userStats->correct / userStats->typed * 100;
  tStats->progress = (double)userStats->typed / userStats->textLen * 100;

  // exit if user is "typing" too fast
  if (tStats->wpm >= cheatThreshold)
    setCheating();
}
