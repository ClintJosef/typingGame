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

#define KEY_CURSOR_UP       UP_ARROW
#define KEY_CURSOR_DOWN     DOWN_ARROW
#define KEY_CURSOR_RIGHT    RIGHT_ARROW
#define KEY_CURSOR_LEFT     LEFT_ARROW
#define KEY_PREV_PAGE       CTRL_H
#define KEY_NEXT_PAGE       CTRL_L

#define CURRENT_TIME        time(NULL)
#define DEFAULT_TEXT_SIZE \
  ((TextSize) { \
    .paragraphs = 2, \
    .minSntn = 3, \
    .maxSntn = 5, \
    .minWordSntn = 4, \
    .maxWordSntn = 6, \
  })

typedef enum : unsigned char {
  INPUT,
  NAVIGATE,
} Mode;

typedef struct {
  TypingInfo typing;
  PagingInfo paging;
  UserStats userStats;
  Box box;
  Cursor cursor;
  size_t *pagePositions;
  Mode mode;
} GameContext;

bool startGame(GameContext *ctx);
void createGameCtx(GameContext *ctx, const String *text,
                   const WinSize *winSize);
void destroyGameCtx(GameContext *ctx);
void handleMovement(char c, Cursor *cursor,
                    const TypingInfo *typing, const PagingInfo *paging);
void handlePageFlip(char c, GameContext *ctx);
void handleDeletion(Cursor *cursor, TypingInfo *typing, UserStats *userStats);
void handleInput(char c, Cursor *cursor,
                 TypingInfo *typing, UserStats *userStats);
void endGame(bool cheated);

#endif
