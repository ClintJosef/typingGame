#ifndef INPUT_H
#define INPUT_H

#include <stdlib.h>

// relevant keycodes
// see https://gist.github.com/fnky/458719343aabd01cfb17a3a4f7296797#list-of-keyboard-strings
#define CTRL_H              8
#define CTRL_L              12
#define UP_ARROW            65
#define DOWN_ARROW          66
#define RIGHT_ARROW         67
#define LEFT_ARROW          68

typedef enum : unsigned char {
  NONE = 0,
  ESCAPE,
  BACKSPACE,
  CONTROL,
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
