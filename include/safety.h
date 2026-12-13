#ifndef SAFETY_H
#define SAFETY_H

#include <stdio.h>

// use whenever theres a failure
// i.e. IO errors, if a null pointer was returned, etc.
#define FATAL() fatal(__FUNCTION__)

void *mallocOrFatal(size_t size);
void *callocOrFatal(size_t count, size_t size);
void *reallocOrFatal(void *ptr, size_t size);
void fatal(const char *funcName);

#endif
