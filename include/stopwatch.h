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
// ex. HOURS_24(3900) = 1, but MINUTES_60(3900) = 5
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

void milisleep(int ms);
void startTs(void);
void elapsedTs(struct timespec *ts);
void killStopwatch(void);
void updateStats(const UserStats *userStats);
void waitOnStopwatch(void);
void startStopwatch(unsigned sleepMs, unsigned statsTicks);
const char *formatTime(double timeSeconds);
double tsToDouble(const struct timespec * ts);

#endif
