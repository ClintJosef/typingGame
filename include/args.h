#ifndef ARGS_H
#define ARGS_H

#include "stdbool.h"
#include "textGen.h"

String parseArgs(int argc, char *argv[]);
String readStdin(void);
int parseIntOrExit(char *str);
void validateTsz(const TextSize *tsz);
void usage(bool invalid);
void setDefaultArgs(size_t seed, const TextSize *tsz);

#endif
