#ifndef ANSI_H
#define ANSI_H

#include <stdbool.h>

#define RED                 "\033[31m"
#define GREEN               "\033[38;5;76m"
#define YELLOW              "\033[33m"
#define RESET               "\033[0m"
#define BOLD                "\033[1m"
#define FAINT               "\033[2m"
#define ITALIC              "\033[3m"
#define UNDERLINE           "\033[4m"
#define HIDDEN              "\033[?25l"
#define SHOWN               "\033[?25h"
#define CUR_HOME            "\033[H"
#define SAVE_CUR            "\033[s"
#define RESTORE_CUR         "\033[u"
#define ERASE_LINE          "\033[2K"
#define SAVE_SCREEN         "\033[?1049h"
#define RESTORE_SCREEN      "\033[?1049l"
#define ERASE_SCREEN        "\033[2J"
#define ERASE_CUR_TO_END    "\033[0J"

void ansiPrint(int modes, ...);
void moveCursor(int row, int col);
void moveToCol(int col);
void hideCursor(void);
void showCursor(void);
void saveScreen(void);
void restoreScreen(void);
void eraseScreen(void);
void eraseCurToEnd(void);
void eraseLine(void);
void resetModes(void);
bool isEscaped(char c);

#endif
