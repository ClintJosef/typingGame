#ifndef MAIN_H
#define MAIN_H

#include "draw.h" // IWYU pragma: keep
#include "termUtils.h"
#include "textGen.h"
#include "typingUtils.h"
#include <stdbool.h>
#include <time.h>

#define CHEAT_THRESHOLD     800
#define MAX_BUF_SIZE        4
#define TICK_MS             16
#define STATS_TICKS         30
#define TEXT_OFFSET         4

#define CURRENT_TIME        time(NULL)
#define DEFAULT_TEXT_SIZE \
  ((TextSize) { \
    .paragraphs = 2, \
    .minSntn = 3, \
    .maxSntn = 5, \
    .minWordSntn = 4, \
    .maxWordSntn = 6, \
  })

typedef struct {
  TypingInfo typing;
  PagingInfo paging;
  UserStats userStats;
  Box box;

  size_t userPos;
  int *pagePositions;
} GameContext;

bool startGame(GameContext *ctx);
void createGameCtx(GameContext *ctx, const String *text,
                   const WinSize *winSize);
void destroyGameCtx(GameContext *ctx);
size_t handleMovement(char c, size_t userPos,
                      const TypingInfo *typing, const PagingInfo *paging);
void handlePageFlip(GameContext *ctx, int dir);
size_t handleDeletion(size_t userPos, TypingInfo *typing, UserStats *userStats);
size_t handleInput(char c, size_t userPos, TypingInfo *typing,
                   UserStats *userStats);
void endGame(bool cheated);

#endif
