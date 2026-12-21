#include "ansi.h"
#include "args.h"
#include "draw.h"
#include "main.h"
#include "safety.h"
#include "stopwatch.h"
#include "termUtils.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
  String text;
  GameContext ctx;

  // setup
  setCheatThreshold(CHEAT_THRESHOLD);
  setMaxBufSize(MAX_BUF_SIZE);
  setDefaultArgs(CURRENT_TIME, &DEFAULT_TEXT_SIZE);

  text = parseArgs(argc, argv);
  createGameCtx(&ctx, &text, getWinSize());
  initTerm();

  // game itself
  startStopwatch(TICK_MS, STATS_TICKS);
  bool result = startGame(&ctx);

  // cleanup
  free(text.str);
  destroyGameCtx(&ctx);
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
  updateDisplay(ctx->cursor.pos, &ctx->typing, &ctx->paging, &ctx->box);
  fflush(stdout);
  funlockfile(stdout);

  char c;
  bool escaped = false;
  bool isNextPage, isPrevPage, isBackspace, isPrintable;

  while (!hasWon(&ctx->userStats) && !hasCheated()) {
    c = getCharAndClearBuffer();

    // check these first so we dont trigger isPrevPage and isPrintable on
    // the '[' thats part of the escape sequence
    isPrevPage = c == '[' && !escaped;
    isPrintable = isprint(c) && !escaped;

    // catch escape sequence (and check the other flags)
    escaped = detectEscSequence(c);
    isBackspace = c == 127 || c == 8;
    isNextPage = c == ']';

    // cursor/page movement
    if (escaped)
      handleMovement(c, &ctx->cursor, &ctx->typing, &ctx->paging);
    else if (isNextPage || isPrevPage) {
      int dir = isNextPage ? 1 : -1;
      handlePageFlip(ctx, dir);

      // flush input-buffer every page
      clearInputBuffer();
    }

    // actual input
    else if (isBackspace)
      handleDeletion(&ctx->cursor, &ctx->typing, &ctx->userStats);
    else if (isPrintable)
      handleInput(c, &ctx->cursor, &ctx->typing, &ctx->userStats);

    // redraw
    flockfile(stdout);
    updateDisplay(ctx->cursor.pos, &ctx->typing, &ctx->paging, &ctx->box);
    fflush(stdout);
    funlockfile(stdout);

    updateStats(&ctx->userStats);
  }

  // let the stopwatch thread do one more stats calculation
  milisleep(TICK_MS * STATS_TICKS);

  return hasCheated();
}

void createGameCtx(GameContext *ctx, const String *text,
                   const WinSize *winSize) {
  memset(ctx, 0, sizeof(GameContext));

  // lotta game info
  char *input = callocOrFatal(text->len, sizeof(char));
  CharState *charStates = callocOrFatal(text->len, sizeof(CharState));
  ctx->typing = (TypingInfo) {
    .textLen = text->len,
    .currPage = 0,
    .userInput = input,
    .text = text->str,
    .charStates = charStates,
  };

  // paging (stored in PagingInfo) based on the terminal size
  ctx->box = (Box) {
    .x = 1,
    .y = TEXT_OFFSET,
    .width = winSize->cols,
    .height = winSize->rows - TEXT_OFFSET + 1,
  };
  size_t validChars = getPages(&ctx->paging, &ctx->typing, &ctx->box);

  // to be passed to the stopwatch thread for processing
  ctx->userStats = (UserStats) {
    .typed = 0,
    .correct = 0,
    .required = validChars,
  };

  ctx->pagePositions = callocOrFatal(ctx->paging.pages + 1, sizeof(size_t));
  ctx->cursor = (Cursor) {
    .pos = 0,
    .prevPos = 0,
    .savedCol = 0,
  };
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
void handleMovement(char c, Cursor *cursor,
                    const TypingInfo *typing, const PagingInfo *paging) {
  // ESC + '[' + {A,B,C,D} maps to arrow keys
  // if the escape char wasnt caught then literal ABCD would move the cursor
  bool up = c == 'A';
  bool down = c == 'B';
  bool right = c == 'C';
  bool left = c == 'D';
  if (!(up || down || right || left))
    return;

  int dir = right || down ? 1 : -1;
  bool horizontal = left || right;

  MoveFunc moveFunc = horizontal ? moveX : moveY;
  moveFunc(cursor, dir, typing, paging);
}

// only function that actually needs the whole context
// saves the user's current page position, then moves to the next/prev page
void handlePageFlip(GameContext *ctx, int dir) {
  const PagingInfo *paging = &ctx->paging;
  // only one page
  if (paging->pages < 1)
    return;

  TypingInfo *typing = &ctx->typing;
  Cursor *cursor = &ctx->cursor;
  cursor->prevPos = 0;
  cursor->savedCol = 0;

  // save page position
  ctx->pagePositions[typing->currPage] = cursor->pos - typing->pageOffset;

  // flip page
  typing->currPage = wrap(typing->currPage + dir, 0, paging->pages);
  getPage(typing, paging);

  // restore page position, skipping leading newlines
  cursor->pos = typing->pageOffset + ctx->pagePositions[typing->currPage];
  cursor->pos = skipNewlines(cursor->pos, 1, typing);

  // clear the screen
  flockfile(stdout);
  clearBox(&ctx->box);
  funlockfile(stdout);
}

// returns the new user pos
void handleDeletion(Cursor *cursor, TypingInfo *typing,
                    UserStats *userStats) {
  if (!withinPage(cursor->pos - 1, typing))
    return;
  cursor->prevPos = cursor->pos;

  // move back while skipping trailing newlines
  cursor->pos = skipNewlines(cursor->pos - 1, -1, typing);

  updateCharStateAndStats(cursor->pos, UNTYPED, typing->charStates, userStats);
}

// returns the new user pos
void handleInput(char c, Cursor *cursor, TypingInfo *typing,
                 UserStats *userStats) {
  if (!withinPage(cursor->pos, typing))
    return;
  cursor->prevPos = cursor->pos;

  // match chars
  bool matching = c == typing->text[cursor->pos];
  CharState state = matching ? CORRECT : INCORRECT;

  // update user data
  updateCharStateAndStats(cursor->pos, state, typing->charStates, userStats);
  typing->userInput[cursor->pos] = c;
  cursor->pos++;

  // skip leading newlines
  cursor->pos = skipNewlines(cursor->pos, 1, typing);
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
  while (getCharAndClearBuffer() != 27);
}
