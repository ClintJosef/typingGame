#ifndef DRAW_H
#define DRAW_H

#include "termUtils.h"
#include "typingUtils.h"

// forward declared in typingUtils.h
struct Box {
  int x;
  int y;
  int width;
  int height;
};

Box createBox(int xoffset, int yoffset, int xpad, int ypad, const WinSize *ws);
void drawBox(const Box *box);
void updateDisplay(size_t pos, const TypingInfo *typing,
                   const DisplayInfo *disp, const Box *box);
void displayPageInfo(const TypingInfo *typing, const DisplayInfo *disp);
void displayInput(size_t pos, const TypingInfo *typing,
                  const DisplayInfo *disp, const Box *box);
void displayTypingStats(const TypingStats *tStats);
void displayTime(double seconds);

#endif
