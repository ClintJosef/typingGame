#include "ansi.h"
#include "args.h"
#include "draw.h"
#include "main.h"
#include "safety.h"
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
  setDefaultArgs(CURRENT_TIME, &DEFAULT_TEXT_SIZE);

  char *text = parseArgs(argc, argv);
  WinSize winSize = getWinSize();
  GameContext ctx = createGameCtx(text, &winSize);
  initTerm();

  // game itself
  startStopwatch(TICK_MS, STATS_TICKS);
  int result = startGame(&ctx);

  // cleanup
  free(text);
  killStopWatch();
  endGame(result);
  restoreTerm();
}

// main loop
// returns whether or not the user cheated
bool startGame(GameContext *ctx) {
  updateStats(&ctx->userStats);

  // intial text (lock stdout from stopwatch before writing)
  flockfile(stdout);
  drawBox(&ctx->box);
  updateDisplay(ctx->userPos, &ctx->typing, &ctx->paging, &ctx->box);
  fflush(stdout);
  funlockfile(stdout);

  char c;
  bool hasEscaped = false;
  bool isNextPage, isPrevPage, isBackspace, isPrintable;

  while (!hasWon(&ctx->userStats)) {
    c = getCharAndClearBuffer();

    // check these first so we dont trigger isPrevPage and isPrintable on
    // the '[' thats part of the escape sequence
    isPrevPage = c == '[' && !hasEscaped;
    isPrintable = isprint(c) && !hasEscaped;

    // catch escape sequence (and check the other flags)
    hasEscaped = isEscaped(c);
    isBackspace = c == 127 || c == 8;
    isNextPage = c == ']' && !hasEscaped;

    // cursor/page movement
    if (hasEscaped)
      ctx->userPos = handleMovement(c, ctx->userPos, &ctx->typing, &ctx->paging);
    else if (isNextPage || isPrevPage) {
      int dir = isNextPage ? 1 : -1;
      handlePageFlip(ctx, dir);
    }

    // actual input
    else if (isBackspace)
      ctx->userPos = handleDeletion(ctx->userPos, &ctx->typing, &ctx->userStats);
    else if (isPrintable)
      ctx->userPos = handleInput(c, ctx->userPos, &ctx->typing, &ctx->userStats);

    // redraw
    flockfile(stdout);
    updateDisplay(ctx->userPos, &ctx->typing, &ctx->paging, &ctx->box);
    fflush(stdout);
    funlockfile(stdout);

    updateStats(&ctx->userStats);
    if (isCheating())
      break;
  }

  // give the stopwatch thread some time to process the user stats
  sleep(1);

  return isCheating();
}

GameContext createGameCtx(const char *text, const WinSize *winSize) {
  GameContext ctx;

  // lotta game info
  size_t size = strlen(text);
  char *input = callocOrFatal(size + 1, sizeof(char));
  CharState *charStates = callocOrFatal(size, sizeof(CharState));
  ctx.typing = (TypingInfo) {
    .textLen = size,
    .currPage = 0,
    .userInput = input,
    .text = text,
    .charStates = charStates,
  };

  // paging (stored in PagingInfo) based on the terminal size
  ctx.box = (Box) {
    .x = 1,
    .y = TEXT_OFFSET,
    .width = winSize->cols,
    .height = winSize->rows - TEXT_OFFSET + 1,
  };
  size_t validChars = getPages(&ctx.paging, &ctx.typing, &ctx.box);

  // to be passed to the stopwatch thread for processing
  ctx.userStats = (UserStats) {
    .typed = 0,
    .correct = 0,
    .required = validChars,
  };

  ctx.pagePositions = callocOrFatal(ctx.paging.pages + 1, sizeof(int));
  ctx.userPos = 0;

  return ctx;
}

void destroyGameCtx(GameContext *ctx) {
  free(ctx->typing.userInput);
  free(ctx->typing.charStates);

  free(ctx->paging.pageOffsets);
  free(ctx->paging.lineOffsets);
  free(ctx->paging.pageLines);

  free(ctx->pagePositions);
}

// assuming the escape char (ESC + '[') was caught beforehand
// returns the new user pos
size_t handleMovement(char c, size_t userPos, const TypingInfo *typing,
                      const PagingInfo *paging) {
  // ESC + '[' + {A,B,C,D} maps to arrow keys
  // if the escape char wasnt caught then literal ABCD would move the cursor
  bool up = c == 'A';
  bool down = c == 'B';
  bool right = c == 'C';
  bool left = c == 'D';

  if (!(up || down || right || left))
    return userPos;

  MoveFunc moveFunc = left || right ? moveX : moveY;
  int dir = right || down ? 1 : -1;

  return moveFunc(userPos, dir, typing, paging);
}

// only function that actually needs the whole context
// saves the user's current page position, then moves to the next/prev page
void handlePageFlip(GameContext *ctx, int dir) {
  const PagingInfo *paging = &ctx->paging;
  // only one page
  if (paging->pages < 1)
    return;

  TypingInfo *typing = &ctx->typing;

  // save page position
  ctx->pagePositions[typing->currPage] = ctx->userPos - typing->pageOffset;

  // flip page
  typing->currPage = wrap(typing->currPage + dir, 0, paging->pages);
  getPage(typing, paging);

  // restore page position (and skip leading newlines)
  ctx->userPos = typing->pageOffset + ctx->pagePositions[typing->currPage];
  while (typing->text[ctx->userPos] == '\n')
    ctx->userPos++;

  // erase current page from the screen
  flockfile(stdout);
  clearBox(&ctx->box);
  funlockfile(stdout);
}

// returns the new user pos
size_t handleDeletion(size_t userPos, TypingInfo *typing,
                      UserStats *userStats) {
  size_t pageOffset = typing->pageOffset;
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
    if (typing->charStates[userPos] != UNTYPED)
      userStats->typed--;
    typing->charStates[userPos] = UNTYPED;
  }

  return userPos;
}

// returns the new user pos
size_t handleInput(char c, size_t userPos, TypingInfo *typing,
                   UserStats *userStats) {
  size_t pageOffset = typing->pageOffset;

  // if the cursor is not within the current page
  if (userPos - pageOffset >= typing->pageSize || userPos < pageOffset)
    return userPos;

  // check if this position has already been visited
  CharState prevState = typing->charStates[userPos];
  switch (prevState) {
  case UNTYPED:
    break;
  case CORRECT:
    userStats->correct--;
  case INCORRECT:
    userStats->typed--;
    break;
  }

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

void endGame(bool cheated) {
  int msgPos = cheated ? 1 : TEXT_OFFSET - 1;
  char *msg = cheated ? "You dirty cheater." : "Done!";

  if (cheated)
    eraseScreen();
  moveCursor(msgPos, 1);
  printf("%s (press esc to exit)", msg);
  fflush(stdout);

  // esc key
  while (getchar() != 27);
}
