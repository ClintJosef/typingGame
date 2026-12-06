#ifndef STOPWATCH_H
#define STOPWATCH_H

#include "typingUtils.h"
#include <time.h>

#define SECONDS_PER_MINUTE  60
#define SECONDS_PER_HOUR    (SECONDS_PER_MINUTE * 60)
#define SECONDS_PER_DAY     (SECONDS_PER_HOUR * 24)
#define SECONDS_PER_MONTH   (SECONDS_PER_DAY * 30)
#define SECONDS_PER_YEAR    (SECONDS_PER_MONTH * 12)

typedef struct {
  long long tickMs;
  int statsTicks; // how many ticks before stats are recalculated
} SWThreadArgs;

void startTs(void);
void elapsedTs(struct timespec *ts);
void killStopWatch(void);
void updateStats(const UserStats *userStats);
void startStopwatch(long long sleepMs, int statsTicks);
void msToTs(long long ms, struct timespec *ts);
char *formatTime(double timeSeconds);
double tsToDouble(const struct timespec * ts);

#endif
