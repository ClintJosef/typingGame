#ifndef TERMUTILS_H
#define TERMUTILS_H

typedef struct {
  int rows;
  int cols;
} WinSize;

int saveTermState(void);
int restoreTermState(void);
int disableCanonicalInput(void);
void init(void);
void cleanup(void);
int getTty(void);
int pollChar(char *c);
WinSize getWinSize(void);
void setMaxBufSize(int bufSize);

#endif
