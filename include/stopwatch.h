#ifndef STOPWATCH_H
#define STOPWATCH_H

#include "typingUtils.h"
#include <time.h>

#define SECONDS_PER_MINUTE  60
#define SECONDS_PER_HOUR    (SECONDS_PER_MINUTE * 60)
#define SECONDS_PER_DAY     (SECONDS_PER_HOUR * 24)
#define SECONDS_PER_MONTH   (SECONDS_PER_DAY * 30)
#define SECONDS_PER_YEAR    (SECONDS_PER_MONTH * 12)

// conversion up to the next unit in time
// ex. HOURS_24(3660) = 1 --> MINUTES_60(3660) = 1
#define YEARS(sec)          ((sec) / SECONDS_PER_YEAR)
#define MONTHS_12(sec)      ((sec) % SECONDS_PER_YEAR / SECONDS_PER_MONTH)
#define DAYS_30(sec)        ((sec) % SECONDS_PER_MONTH / SECONDS_PER_DAY)
#define HOURS_24(sec)       ((sec) % SECONDS_PER_DAY / SECONDS_PER_HOUR)
#define MINUTES_60(sec)     ((sec) % SECONDS_PER_HOUR / SECONDS_PER_MINUTE)
#define SECONDS_60(sec)     ((sec) % SECONDS_PER_MINUTE)

typedef unsigned long long TimeUnit;

typedef struct {
  unsigned tickMs;
  unsigned statsTicks; // how many ticks before stats are recalculated
} SWThreadArgs;

void startTs(void);
void elapsedTs(struct timespec *ts);
void killStopWatch(void);
void updateStats(const UserStats *userStats);
void startStopwatch(unsigned sleepMs, unsigned statsTicks);
void msToTs(TimeUnit ms, struct timespec *ts);
char *formatTime(double timeSeconds);
double tsToDouble(const struct timespec * ts);

#endif
