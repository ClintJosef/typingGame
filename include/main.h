#ifndef MAIN_H
#define MAIN_H

#include "draw.h" // IWYU pragma: keep
#include "input.h"
#include "termUtils.h"
#include "textGen.h"
#include "typingUtils.h"
#include <stdbool.h>
#include <time.h>

#define CHEAT_THRESHOLD     800

#define MAX_BUF_SIZE        16

#define INPUT_TIMEOUT_MS    10
#define TICK_MS             16
#define STATS_TICKS         30

#define TEXT_OFFSET         4

#define KEY_CURSOR_LEFT     KEY_H
#define KEY_CURSOR_DOWN     KEY_J
#define KEY_CURSOR_UP       KEY_K
#define KEY_CURSOR_RIGHT    KEY_L
#define KEY_PREV_PAGE       KEY_MINUS
#define KEY_NEXT_PAGE       KEY_EQUALS

#define CURRENT_TIME        time(NULL)
#define DEFAULT_TEXT_SIZE \
  ((TextSize) { \
    .paragraphs = 2, \
    .minSntn = 3, \
    .maxSntn = 5, \
    .minWordSntn = 4, \
    .maxWordSntn = 6, \
  })

#define MAX_MODE_HANDLERS   3

typedef enum : unsigned char {
  INPUT = 0,
  NAVIGATE,
  MODE_COUNT,
} Mode;

typedef enum : unsigned char {
  ACTION_SUCCEEDED = 0,
  ACTION_FAILED,
  ACTION_INCORRECT_KEYBIND,
  ACTION_NOT_HANDLED,
} ReturnAction;

typedef struct {
  TypingInfo typing;
  PagingInfo paging;
  UserStats userStats;
  Box box;
  Cursor cursor;
  size_t *pagePositions;
  Mode mode;
} GameContext;

typedef ReturnAction (*ActionHandler)(GameContext *, InputEvent);

extern const ActionHandler ACTION_HANDLERS[MODE_COUNT][MAX_MODE_HANDLERS];

bool startGame(GameContext *ctx);
void createGameCtx(GameContext *ctx, const String *text,
                   const WinSize *winSize);
void destroyGameCtx(GameContext *ctx);
void cycleModes(Mode *mode);
void handleModeEvent(GameContext *ctx, InputEvent event);

ReturnAction handleMovement(GameContext *ctx, InputEvent event);
ReturnAction handlePageFlip(GameContext *ctx, InputEvent event);
ReturnAction handleDeletion(GameContext *ctx, InputEvent event);
ReturnAction handleInput(GameContext *ctx, InputEvent event);

void endGame(bool cheated);

#endif
