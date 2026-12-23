#ifndef TERMUTILS_H
#define TERMUTILS_H

#include <stdio.h>

typedef struct {
  size_t rows;
  size_t cols;
} WinSize;

int getTty(void);
int pollFd(size_t nfds, int fds[nfds], int timeout);
void initTerm(void);
void restoreTerm(void);
char getRawChar(void);
ssize_t readAndClearBuffer(size_t size, char buf[size], int timeout);
void clearInputBuffer(void);
void setMaxBufSize(size_t bufSize);
const WinSize *getWinSize(void);
void updateWinSize(void);

#endif
