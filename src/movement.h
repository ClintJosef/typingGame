// functions to translate text indices to window positions and move them
#ifndef MOVEMENT_H
#define MOVEMENT_H

#include "typingUtils.h"

typedef size_t (*MoveFunc)(size_t, int, const TypingInfo *,
                           const DisplayInfo *);

size_t handleMovement(char c, size_t pos, const TypingInfo *typing,
                      const DisplayInfo *disp);
size_t moveX(size_t pos, int dir, const TypingInfo *typing,
             const DisplayInfo *disp);
size_t moveY(size_t pos, int dir, const TypingInfo *typing,
             const DisplayInfo *disp);
int wrap(int a, int min, int max);

#endif
