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

void moveCursor(int cursorPos, int col) {
  printf("\033[%d;%df", cursorPos, col);
}

void resetModes(void) {
  ansiPrint(1, RESET);
}

void eraseLine(void) {
  ansiPrint(1, ERASE_LINE);
}

// these can just write to stdout directly, regardless of cursor position
void setPalette(void) {
  write(STDOUT_FILENO, FOREGROUND BACKGROUND,
        strlen(FOREGROUND) + strlen(BACKGROUND));
}

void resetPalette(void) {
  write(STDOUT_FILENO, RESET_FG RESET_BG, strlen(RESET_FG) + strlen(RESET_BG));
}

void hideCursor(void) {
  write(STDOUT_FILENO, HIDDEN, strlen(HIDDEN));
}

void showCursor(void) {
  write(STDOUT_FILENO, SHOWN, strlen(SHOWN));
}

void eraseScreen(void) {
  write(STDOUT_FILENO, ERASE_SCREEN, strlen(ERASE_SCREEN));
}

void saveScreen(void) {
  write(STDOUT_FILENO, SAVE_SCREEN, strlen(SAVE_SCREEN));
}

void restoreScreen(void) {
  write(STDOUT_FILENO, RESTORE_SCREEN, strlen(RESTORE_SCREEN));
}

// detect if escape sequence was inputted (arrow keys etc.)
// check if ESC (27) and '[' (91) were pressed first
// this only works if called sequentially
bool isEscaped(char c) {
  static bool escaped = false;
  static bool bracket = false;

  // ESC and '[' pressed -> next call returns true
  if (escaped && c == 91)
    bracket = true;
  else if (bracket) {
    bracket = false;
    return true;
  }

  escaped = c == 27;
  return escaped;
}
