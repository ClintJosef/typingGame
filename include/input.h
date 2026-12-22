#ifndef INPUT_H
#define INPUT_H

#include <os/base.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>

typedef enum : unsigned char {
  NONE = 0,
  ESCAPE,
  BACKSPACE,
  ARROW,
} EventType;

typedef struct {
  EventType type;
  char key;
} InputEvent;

typedef struct {
  InputEvent *events;
  size_t capac;
  size_t len;
  size_t head;
  size_t tail;
} EventQueue;

typedef struct {
  size_t bufSize;
  int timeout;
} InputThreadArgs;

void startInputThread(size_t queueSize, int inputTimeout);
void killInputThread(void);
int nextInputEvent(InputEvent *event);

#endif
