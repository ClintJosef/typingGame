#ifndef ANSI_H
#define ANSI_H

#include <stdbool.h>
#include <unistd.h>

// osc takes hex, ansi takes rgb (for some reason)
#define THEME_BG(hex)   "\033]11;" hex "\007"
#define THEME_FG(hex)   "\033]10;" hex "\007"
#define RGB_FG(r, g, b) "\033[38;2;" #r ";" #g ";" #b "m"

#define RED             RGB_FG(255, 0, 0)
#define GREEN           RGB_FG(0, 255, 0)
#define ORANGE_FAINT    RGB_FG(128, 88, 0)
#define ORANGE_FG       THEME_FG("#ffb000")
#define BLACK_BG        THEME_BG("#000000")
#define FAINT           ORANGE_FAINT
#define THEME           ORANGE_FG BLACK_BG

#define RESET_FG        "\033]110\007"
#define RESET_BG        "\033]111\007"
#define RESET           "\033[0m"
#define RESET_THEME     RESET_FG RESET_BG

#define BOLD            "\033[1m"
#define ITALIC          "\033[3m"
#define UNDERLINE       "\033[4m"
#define HIDDEN          "\033[?25l"
#define SHOWN           "\033[?25h"
#define ERASE_LINE      "\033[2K"
#define SAVE_SCREEN     "\033[?1049h"
#define RESTORE_SCREEN  "\033[?1049l"
#define ERASE_SCREEN    "\033[2J"

#define WRITE_STDOUT(s) write(STDOUT_FILENO, s, sizeof(s) + 1)

void ansiPrint(int modes, ...);
void moveCursor(int row, int col);
void setTheme(void);
void resetTheme(void);
void hideCursor(void);
void showCursor(void);
void saveScreen(void);
void restoreScreen(void);
void eraseScreen(void);
void eraseLine(void);
void resetModes(void);
bool isEscaped(char c);

#endif
