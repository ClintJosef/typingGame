#include "ansi.h"
#include "args.h"
#include "draw.h"
#include "main.h"
#include "movement.h"
#include "stopwatch.h"
#include "termUtils.h"
#include "textGen.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char *argv[]) {
  // setup
  setCheatThreshold(CHEAT_THRESHOLD);
  setMaxBufSize(MAX_BUF_SIZE);
  setDefaultSeed(CURRENT_TIME);
  setDefaultTsz(&DEFAULT_TEXT_SIZE);
  char *text = parseArgs(argc, argv);
  init();

  // game itself
  startStopwatch(TICK_MS, STATS_TICKS);
  int result = startGame(text);

  // cleanup
  free(text);
  killStopWatch();
  endGame(result);
  cleanup();
}

// main loop
// return 1 (true) if user cheated
bool startGame(const char *text) {
  GameContext ctx = {0};
  createGameCtx(&ctx, text);

  // intial text (lock stdout from stopwatch before writing)
  flockfile(stdout);
  drawBox(&ctx.box);
  updateDisplay(ctx.userPos, &ctx.typing, &ctx.disp, &ctx.box);
  fflush(stdout);
  funlockfile(stdout);

  char c;
  size_t pageOffset = 0;

  bool hasEscaped = false;
  bool isNextPage, isPrevPage, isBackspace, isPrintable;

  while (!hasWon(&ctx.userStats)) {
    if (pollChar(&c) == 1)
      continue;

    isBackspace = c == 127 || c == 8;
    isNextPage = c == ']' && !hasEscaped;
    isPrevPage = c == '[' && !hasEscaped;
    isPrintable = isprint(c) && !hasEscaped;

    // catch escape sequence
    hasEscaped = isEscaped(c);

    // cursor/page movement
    if (hasEscaped) {
      // ESC + {A,B,C,D} maps to arrow keys
      bool up = c == 'A';
      bool down = c == 'B';
      bool right = c == 'C';
      bool left = c == 'D';

      // only accept these escape sequences (for now)
      if (!(up || down || right || left))
        continue;

      // woah function pointer
      MoveFunc moveFunc = left || right ? moveX : moveY;

      int dir = right || down ? 1 : -1;
      ctx.userPos = moveFunc(ctx.userPos, dir, &ctx.typing, &ctx.disp);
    }
    else if (isNextPage || isPrevPage) {
      int dir = isNextPage ? 1 : -1;
      pageOffset = handlePageFlip(&ctx, dir);
    }

    // actual input
    else if (isBackspace)
      ctx.userPos = handleDeletion(ctx.userPos, pageOffset,
                                   &ctx.typing, &ctx.userStats);
    else if (isPrintable)
      ctx.userPos = handleInput(c, ctx.userPos, pageOffset,
                                &ctx.typing, &ctx.userStats);

    flockfile(stdout);
    updateDisplay(ctx.userPos, &ctx.typing, &ctx.disp, &ctx.box);
    fflush(stdout);
    funlockfile(stdout);

    updateStats(&ctx.userStats);
    if (isCheating())
      break;
  }

  // let the stopwatch breathe
  sleep(1);

  // cleanup
  destroyGameCtx(&ctx);

  return isCheating();
}

void createGameCtx(GameContext *ctx, const char *text) {
  // lotta game info
  size_t size = strlen(text);
  char *input = calloc(size + 1, sizeof(char));
  CharState *charStates = calloc(size, sizeof(CharState));
  ctx->typing = (TypingInfo) {
    .textLen = size,
    .currPage = 0,
    .userInput = input,
    .text = text,
    .charStates = charStates,
  };

  WinSize winSize = getWinSize();
  ctx->box = (Box) {
    .x = 1,
    .y = TEXT_OFFSET,
    .width = winSize.cols,
    .height = winSize.rows - TEXT_OFFSET + 1,
  };
  size_t validChars = getPages(&ctx->disp, &ctx->typing, &ctx->box);

  ctx->userStats = (UserStats) {
    .typed = 0,
    .correct = 0,
    .textLen = validChars,
  };

  ctx->pagePositions = calloc(ctx->disp.pages + 1, sizeof(int));
  ctx->userPos = 0;
}

void destroyGameCtx(GameContext *ctx) {
  free(ctx->typing.userInput);
  free(ctx->typing.charStates);

  free(ctx->disp.pageOffsets);
  free(ctx->disp.lineOffsets);
  free(ctx->disp.pageLines);

  free(ctx->pagePositions);
}

// returns the new user pos
size_t handleDeletion(size_t userPos, size_t pageOffset, TypingInfo *typing,
                      UserStats *userStats) {
  if (userPos - pageOffset < 1)
    return userPos;

  // handle deleting newlines first
  while (userPos - pageOffset > 0 && typing->text[userPos - 1] == '\n')
    userPos--;

  // normal deletion
  if (userPos - pageOffset > 0) {
    userPos--;
    if (typing->charStates[userPos] == CORRECT)
      userStats->correct--;
    userStats->typed--;
    typing->charStates[userPos] = UNTYPED;
  }

  return userPos;
}

// returns the new user pos
size_t handleInput(char c, size_t userPos, size_t pageOffset,
                   TypingInfo *typing, UserStats *userStats) {
  // if the cursor is not within the current page
  if (userPos - pageOffset >= typing->pageSize)
    return userPos;

  // match chars
  if (c == typing->text[userPos]) {
    typing->charStates[userPos] = CORRECT;
    userStats->correct++;
  }
  else
    typing->charStates[userPos] = INCORRECT;

  typing->userInput[userPos] = c;
  userPos++;
  userStats->typed++;

  // skip leading newlines
  while (userPos < typing->textLen && typing->text[userPos] == '\n')
    typing->userInput[userPos++] = '\n';

  return userPos;
}

// only function that actually needs the whole context
// returns the page offset of the new current page
size_t handlePageFlip(GameContext *ctx, int dir) {
  const DisplayInfo *disp = &ctx->disp;
  // only one page
  // page one always at offset 0
  if (disp->pages < 1)
    return 0;

  TypingInfo *typing = &ctx->typing;
  size_t pageOffset = disp->pageOffsets[typing->currPage];
  size_t userPos = ctx->userPos;

  // save cursor position
  ctx->pagePositions[typing->currPage] = userPos - pageOffset;

  // flip page
  typing->currPage = wrap(typing->currPage + dir, 0, disp->pages);
  userPos = pageOffset = disp->pageOffsets[typing->currPage];
  getPage(typing, disp);

  // restore cursor position
  ctx->userPos = userPos + ctx->pagePositions[typing->currPage];

  // erase current page from the screen
  flockfile(stdout);
  clearBox(&ctx->box);
  funlockfile(stdout);

  return pageOffset;
}

// if user typed the whole text correctly
bool hasWon(const UserStats *userStats) {
  return userStats->correct >= userStats->textLen;
}

void endGame(bool cheated) {
  if (cheated) {
    eraseScreen();
    moveCursor(1, 1);
  }

  printf("%s (press esc to exit)", cheated ? "You dirty cheater." : "\nDone!");
  fflush(stdout);

  // esc key
  while (getchar() != 27);
}
