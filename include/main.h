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
#define STARTING_MODE       INPUT

typedef enum : unsigned char {
  EVENT_SUCCEEDED = 0,
  EVENT_FAILED,
  EVENT_NOT_HANDLED,
} ReturnEvent;

typedef struct {
  TypingInfo typing;
  PagingInfo paging;
  UserStats userStats;
  Box box;
  Cursor cursor;
  size_t *pagePositions;
  Mode mode;
} GameContext;

typedef ReturnEvent (*EventHandler)(GameContext *, InputEvent);

extern const EventHandler EVENT_HANDLERS[MODE_COUNT][MAX_MODE_HANDLERS];

bool startGame(GameContext *ctx);
void createGameCtx(GameContext *ctx, const String *text,
                   const WinSize *winSize);
void destroyGameCtx(GameContext *ctx);
void cycleModes(Mode *mode);
void handleModeEvent(GameContext *ctx, InputEvent event);

ReturnEvent handleMovement(GameContext *ctx, InputEvent event);
ReturnEvent handlePageFlip(GameContext *ctx, InputEvent event);
ReturnEvent handleDeletion(GameContext *ctx, InputEvent event);
ReturnEvent handleInput(GameContext *ctx, InputEvent event);

void endGame(bool cheated);

#endif
