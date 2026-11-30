#ifndef ANSI_H
#define ANSI_H

#include <stdbool.h>

#define RED                 "\033[31m"
#define GREEN               "\033[38;5;76m"
#define RESET               "\033[0m"
#define BOLD                "\033[1m"
#define FAINT               "\033[2m"
#define ITALIC              "\033[3m"
#define UNDERLINE           "\033[4m"
#define HIDDEN              "\033[?25l"
#define SHOWN               "\033[?25h"
#define ERASE_LINE          "\033[2K"
#define SAVE_SCREEN         "\033[?1049h"
#define RESTORE_SCREEN      "\033[?1049l"
#define ERASE_SCREEN        "\033[2J"

void ansiPrint(int modes, ...);
void moveCursor(int row, int col);
void hideCursor(void);
void showCursor(void);
void saveScreen(void);
void restoreScreen(void);
void eraseScreen(void);
void eraseLine(void);
void resetModes(void);
bool isEscaped(char c);

#endif
