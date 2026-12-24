#include "ansi.h"
#include "args.h"
#include "draw.h"
#include "input.h"
#include "main.h"
#include "safety.h"
#include "stopwatch.h"
#include "termUtils.h"
#include "typingUtils.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// woah
// basically each input mode and their corresponding event handlers
const EventHandler EVENT_HANDLERS[MODE_COUNT][MAX_MODE_HANDLERS] = {
  [NAVIGATE] = {
    handleMovement,
    handlePageFlip,
    NULL,
  },
  [INPUT] = {
    handleDeletion,
    handleInput,
    NULL,
  }
};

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
  startInputThread(MAX_BUF_SIZE, INPUT_TIMEOUT_MS);
  bool cheated = startGame(&ctx);

  // cleanup
  free(text.str);
  destroyGameCtx(&ctx);
  killStopWatch();
  killInputThread();
  endGame(cheated);
}

// main loop
// returns whether or not the user cheated
bool startGame(GameContext *ctx) {
  updateStats(&ctx->userStats);

  // intial text (lock stdout from stopwatch before writing)
  flockfile(stdout);
  drawBox(&ctx->box);
  updateDisplay(ctx->cursor.pos, ctx->mode, &ctx->typing, &ctx->paging,
                &ctx->box);
  fflush(stdout);
  funlockfile(stdout);

  while (!hasWon(&ctx->userStats) && !hasCheated()) {
    InputEvent event;
    if (nextInputEvent(&event) != 0)
      continue;

    // handle event
    switch (event.type) {
    case ESCAPE:
      // just escape was pressed
      if (event.key == 0)
        cycleModes(&ctx->mode);
      break;
    default:
      handleModeEvent(ctx, event);
      break;
    }

    // redraw
    flockfile(stdout);
    updateDisplay(ctx->cursor.pos, ctx->mode, &ctx->typing, &ctx->paging,
                  &ctx->box);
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

  ctx->pagePositions = callocOrFatal(ctx->paging.maxPageIndex + 1,
                                     sizeof(size_t));
  ctx->cursor = (Cursor) {
    .pos = 0,
    .prevPos = 0,
    .savedCol = 0,
  };

  // starting mode
  ctx->mode = STARTING_MODE;
}

void destroyGameCtx(GameContext *ctx) {
  free(ctx->typing.userInput);
  free(ctx->typing.charStates);

  free(ctx->paging.pageOffsets);
  free(ctx->paging.lineOffsets);
  free(ctx->paging.pageLines);

  free(ctx->pagePositions);
}

// cycle between modes (currently input and navigate)
void cycleModes(Mode *mode) {
  *mode = ((*mode) + 1) % MODE_COUNT;
}

// go through each handler for the current mode
// stopping either at the last handler or until the right handler was triggered
void handleModeEvent(GameContext *ctx, InputEvent event) {
  const EventHandler *handler = EVENT_HANDLERS[ctx->mode];
  while (*handler) {
    ReturnEvent ret = (*handler)(ctx, event);
    if (ret != EVENT_NOT_HANDLED)
      break;
    handler++;
  }
}

// assuming the escape code (ESC + '[') was caught beforehand
// otherwise the normal keycodes (ABCD) would also trigger cursor movement
ReturnEvent handleMovement(GameContext *ctx, InputEvent event) {
  bool up = event.key == KEY_CURSOR_UP;         // 'A' (65)
  bool down = event.key == KEY_CURSOR_DOWN;     // 'B' (66)
  bool right = event.key == KEY_CURSOR_RIGHT;   // 'C' (67)
  bool left = event.key == KEY_CURSOR_LEFT;     // 'D' (68)
  // wrong action
  if (!(up || down || right || left))
    return EVENT_NOT_HANDLED;

  int dir = right || down ? 1 : -1;
  bool horizontal = left || right;

  MoveFunc moveFunc = horizontal ? moveX : moveY;
  moveFunc(&ctx->cursor, dir, &ctx->typing, &ctx->paging);

  // movement succeeded
  return EVENT_SUCCEEDED;
}

// only function that actually needs the whole context
// saves the user's current page position, then moves to the next/prev page
ReturnEvent handlePageFlip(GameContext *ctx, InputEvent event) {
  // wrong keybind
  if (event.key != KEY_NEXT_PAGE && event.key != KEY_PREV_PAGE)
    return EVENT_NOT_HANDLED;

  const PagingInfo *paging = &ctx->paging;
  // only one page
  if (paging->maxPageIndex < 1)
    return EVENT_FAILED;

  int dir = event.key == KEY_NEXT_PAGE ? 1 : -1;

  TypingInfo *typing = &ctx->typing;
  Cursor *cursor = &ctx->cursor;
  cursor->prevPos = 0;
  cursor->savedCol = 0;

  // save page position
  ctx->pagePositions[typing->currPage] = cursor->pos - typing->pageOffset;

  // flip page
  typing->currPage = wrap(typing->currPage + dir, 0, paging->maxPageIndex);
  getPage(typing, paging);

  // restore page position, skipping leading newlines
  cursor->pos = typing->pageOffset + ctx->pagePositions[typing->currPage];
  cursor->pos = skipNewlines(cursor->pos, 1, typing);

  // clear the screen
  flockfile(stdout);
  clearBox(&ctx->box);
  funlockfile(stdout);

  // page flip succeeded
  return EVENT_SUCCEEDED;
}

ReturnEvent handleDeletion(GameContext *ctx, InputEvent event) {
  // wrong action
  if (event.type != BACKSPACE)
    return EVENT_NOT_HANDLED;

  Cursor *cursor = &ctx->cursor;
  TypingInfo *typing = &ctx->typing;
  UserStats *userStats = &ctx->userStats;

  if (!withinPage(cursor->pos - 1, typing))
    return EVENT_FAILED;
  cursor->prevPos = cursor->pos;

  // move back while skipping trailing newlines
  cursor->pos = skipNewlines(cursor->pos - 1, -1, typing);

  updateCharStateAndStats(cursor->pos, UNTYPED, typing->charStates, userStats);

  // deletion succeeded
  return EVENT_SUCCEEDED;
}

ReturnEvent handleInput(GameContext *ctx, InputEvent event) {
  // wrong action
  if (event.type != NONE)
    return EVENT_NOT_HANDLED;

  Cursor *cursor = &ctx->cursor;
  TypingInfo *typing = &ctx->typing;
  UserStats *userStats = &ctx->userStats;

  if (!withinPage(cursor->pos, typing))
    return EVENT_FAILED;
  cursor->prevPos = cursor->pos;

  // match chars
  bool matching = event.key == typing->text[cursor->pos];
  CharState state = matching ? CORRECT : INCORRECT;

  // update user data
  updateCharStateAndStats(cursor->pos, state, typing->charStates, userStats);
  typing->userInput[cursor->pos] = event.key;

  // advance cursor
  size_t pageOffset = typing->pageOffset;
  size_t pageEnd = pageOffset + typing->pageSize - 2;
  cursor->pos = wrap(cursor->pos + 1, pageOffset, pageEnd);

  // skip leading newlines
  cursor->pos = skipNewlines(cursor->pos, 1, typing);

  // input succeeded
  return EVENT_SUCCEEDED;
}

void endGame(bool cheated) {
  int msgPos = cheated ? 1 : TEXT_OFFSET - 1;
  const char *MSG = cheated ? "You dirty cheater." : "Done!";

  if (cheated)
    eraseScreen();
  moveCursor(msgPos, 1);
  printf("%s (press esc to exit)", MSG);
  fflush(stdout);

  // esc key
  while (getRawChar() != 27);
}
