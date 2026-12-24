#include "args.h"
#include "safety.h"
#include <getopt.h>
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>

static char *progName = "typingGame";

static size_t defaultSeed;
static TextSize defaultTsz;
static bool defaultsSet = false;

// read stdin first, if its empty then parse the args
String parseArgs(int argc, char *argv[]) {
  // name for usage message
  progName = basename(argv[0]);

  // try to read from stdin
  if (!isatty(STDIN_FILENO))
    return readStdin();

  // s for text generation
  if (!defaultsSet)
    exit(EXIT_FAILURE);
  TextSize tsz = defaultTsz;
  int seed = defaultSeed;

  // loop through every option given
  int opt;
  bool showHelp = false;
  while ((opt = getopt(argc, argv, "p:s:S:w:W:x:h")) != -1) {
    switch (opt) {
    case 'p':
      tsz.paragraphs = parseIntOrExit(optarg);
      break;
    case 's':
      tsz.minSntn = parseIntOrExit(optarg);
      break;
    case 'S':
      tsz.maxSntn = parseIntOrExit(optarg);
      break;
    case 'w':
      tsz.minWordSntn = parseIntOrExit(optarg);
      break;
    case 'W':
      tsz.maxWordSntn = parseIntOrExit(optarg);
      break;
    case 'x':
      seed = parseIntOrExit(optarg);
      break;
    case 'h':
      showHelp = true;
      break;
    case '?':
    default:
      usage(true);
    }
  }

  if (showHelp)
    usage(false);
  validateTsz(&tsz);

  return generateText(seed, &tsz);
}

String readStdin(void) {
  // initial size
  size_t capac = 1024;
  size_t len = 0;
  char *buffer = callocOrFatal(capac, sizeof(char));

  // read n bytes until nothing can be read
  // append new data to the end (buffer + len)
  // and read as much as can fit (capac - len)
  size_t n;
  while ((n = fread(buffer + len, sizeof(char), capac - len, stdin)) > 0) {
    len += n;

    // dynamically resize
    if (len >= capac) {
      capac *= 2;
      buffer = reallocOrFatal(buffer, capac);
    }
  }

  // something went wrong
  if (ferror(stdin) || len == 0)
    FATAL();

  buffer[len] = '\0';

  return (String) {
    .str = buffer,
    .size = len,
    .len = len,
  };
}

// exit program if user passed in invalid numbers as arguments
int parseIntOrExit(char *str) {
  // points to the next invalid character in the str
  // if none, points to the end of the string ('\0')
  // if it couldnt convert anything, this just ends up as the original string
  char *endPtr;
  int num = strtol(str, &endPtr, 10);

  if (endPtr == str || *endPtr != '\0')
    usage(true);

  return num;
}

// tsz must have valid values, otherwise show the help message
void validateTsz(const TextSize *tsz) {
  int paragraphs = tsz->paragraphs;
  int minSntn = tsz->minSntn;
  int maxSntn = tsz->maxSntn;
  int minWordSntn = tsz->minWordSntn;
  int maxWordSntn = tsz->maxWordSntn;

  bool anyNegative = paragraphs < 0 || minSntn < 0 || maxSntn < 0 ||
                     minWordSntn < 0 || maxWordSntn < 0;
  bool invalidRange = minSntn > maxSntn || minWordSntn > maxWordSntn;

  if (anyNegative || invalidRange)
    usage(true);
}

// help message
void usage(bool invalid) {
  const char MSG[] =
    "Usage: %s [-p paragraphs] [-s sentences] [-S sentences] [-w words] [-W words] [-x seed] [-h]\n\n"
    "A typing game in the terminal.\n\n"
    "Swap between input modes with ESC (current mode displays at the bottom)\n"
    "Modes and their controls:\n"
    "   INPUT:\n"
    "       BACKSPACE   - Delete character under the cursor\n\n"
    "   NAVIGATE:\n"
    "       h/j/k/l     - Move the cursor left/down/up/right \n"
    "       -/=         - Move to the previous/next page\n\n"
    "Options:\n"
    "   -p <paragraphs>\tno. of paragraphs\t\t\t(default: %d)\n"
    "   -s <sentences>\tminimum no. of sentences per paragraph\t(default: %d)\n"
    "   -S <sentences>\tmaximum no. of sentences per paragraph\t(default: %d)\n"
    "   -w <words>\t\tminimum no. of words per sentence\t(default: %d)\n"
    "   -W <words>\t\tmaximum no. of words per sentence\t(default: %d)\n"
    "   -x <seed>\t\tseed to generate text\t\t\t(default: system time)\n"
    "   -h \t\t\tshows this help message\n\n"
    "Options are for the built-in text generator.\n"
    "Alternatively, you can pipe your own text through stdin\n";

  // one-letter var names valid in this case (maybe?)
  int p = defaultTsz.paragraphs;
  int s = defaultTsz.minSntn;
  int S = defaultTsz.maxSntn;
  int w = defaultTsz.minWordSntn;
  int W = defaultTsz.maxWordSntn;

  if (invalid)
    fprintf(stderr, "Invalid options.\n");
  fprintf(stderr, MSG, progName, p, s, S, w, W);

  exit(invalid);
}

void setDefaultArgs(size_t seed, const TextSize *tsz) {
  defaultSeed = seed;
  defaultTsz = *tsz;
  defaultsSet = true;
}
