#include "ansi.h"
#include "safety.h"
#include "termUtils.h"
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

static struct termios old;
static WinSize winSize = {};

static size_t maxBufSize = BUFSIZ;
static size_t currentBufSize = 0;
static int ttyFd = -1;

static void saveTermState(void);
static int restoreTermState(void);
static void disableCanonicalInput(void);
static void handleSignal(int sig);

// since we read from stdin at the very start it wont be usable at this point
// so, we read from the current program's "stdin"! (/dev/tty)
int getTty(void) {
  if (ttyFd == -1)
    ttyFd = open("/dev/tty", O_RDWR | O_NONBLOCK);
  // if open() failed
  if (ttyFd == -1)
    FATAL();

  return ttyFd;
}

// alternative to poll() using select() since polling /dev/tty on macos is broken for some reason
// timeout is in miliseconds, waits indefinitely if timeout < 0
int pollFd(size_t nfds, int fds[nfds], int timeout) {
  fd_set readFds, writeFds;
  for (size_t i = 0; i < nfds; i++) {
    FD_SET(fds[i], &readFds);
    FD_SET(fds[i], &writeFds);
  }

  // translate timeout into a timeval struct
  struct timeval tv = {
    .tv_sec = timeout / 1000,
    .tv_usec = timeout % 1000 * 1000,
  };

  // pass in a null pointer if timeout < 0 (waits indefinitely)
  struct timeval *ptv = timeout < 0 ? NULL : &tv;
  return select(nfds, &readFds, &writeFds, NULL, ptv);
}

// prepare terminal for the game
// restoreTerm is automatically called on any form of program exit
void initTerm(void) {
  // save state
  saveScreen();
  saveTermState();

  // setup
  disableCanonicalInput();
  moveCursor(1, 1);
  hideCursor();
  eraseScreen();

  // in case the program doesnt exit normally
  signal(SIGTERM, handleSignal);
  signal(SIGSEGV, handleSignal);
  signal(SIGBUS, handleSignal);
  signal(SIGINT, handleSignal);
  signal(SIGTSTP, handleSignal);

  atexit(restoreTerm);
}

// can get called asynchronously, so available functions are limited
// see https://www.man7.org/linux/man-pages/man7/signal-safety.7.html
void restoreTerm(void) {
  // flush any io still being processed
  tcflush(getTty(), TCIOFLUSH);

  restoreScreen();
  showCursor();

  // reenable canonical input mode
  restoreTermState();

  close(getTty());
  ttyFd = -1;
}

// reads a char independent of the input buffer
char getRawChar(void) {
  char c;
  read(getTty(), &c, 1);

  return c;
}

// reads the amount of bytes from /dev/tty (until a given timeout)
// when needed, clears the input buffer
// returns the amount of bytes read
ssize_t readAndClearBuffer(size_t size, char buf[size], int timeout) {
  // wait for /dev/tty to be ready
  if (ttyFd == -1)
    return 0;
  if (pollFd(1, &ttyFd, timeout) == -1)
    FATAL();

  // read bytes into the buffer
  ssize_t n = read(getTty(), buf, size);
  if (n <= 0)
    return n;

  currentBufSize += n;
  if (currentBufSize > maxBufSize)
    clearInputBuffer();

  return n;
}

void clearInputBuffer(void) {
  currentBufSize = 0;
  tcflush(getTty(), TCIFLUSH);
}

void setMaxBufSize(size_t bufSize) {
  maxBufSize = bufSize;
}

const WinSize *getWinSize(void) {
  if (winSize.cols < 1 || winSize.rows < 1)
    updateWinSize();
  return &winSize;
}

void updateWinSize(void) {
  struct winsize ws;
  if (ioctl(getTty(), TIOCGWINSZ, &ws) == -1)
    FATAL();

  winSize.rows = ws.ws_row;
  winSize.cols = ws.ws_col;
}

static void saveTermState(void) {
  if (tcgetattr(getTty(), &old) == -1)
    FATAL();
}

// cant call FATAL() since its not async-signal-safe
static int restoreTermState(void) {
  return tcsetattr(getTty(), TCSAFLUSH, &old);
}

// read termios and tcsetattr man pages on how this works

static void disableCanonicalInput(void) {
  struct termios tc;
  if (tcgetattr(getTty(), &tc) == -1)
    FATAL();

  tc.c_cc[VMIN] = 1;
  tc.c_cc[VTIME] = 0;
  tc.c_lflag &= ~(ICANON | ECHO);

  if (tcsetattr(getTty(), TCSAFLUSH, &tc) == -1)
    FATAL();
}

static void handleSignal(int sig) {
  restoreTerm();

  // apparently signals start at exit code 129
  // but their numbering (see 'trap -l') starts at 1?
  _exit(128 + sig);
}
