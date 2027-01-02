#include "stopwatch.h"
#include "ansi.h"
#include "draw.h"
#include "safety.h"
#include "termUtils.h"
#include "typingUtils.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// for waitOnStopwatch
static pthread_mutex_t statsMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t statsCond = PTHREAD_COND_INITIALIZER;

// shared between threads (should be protected by the mutex)
static size_t timesRecalced;
static UserStats stats;

// atomic_bool is just a fancy bool that guarantees no data races without
// the need of a mutex (read on 'atomic operations')
static atomic_bool running;

static void *stopwatchThread(void *arg);

// my own sleep (uses unix's select())
void milisleep(int ms) {
  static int invalidFd = -1;

  // since -1 is an invalid fd, this effectively blocks until the timeout
  if (pollFd(1, &invalidFd, ms) < 0)
    FATAL();
}

double getTimeSecs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);

  return tsToDouble(&ts);
}

// call for stopwatch thread to kill itself
void killStopwatch(void) {
  if (!running)
    return;

  running = false;

  // unblock any waiting threads
  pthread_mutex_lock(&statsMutex);
  pthread_cond_broadcast(&statsCond);
  pthread_mutex_unlock(&statsMutex);
}

// start the stopwatch in a separate thread
// only one stopwatch
void startStopwatch(unsigned tickMs, unsigned statsTicks) {
  if (running)
    return;
  running = true;

  SWThreadArgs *swArgs = mallocOrFatal(sizeof(SWThreadArgs));
  swArgs->tickMs = tickMs;
  swArgs->statsTicks = statsTicks;

  // start thread
  pthread_t threadId;
  if (pthread_create(&threadId, NULL, stopwatchThread, swArgs) != 0)
    FATAL();

  // set automatic thread cleanup
  if (pthread_detach(threadId) != 0)
    FATAL();
}

// update stats from other threads
void updateStats(const UserStats *userStats) {
  pthread_mutex_lock(&statsMutex);
  stats = *userStats;
  pthread_mutex_unlock(&statsMutex);
}

// blocks until the next stats recalculation tick
// does nothing if there is no stopwatch thread running
void waitOnStopwatch(void) {
  pthread_mutex_lock(&statsMutex);

  // block
  size_t currCount = timesRecalced;
  while (timesRecalced == currCount && running)
    pthread_cond_wait(&statsCond, &statsMutex);

  pthread_mutex_unlock(&statsMutex);
}

// convert timespec to seconds
double tsToDouble(const struct timespec *ts) {
  return (double)ts->tv_sec + (double)ts->tv_nsec / 1e9;
}

// format seconds to a time string
const char *formatTime(double timeSeconds) {
  // initial size (tested with UINT64_MAX seconds to be big enough)
  static char fmtTime[128];

  TimeUnit wholeSeconds = (TimeUnit) timeSeconds;

  // definitely unnecessary but i think its neat
  TimeUnit years = YEARS(wholeSeconds);
  TimeUnit months = MONTHS_12(wholeSeconds);
  TimeUnit days = DAYS_30(wholeSeconds);
  TimeUnit hours = HOURS_24(wholeSeconds);
  TimeUnit minutes = MINUTES_60(wholeSeconds);
  TimeUnit seconds = SECONDS_60(wholeSeconds);
  TimeUnit decimal = 100 * (timeSeconds - wholeSeconds);

  memset(fmtTime, 0, sizeof(fmtTime));
  size_t currSize = 0;

  currSize += years > 0 ? sprintf(fmtTime + currSize, "%02llu:", years) : 0;
  currSize += months > 0 ? sprintf(fmtTime + currSize, "%02llu:", months) : 0;
  currSize += days > 0 ? sprintf(fmtTime + currSize, "%02llu:", days) : 0;
  currSize += hours > 0 ? sprintf(fmtTime + currSize, "%02llu:", hours) : 0;
  currSize += minutes > 0 ? sprintf(fmtTime + currSize, "%02llu:", minutes) : 0;

  // the seconds should always show
  currSize += sprintf(fmtTime + currSize, "%02llu.", seconds);
  currSize += sprintf(fmtTime + currSize, "%02llu", decimal);

  return fmtTime;
}

// actual thread
static void *stopwatchThread(void *arg) {
  SWThreadArgs *swArgs = arg;
  TypingStats tStats;

  TimeUnit tickMs;
  TimeUnit ticks, statsTicks;
  double start, elapsed;

  const char *timeStr;

  statsTicks = swArgs->statsTicks;
  tickMs = swArgs->tickMs;
  free(swArgs);

  // start the stopwatch
  ticks = 0;
  start = getTimeSecs();
  timeStr = formatTime(0);

  // has to be protected by a mutex
  pthread_mutex_lock(&statsMutex);
  timesRecalced = 0;
  pthread_mutex_unlock(&statsMutex);

  // run until killStopwatch is called
  while (running) {
    elapsed = getTimeSecs() - start;

    // timeStr already points to the static array
    formatTime(elapsed);

    // recalculate
    if (ticks >= statsTicks) {
      pthread_mutex_lock(&statsMutex);

      ticks = 0;
      calculateTypingStats(&tStats, &stats, elapsed);

      // unblock all threads calling waitOnStopwatch
      timesRecalced++;
      pthread_cond_broadcast(&statsCond);

      pthread_mutex_unlock(&statsMutex);
    }

    // make sure stdout is safe to write to for this (stopwatch) thread
    flockfile(stdout);

    // first lines should be the stats
    moveCursor(1, 1);
    displayTime(timeStr);
    displayTypingStats(&tStats);
    fflush(stdout);

    // now allow other threads (main) to write to it
    funlockfile(stdout);

    // next tick
    milisleep(tickMs);
    ticks++;
  }

  return NULL;
}
