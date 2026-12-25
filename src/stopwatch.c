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

static pthread_t swThread;

// timespec just stores a number of seconds and nanoseconds
static struct timespec start;

// atomic basically means these are thread-safe (but not lock-free)
// at the cost of some extra overhead
// structs should be accessed via atomic_load
static _Atomic(bool) running;
static _Atomic(bool) stopped;
static _Atomic(UserStats) stats;

static void *stopwatchThread(void *arg);

// my own sleep (uses unix's select())
void milisleep(int ms) {
  static int invalidFd = -1;

  // since -1 is an invalid fd, this effectively blocks until the timeout
  if (pollFd(1, &invalidFd, ms) < 0)
    FATAL();
}

// set a timestamp
void startTs(void) {
  // basically just a higher resolution time()
  // also ignores changes to the system clock
  clock_gettime(CLOCK_MONOTONIC, &start);
}

// wall clock time since startTs() was called
void elapsedTs(struct timespec *ts) {
  clock_gettime(CLOCK_MONOTONIC, ts);

  ts->tv_sec -= start.tv_sec;
  ts->tv_nsec -= start.tv_nsec;
  if (ts->tv_nsec < 0) {
    ts->tv_sec--;
    ts->tv_nsec += 1e9;
  }
}

// call for stopwatch thread to kill itself
void killStopwatch(void) {
  // should only be called once
  if (stopped)
    return;

  running = false;
  if (pthread_join(swThread, NULL) != 0)
    FATAL();
  stopped = true;
}

// start the stopwatch in a separate thread
void startStopwatch(unsigned tickMs, unsigned statsTicks) {
  running = true;
  stopped = false;

  SWThreadArgs *swArgs = mallocOrFatal(sizeof(SWThreadArgs));
  swArgs->tickMs = tickMs;
  swArgs->statsTicks = statsTicks;

  if (pthread_create(&swThread, NULL, stopwatchThread, swArgs) != 0)
    FATAL();
}

// update stats from other threads
void updateStats(const UserStats *userStats) {
  stats = *userStats;
}

// convert timespec to seconds
double tsToDouble(const struct timespec *ts) {
  return (double)ts->tv_sec + (double)ts->tv_nsec / 1e9;
}

// format seconds to a time string
// returned string should be freed by the caller
void formatAndDisplayTime(double timeSeconds) {
  // initial size (tested with INT64_MAX seconds to be big enough)
  static char fmtTime[128] = {};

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

  // output formatted time
  displayTime(fmtTime);
}

// actual thread
static void *stopwatchThread(void *arg) {
  SWThreadArgs *swArgs = arg;
  UserStats userStats;
  TypingStats tStats;

  struct timespec elapsed;
  TimeUnit tickMs;
  TimeUnit ticks, statsTicks;

  statsTicks = swArgs->statsTicks;
  tickMs = swArgs->tickMs;
  free(swArgs);

  // start the stopwatch
  startTs();
  ticks = 0;

  // run until killStopwatch is called
  while (running) {
    elapsedTs(&elapsed);
    double elapsedTime = tsToDouble(&elapsed);

    // recalculate
    if (ticks >= statsTicks) {
      ticks = 0;
      userStats = atomic_load(&stats);
      calculateTypingStats(&tStats, &userStats, elapsedTime);
    }

    // make sure stdout is safe to write to for this (stopwatch) thread
    flockfile(stdout);

    // first lines should be the stats
    moveCursor(1, 1);
    formatAndDisplayTime(elapsedTime);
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
