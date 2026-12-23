#include "ansi.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

// woah, variadic function
// first arg has to be how many args were passed (minus one)
// note that this doesnt work for plain char's
// this is pretty much just a really bad printf that i thought was cool
void ansiPrint(int modes, ...) {
  va_list args;
  va_start(args, modes);

  for (int i = 0; i < modes; i++) {
    char *mode = va_arg(args, char *);
    printf("%s", mode);
  }

  va_end(args);
}

void moveCursor(size_t cursorPos, size_t col) {
  printf("\033[%zu;%zuf", cursorPos, col);
}

void resetModes(void) {
  ansiPrint(1, RESET);
}

void eraseLine(void) {
  ansiPrint(1, ERASE_LINE);
}

// these can just write to stdout directly, regardless of cursor position
void hideCursor(void) {
  WRITE_STDOUT(HIDDEN);
}

void showCursor(void) {
  WRITE_STDOUT(SHOWN);
}

void eraseScreen(void) {
  WRITE_STDOUT(ERASE_SCREEN);
}

void saveScreen(void) {
  WRITE_STDOUT(SAVE_SCREEN);
}

void restoreScreen(void) {
  WRITE_STDOUT(RESTORE_SCREEN);
}
