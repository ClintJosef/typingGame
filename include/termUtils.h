#ifndef TERMUTILS_H
#define TERMUTILS_H

#include <stdio.h>

#define FATAL() \
  do { \
    perror(__FUNCTION__); \
    exit(EXIT_FAILURE); \
  } while (0);

typedef struct {
  int rows;
  int cols;
} WinSize;

int getTty(void);
void initTerm(void);
void restoreTerm(void);
char getCharAndClearBuffer(void);
void setMaxBufSize(int bufSize);
WinSize getWinSize(void);
void updateWinSize(void);

#endif
