#include "input.h"
#include "safety.h"
#include "termUtils.h"
#include <ctype.h>
#include <pthread.h>
#include <string.h>
#include <stdatomic.h>
#include <unistd.h>

// since we arent waiting for input in the main thread we need some other way to block it
// behold, our way to block it
static pthread_mutex_t inputMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t inputCond = PTHREAD_COND_INITIALIZER;

static _Atomic(bool) running = false;

// global event queue
static EventQueue queue;

static void pushInputEvent(InputEvent event);
static void createEventQueue(size_t size);
static void destroyEventQueue(void);
static void ensureQueueInitialized(void);
static void parseInputBuffer(ssize_t bytesRead, size_t queueSize,
                             const char buf[queueSize]);
static void *inputThread(void *args);

// start the input thread (reads from /dev/tty) in the background
// timeout is in miliseconds
// queue size must be greater than 0 (duh)
void startInputThread(size_t queueSize, int timeout) {
  running = true;

  // create event queue for the thread to use
  createEventQueue(queueSize);

  InputThreadArgs *inputArgs = mallocOrFatal(sizeof(InputThreadArgs));
  inputArgs->timeout = timeout;
  inputArgs->bufSize = queueSize;

  // start thread
  pthread_t threadId;
  if (pthread_create(&threadId, NULL, inputThread, inputArgs) != 0)
    FATAL();

  // set automatic thread cleanup
  if (pthread_detach(threadId) != 0)
    FATAL();
}

// call for input thread to kill itself
void killInputThread(void) {
  if (!running)
    return;
  running = false;

  // unblock any waiting threads
  pthread_mutex_lock(&inputMutex);
  pthread_cond_broadcast(&inputCond);
  pthread_mutex_unlock(&inputMutex);

  // cleanup
  destroyEventQueue();
}

// blocks until an event was received
// returns 0 on success, -1 if the input thread stopped/was never run
int nextInputEvent(InputEvent *event) {
  pthread_mutex_lock(&inputMutex);
  ensureQueueInitialized();

  // block
  while (queue.len == 0 && running)
    pthread_cond_wait(&inputCond, &inputMutex);

  // no thread running/thread stopped
  if (!running) {
    pthread_mutex_unlock(&inputMutex);
    return -1;
  }

  // FIFO
  *event = queue.events[queue.head];
  queue.head = (queue.head + 1) % queue.capac;
  queue.len--;

  pthread_mutex_unlock(&inputMutex);
  return 0;
}

static void pushInputEvent(InputEvent event) {
  pthread_mutex_lock(&inputMutex);
  ensureQueueInitialized();

  // ignore newest events on queue overflow
  if (queue.len >= queue.capac) {
    pthread_mutex_unlock(&inputMutex);
    return;
  }

  // FIFO
  queue.events[queue.tail] = event;
  queue.tail = (queue.tail + 1) % queue.capac;
  queue.len++;

  // unblock all threads calling nextInputEvent
  pthread_cond_broadcast(&inputCond);
  pthread_mutex_unlock(&inputMutex);
}

// creates input event queue with the given size
// should only be called once by the input thread
static void createEventQueue(size_t size) {
  pthread_mutex_lock(&inputMutex);

  if (size == 0) {
    pthread_mutex_unlock(&inputMutex);
    fatal("queue size too small!");
  }
  queue.events = mallocOrFatal(size * sizeof(InputEvent));
  queue.capac = size;

  pthread_mutex_unlock(&inputMutex);
}

static void destroyEventQueue(void) {
  pthread_mutex_lock(&inputMutex);

  free(queue.events);
  queue.capac = queue.len = queue.head = queue.tail = 0;

  pthread_mutex_unlock(&inputMutex);
}

static void ensureQueueInitialized(void) {
  if (queue.capac == 0)
    fatal("event queue uninitialized!");
}

// parse raw bytes and convert them into input events
static void parseInputBuffer(ssize_t bytesRead, size_t queueSize,
                             const char buf[queueSize]) {
  if (bytesRead <= 0)
    return;

  size_t i = 0;
  size_t n = bytesRead;
  while (i < n && i < queueSize) {
    InputEvent event = {};

    char c = buf[i];

    // ESC
    if (c == 27) {
      event.type = ESCAPE;
      i++;

      // CSI escape sequence (ESC + '[' + ...)
      // this only catches the next character (enough for arrow keys)
      if (i + 1 < n && buf[i] == '[') {
        event.key = buf[i + 1];
        i += 2;
      }
    }

    // CTRL + ...
    else if (c > 0 && c < 27) {
      event.type = CONTROL;
      event.key = c;
      i++;
    }

    // BACKSPACE
    else if (c == 127 || c == 8) {
      event.type = BACKSPACE;
      i++;
    }

    // any other ascii character
    else {
      event.key = isprint(c) ? c : 0;
      i++;
    }

    if (event.type != NONE || event.key != 0)
      pushInputEvent(event);
  }
}

// actual thread
static void *inputThread(void *args) {
  InputThreadArgs *inputArgs = args;

  int timeout = inputArgs->timeout;
  size_t bufSize = inputArgs->bufSize;
  free(inputArgs);

  // raw inputted bytes to be read from the user
  char buf[bufSize];

  // run until killInputThread is called
  while (running) {
    memset(buf, 0, bufSize);
    ssize_t n = readAndClearBuffer(bufSize, buf, timeout);
    parseInputBuffer(n, bufSize, buf);
  }

  return NULL;
}
