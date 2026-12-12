#include "ansi.h"
#include "args.h"
#include "draw.h"
#include "main.h"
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
// returns whether or not the user cheated
bool startGame(const char *text) {
  GameContext ctx;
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
      ctx.userPos = handleMovement(c, ctx.userPos, &ctx.typing, &ctx.disp);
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

    // redraw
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
    if (typing->charStates[userPos] != UNTYPED)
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

// assuming the escape char (ESC + '[') was caught beforehand
// returns the new user pos
size_t handleMovement(char c, size_t userPos, const TypingInfo *typing,
                      const DisplayInfo *disp) {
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

  return moveFunc(userPos, dir, typing, disp);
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

  // save page position
  ctx->pagePositions[typing->currPage] = userPos - pageOffset;

  // flip page
  typing->currPage = wrap(typing->currPage + dir, 0, disp->pages);
  userPos = pageOffset = disp->pageOffsets[typing->currPage];
  getPage(typing, disp);

  // restore page position
  ctx->userPos = userPos + ctx->pagePositions[typing->currPage];

  // erase current page from the screen
  flockfile(stdout);
  clearBox(&ctx->box);
  funlockfile(stdout);

  return pageOffset;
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
