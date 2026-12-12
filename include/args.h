#ifndef ARGS_H
#define ARGS_H

#include "stdbool.h"
#include "textGen.h"

char *parseArgs(int argc, char *argv[]);
char *readStdin(void);
int parseIntOrExit(char *str);
void validateTsz(const TextSize *tsz);
void usage(bool invalid);
void setDefaultSeed(int seed);
void setDefaultTsz(const TextSize *tsz);

#endif
