#ifndef ANSI_H
#define ANSI_H

#include <stdbool.h>

#define RED                 "\033[31m"
#define GREEN               "\033[38;5;76m"
#define ORANGE_FAINT        "\033[38;5;94m"
#define ORANGE_FG           "\033]10;#ffb000\007"
#define BLACK_BG            "\033]11;#000000\007"
#define RESET_FG            "\033]110\007"
#define RESET_BG            "\033]111\007"
#define FAINT_TEXT          ORANGE_FAINT
#define FOREGROUND          ORANGE_FG
#define BACKGROUND          BLACK_BG

#define RESET               "\033[0m"
#define BOLD                "\033[1m"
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
void setPalette(void);
void resetPalette(void);
void hideCursor(void);
void showCursor(void);
void saveScreen(void);
void restoreScreen(void);
void eraseScreen(void);
void eraseLine(void);
void resetModes(void);
bool isEscaped(char c);

#endif
