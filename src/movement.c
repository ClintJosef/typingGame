#include "movement.h"

// assuming the escape char (ESC + '[') was caught beforehand
size_t handleMovement(char c, size_t pos, const TypingInfo *typing,
                      const DisplayInfo *disp) {
  // ESC + '[' + {A,B,C,D} maps to arrow keys
  // if the escape char wasnt caught then literal ABCD would move the cursor
  bool up = c == 'A';
  bool down = c == 'B';
  bool right = c == 'C';
  bool left = c == 'D';

  if (!(up || down || right || left))
    return pos;

  // woah function pointer
  MoveFunc moveFunc = left || right ? moveX : moveY;

  int dir = right || down ? 1 : -1;
  return moveFunc(pos, dir, typing, disp);
}

// move cursor up/down
size_t moveY(size_t pos, int dir, const TypingInfo *typing,
             const DisplayInfo *disp) {
  static int savedCol = 0;
  static int currPage = 0;

  size_t textLen = typing->textLen;

  // line range of the current page
  int page = typing->currPage;
  int firstLine = findLine(disp->pageOffsets[page], disp);
  int lastLine = firstLine + disp->pageLines[page];

  // save column only within the same page
  if (currPage != page)
    savedCol = 0;
  currPage = page;

  // user position
  size_t line = findLine(pos, disp);
  int col = pos - disp->lineOffsets[line];
  int lineLen = getLineLength(line, textLen, disp);
  if (lineLen > savedCol)
    savedCol = col;

  // go to next/prev line thats not just a newline char
  int newLine = line;
  do {
    newLine = wrap(newLine + dir, firstLine, lastLine);
  }
  while ((lineLen = getLineLength(newLine, textLen, disp)) < 2);

  // if the line is too short (or if exactly on a newline)
  // move to the end of the line instead and save the column
  size_t newPos = disp->lineOffsets[newLine];
  if (lineLen < savedCol || typing->text[newPos + col] == '\n') {
    savedCol = col;
    newPos += lineLen - 2;
  }
  else
    newPos += savedCol;

  return newPos;
}

// move cursor left/right
size_t moveX(size_t pos, int dir, const TypingInfo *typing,
             const DisplayInfo *disp) {
  // skip trailing newlines when moving left
  // handleInput in main takes care of leading newlines
  if (dir < 0)
    while (pos + dir > 0 && typing->text[pos + dir] == '\n')
      dir--;

  size_t pageOffset = disp->pageOffsets[typing->currPage];
  return wrap(pos + dir, pageOffset, pageOffset + typing->pageSize - 1);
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
