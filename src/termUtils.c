#include "ansi.h"
#include "termUtils.h"
#include "typingUtils.h"
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

static struct termios old;
static WinSize winSize;

static int maxBufSize = BUFSIZ;

// probably dont want these to be called directly (hence the static)
static void handleSignal(int sig) {
  restoreTerm();
  _exit(sig);
}

static int saveTermState(void) {
  return tcgetattr(getTty(), &old);
}

static int restoreTermState(void) {
  return tcsetattr(getTty(), TCSAFLUSH, &old);
}

// read termios and tcsetattr man pages on how this works
static int disableCanonicalInput(void) {
  struct termios tc;
  if (tcgetattr(getTty(), &tc) == -1)
    return -1;

  tc.c_cc[VMIN] = 1;
  tc.c_cc[VTIME] = 0;
  tc.c_lflag &= ~(ICANON | ECHO);

  return tcsetattr(getTty(), TCSAFLUSH, &tc);
}

// since we read from stdin at the very start it wont be usable at this point
// so, we read from the current program's "stdin"! (/dev/tty)
int getTty(void) {
  static int fd = -1;

  if (fd == -1)
    fd = open("/dev/tty", O_RDWR);

  return fd;
}

void initTerm(void) {
  // save state
  saveScreen();
  if (saveTermState() == -1)
    exit(EXIT_FAILURE);

  if (disableCanonicalInput() == -1)
    exit(EXIT_FAILURE);

  updateWinSize();

  moveCursor(1, 1);
  hideCursor();
  eraseScreen();

  // in case the program doesnt exit normally
  signal(SIGTERM, handleSignal);
  signal(SIGSEGV, handleSignal);
  signal(SIGBUS, handleSignal);
  signal(SIGINT, handleSignal);
  signal(SIGTSTP, handleSignal);
}

// can get called asynchronously, so available functions are limited
// see https://www.man7.org/linux/man-pages/man7/signal-safety.7.html
void restoreTerm(void) {
  // flush any io still being processed
  if (tcflush(getTty(), TCIOFLUSH) == -1)
    _exit(EXIT_FAILURE);

  restoreScreen();
  showCursor();

  // reenable canonical input mode
  if (restoreTermState() == -1)
    _exit(EXIT_FAILURE);

  close(getTty());
}

// polls a single char and, when needed, clears the input buffer
char getCharAndClearBuffer(void) {
  static int currentBufSize = 0;

  char c = getchar();

  if (currentBufSize++ > maxBufSize) {
    currentBufSize = 0;
    tcflush(getTty(), TCIFLUSH);
  }

  return c;
}

void setMaxBufSize(int bufSize) {
  maxBufSize = bufSize;
}

WinSize getWinSize(void) {
  return winSize;
}

void updateWinSize(void) {
  struct winsize ws;
  if (ioctl(getTty(), TIOCGWINSZ, &ws) == -1)
    exit(EXIT_FAILURE);

  winSize.rows = ws.ws_row;
  winSize.cols = ws.ws_col;
}
