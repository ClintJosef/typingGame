#ifndef INPUT_H
#define INPUT_H

#include <stdlib.h>

// relevant keycodes
// see https://gist.github.com/fnky/458719343aabd01cfb17a3a4f7296797#list-of-keyboard-strings
#define KEY_H           104
#define KEY_J           106
#define KEY_K           107
#define KEY_L           108
#define KEY_MINUS       45
#define KEY_EQUALS      61
#define KEY_BACKSPACE   127
#define KEY_ESCAPE      27

typedef enum : unsigned char {
  NONE = 0,
  ESCAPE,
  BACKSPACE,
  CONTROL,
  ENTER,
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
