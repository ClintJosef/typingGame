#include "ansi.h"
#include "termUtils.h"
#include "typingUtils.h"
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

static struct termios old;
static WinSize winSize;

static int maxBufSize;
static bool bufSizeSet = false;

static void updateWinSize(void);
static void handleSignal(int sig);

int saveTermState(void) {
  return tcgetattr(getTty(), &old);
}

int restoreTermState(void) {
  return tcsetattr(getTty(), TCSAFLUSH, &old);
}

int disableCanonicalInput(void) {
  // read termios and tcsetattr man pages
  struct termios tc;
  if (tcgetattr(getTty(), &tc) == -1)
    return -1;

  tc.c_cc[VMIN] = 1;
  tc.c_cc[VTIME] = 0;
  tc.c_lflag &= ~(ICANON | ECHO);

  return tcsetattr(getTty(), TCSAFLUSH, &tc);
}

void init(void) {
  // save state before setting input mode
  saveScreen();
  if (saveTermState() == -1)
    exit(EXIT_FAILURE);

  if (disableCanonicalInput() == -1)
    exit(EXIT_FAILURE);

  updateWinSize();

  moveCursor(1, 1);
  hideCursor();
  eraseScreen();

  // in case program doesnt exit normally
  signal(SIGTERM, handleSignal);
  signal(SIGSEGV, handleSignal);
  signal(SIGBUS, handleSignal);
  signal(SIGINT, handleSignal);
  signal(SIGTSTP, handleSignal);
}

// can get called asynchronously, so available functions are limited
// see https://www.man7.org/linux/man-pages/man7/signal-safety.7.html
void cleanup(void) {
  // flush any io still being processed
  if (tcflush(getTty(), TCIOFLUSH) == -1)
    _exit(EXIT_FAILURE);

  // restore terminal and un-hide cursor
  restoreScreen();
  showCursor();

  // reenable canonical input mode
  if (restoreTermState() == -1)
    _exit(EXIT_FAILURE);

  // close /dev/tty
  close(getTty());
}

// since we read from stdin at the very start it wont be usable at this point
// so, we read from the current program's "stdin"! (/dev/tty)
int getTty(void) {
  static int fd = -1;

  if (fd == -1)
    fd = open("/dev/tty", O_RDWR);

  return fd;
}

// polls a single char and then flushes the buffer
// set the buffer size first
int pollChar(char *c) {
  if (!bufSizeSet)
    raise(SIGTERM);

  static int count = 0;
  static struct pollfd pfd = {.fd = -1, .events = POLLIN};

  if (pfd.fd == -1)
    pfd.fd = getTty();

  // block until tty is ready
  int ready = poll(&pfd, 1, -1);
  if (ready == 0 || ready == -1)
    return 1;

  // read from the ready tty
  int n = read(pfd.fd, c, 1);
  if (n == 0 || n == -1)
    return 1;

  // clear the input buffer (paste guard)
  if (count++ > maxBufSize) {
    count = 0;
    if (tcflush(getTty(), TCIFLUSH) == -1)
      return 1;
  }

  return 0;
}

WinSize getWinSize(void) {
  return winSize;
}

void setMaxBufSize(int bufSize) {
  maxBufSize = bufSize;
  bufSizeSet = true;
}

static void updateWinSize(void) {
  struct winsize ws;
  if (ioctl(getTty(), TIOCGWINSZ, &ws) == -1)
    exit(EXIT_FAILURE);

  winSize.rows = ws.ws_row;
  winSize.cols = ws.ws_col;
}

static void handleSignal(int sig) {
  cleanup();
  _exit(sig);
}
