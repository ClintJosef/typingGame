#include "safety.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

// these are all purely so i dont have to check allocation failures manually anymore
void *mallocOrFatal(size_t size) {
  void *temp = malloc(size);
  if (!temp)
    fatal("malloc");

  return temp;
}

void *callocOrFatal(size_t count, size_t size) {
  void *temp = calloc(count, size);
  if (!temp)
    fatal("calloc");

  return temp;
}

void *reallocOrFatal(void *ptr, size_t size) {
  void *temp = realloc(ptr, size);
  if (!temp)
    fatal("realloc");

  return temp;
}

// outputs a message (plus any error), then terminates the program
void fatal(const char *msg) {
  if (errno <= 0 || errno > 107)
    fprintf(stderr, "%s\n", msg);
  else
    perror(msg);
  exit(EXIT_FAILURE);
}
