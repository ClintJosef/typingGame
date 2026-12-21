#ifndef TERMUTILS_H
#define TERMUTILS_H

#include <stdio.h>

typedef struct {
  size_t rows;
  size_t cols;
} WinSize;

int getTty(void);
void initTerm(void);
void restoreTerm(void);
char getCharAndClearBuffer(void);
void clearInputBuffer(void);
void setMaxBufSize(size_t bufSize);
const WinSize *getWinSize(void);
void updateWinSize(void);

#endif
