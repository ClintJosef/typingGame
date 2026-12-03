#ifndef MAIN_H
#define MAIN_H

#include "textGen.h"
#include <stdbool.h>
#include <time.h>

#define CHEAT_THRESHOLD     800
#define MAX_BUF_SIZE        4
#define TICK_MS             16
#define STATS_TICKS         30
#define TEXT_OFFSET         4

#define CURRENT_TIME        time(NULL)
#define DEFAULT_TEXT_SIZE   \
((TextSize) {               \
  .paragraphs = 2,          \
  .minSntn = 3,             \
  .maxSntn = 5,             \
  .minWordSntn = 4,         \
  .maxWordSntn = 6,         \
})

bool startGame(char *text);
void endGame(bool cheated);

#endif
