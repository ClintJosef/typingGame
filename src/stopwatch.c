#include "stopwatch.h"
#include "ansi.h"
#include "draw.h"
#include "safety.h"
#include "typingUtils.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static pthread_t swThread;

// timespec just stores a number of timeSeconds (time_t) and nanoseconds (unsigned
// long long?)
static struct timespec start;

// atomic basically means these are thread-safe (but not lock-free)
// at the cost of some extra overhead
// for structs its still recommended to access them via atomic_load()
static _Atomic(bool) running;
static _Atomic(bool) stopped;
static _Atomic(UserStats) stats;

static void *stopwatchThread(void *arg);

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
void killStopWatch(void) {
  // make sure this is only called once
  if (stopped)
    return;

  running = false;
  if (pthread_join(swThread, NULL) != 0)
    FATAL();
  stopped = true;
}

// start the stopwatch in a separate thread
void startStopwatch(long long tickMs, int statsTicks) {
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

// convert miliseconds to timespec
void msToTs(long long ms, struct timespec *ts) {
  time_t timeSeconds = ms / 1000;
  unsigned long long nseconds = (ms % 1000) * 1e6;

  ts->tv_sec = timeSeconds;
  ts->tv_nsec = nseconds;
}

// convert timespec to time in seconds
double tsToDouble(const struct timespec *ts) {
  return (double)ts->tv_sec + (double)ts->tv_nsec / 1e9;
}

// format seconds to a time string
// definitely unnecessary but i think its neat
// also, returned string should be freed by the caller
char *formatTime(double timeSeconds) {
  // initial size (tested with INT32_MAX seconds to be big enough)
  static constexpr int MAX_BUF_SIZE = 128;

  int secondsRounded = (int) timeSeconds;

  int years = secondsRounded / SECONDS_PER_YEAR;
  int months = secondsRounded % SECONDS_PER_YEAR / SECONDS_PER_MONTH;
  int days = secondsRounded % SECONDS_PER_MONTH / SECONDS_PER_DAY;
  int hours = secondsRounded % SECONDS_PER_DAY / SECONDS_PER_HOUR;
  int minutes = secondsRounded % SECONDS_PER_HOUR / SECONDS_PER_MINUTE;
  int seconds = secondsRounded % SECONDS_PER_MINUTE;
  int decimal = 100 * (timeSeconds - secondsRounded);

  int currSize = 0;
  char *fmtTime = mallocOrFatal(MAX_BUF_SIZE);

  currSize += years > 0 ? sprintf(fmtTime + currSize, "%02d:", years) : 0;
  currSize += months > 0 ? sprintf(fmtTime + currSize, "%02d:", months) : 0;
  currSize += days > 0 ? sprintf(fmtTime + currSize, "%02d:", days) : 0;
  currSize += hours > 0 ? sprintf(fmtTime + currSize, "%02d:", hours) : 0;
  currSize += minutes > 0 ? sprintf(fmtTime + currSize, "%02d:", minutes) : 0;

  // the seconds should always show
  currSize += sprintf(fmtTime + currSize, "%02d.", seconds);
  currSize += sprintf(fmtTime + currSize, "%02d", decimal);

  // minimum size needed
  fmtTime = reallocOrFatal(fmtTime, currSize + 1);

  return fmtTime;
}

// actual thread
static void *stopwatchThread(void *arg) {
  SWThreadArgs *swArgs = (SWThreadArgs *)arg;

  struct timespec sleepTime;
  msToTs(swArgs->tickMs, &sleepTime);

  struct timespec elapsed;
  double elapsedTime;

  UserStats userStats;
  TypingStats tStats;

  // start the stopwatch
  startTs();

  int ticks = 0;

  // run until killStopWatch is called
  while (running) {
    elapsedTs(&elapsed);
    elapsedTime = tsToDouble(&elapsed);
    char *fmtTime = formatTime(elapsedTime);

    // make sure stdout is safe to write to for this (stopwatch) thread
    flockfile(stdout);

    // first lines should be the stats
    moveCursor(1, 1);
    displayTime(fmtTime);
    displayTypingStats(&tStats);
    fflush(stdout);

    // now allow other threads (main) to write to it
    funlockfile(stdout);
    free(fmtTime);

    // sleep for a tick
    nanosleep(&sleepTime, NULL);
    ticks++;

    // time to recalculate
    if (ticks >= swArgs->statsTicks) {
      userStats = atomic_load(&stats);
      calculateTypingStats(&tStats, &userStats, elapsedTime);
      ticks = 0;
    }
  }

  // cleanup
  free(swArgs);

  return NULL;
}
