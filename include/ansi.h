#ifndef ANSI_H
#define ANSI_H

#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#define RGB_FG(r, g, b) "\033[38;2;" #r ";" #g ";" #b "m"
#define RGB_BG(r, g, b) "\033[48;2;" #r ";" #g ";" #b "m"

#define RED             RGB_FG(255, 0, 0)
#define GREEN           RGB_FG(0, 255, 0)
#define ORANGE_FAINT_FG RGB_FG(128, 88, 0)
#define ORANGE_FG       RGB_FG(255, 160, 0)
#define BLACK_FG        RGB_FG(0, 0, 0)
#define ORANGE_BG       RGB_BG(255, 160, 0)
#define FAINT           ORANGE_FAINT_FG
#define TEXT_COLOR      ORANGE_FG
#define BLOCK_COLOR     ORANGE_BG BLACK_FG
#define CURSOR_COLOR    TEXT_COLOR BOLD UNDERLINE

#define RESET           "\033[0m"
#define BOLD            "\033[1m"
#define ITALIC          "\033[3m"
#define UNDERLINE       "\033[4m"
#define HIDDEN          "\033[?25l"
#define SHOWN           "\033[?25h"
#define ERASE_LINE      "\033[2K"
#define SAVE_SCREEN     "\033[?1049h"
#define RESTORE_SCREEN  "\033[?1049l"
#define ERASE_SCREEN    "\033[2J"

#define WRITE_STDOUT(s) write(STDOUT_FILENO, s, sizeof(s))
#define TEXTF(fmt, ...) printf(TEXT_COLOR fmt RESET __VA_OPT__(,) __VA_ARGS__)

void ansiPrint(int modes, ...);
void moveCursor(size_t cursorPos, size_t col);
void hideCursor(void);
void showCursor(void);
void saveScreen(void);
void restoreScreen(void);
void eraseScreen(void);
void eraseLine(void);
void resetModes(void);

#endif
