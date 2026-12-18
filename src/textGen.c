#include "safety.h"
#include "textGen.h"
#include <stdlib.h>
#include <string.h>

/*
  words taken from /usr/share/dict/words using:

  grep -P '^(?=.{3,10}$)[A-Z][a-z]+$' /usr/share/dict/words > words/upper.txt
  grep -P '^(?=.{3,10}$)[a-z]+$' /usr/share/dict/words > words/lower.txt

  adjust {3,10} for the length range of the words
  or just use the Makefile and do 'make words'
*/

// neat way to include resources introduced in c23 (also constexpr)
// apparently have to manually src the null-byte (was causing issues without it)
static constexpr char LOWER_WORDS[] = {
#embed "words/lower.txt"
};
static constexpr char UPPER_WORDS[] = {
#embed "words/upper.txt"
};

static constexpr String LOWER_WORDS_STR = CREATE_STRING(LOWER_WORDS);
static constexpr String UPPER_WORDS_STR = CREATE_STRING(UPPER_WORDS);

static void split48Lowest16(size_t seed, unsigned short dest[3]);

// generate text of a specified size with a given seed
String generateText(size_t seed, const TextSize *tsz) {
  WordsInfo lowerWi, upperWi;
  getWordsInfo(&lowerWi, &LOWER_WORDS_STR);
  getWordsInfo(&upperWi, &UPPER_WORDS_STR);

  // initial size
  size_t capac = 256;
  String text = (String) {
    .str = mallocOrFatal(capac),
    .size = capac,
    .len = 0,
  };

  // set seed
  // seed48 takes the three 16-bit parts (lowest 16 bits first) of a 48-bit integer seed
  // so we split our seed into those parts
  unsigned short seedParts[3];
  split48Lowest16(seed, seedParts);
  seed48(seedParts);

  for (int i = 0; i < tsz->paragraphs; i++) {
    // each paragraph with {minSntn} to {maxSntn} sentences
    int sntnCount = RAND_RANGE(tsz->minSntn, tsz->maxSntn);

    for (int j = 0; j < sntnCount; j++) {
      // each sentence with {minWordSntn} to {maxWordSntn} words
      int wordCount = RAND_RANGE(tsz->minWordSntn, tsz->maxWordSntn);

      for (int k = 0; k < wordCount; k++) {
        String word;
        if (k == 0)
          // first word
          word = randomWord(&UPPER_WORDS_STR, &upperWi);
        else
          word = randomWord(&LOWER_WORDS_STR, &lowerWi);

        concat(&text, &word);
        if (k < wordCount - 1) // no space at the end of a sentence
          concatRaw(&text, " ", 1);
      }

      concatRaw(&text, ".", 1); // end of sentence
      if (j < sntnCount - 1) // no space at the end of a paragraph
        concatRaw(&text, " ", 1);
    }

    if (i < tsz->paragraphs - 1) // no newline after the last paragraph
      concatRaw(&text, "\n\n", 2); // end of paragraph
  }

  // cleanup
  free(lowerWi.lineOffsets);
  free(lowerWi.lineLengths);
  free(upperWi.lineOffsets);
  free(upperWi.lineLengths);

  // result should be null-terminated
  concatRaw(&text, "\0", 1);

  return text;
}

// takes newline delimited words and their metadata (WordsInfo)
// returns a random word
String randomWord(const String *words, const WordsInfo *wi) {
  size_t line = RAND_RANGE(0, wi->lastLine);
  size_t offset = wi->lineOffsets[line];
  size_t size = wi->lineLengths[line];

  return substring(words, offset, offset + size);
}

// generate metadata (WordsInfo) on an array of newline separated words
void getWordsInfo(WordsInfo *wi, const String *words) {
  // initial size
  size_t capac = 256;
  size_t *offsets = callocOrFatal(capac, sizeof(size_t));
  size_t *lineLengths = callocOrFatal(capac, sizeof(size_t));
  size_t line = 0;

  const char *ptr, *next;
  ptr = next = words->str;
  while (1) {
    // resize
    if (line == capac) {
      capac *= 2;
      offsets = reallocOrFatal(offsets, capac * sizeof(size_t));
      lineLengths = reallocOrFatal(lineLengths, capac * sizeof(size_t));
    }

    // pointer arithmetic
    // ptr = words->str + offset (original pointer advanced by the current offset)
    // => offset = ptr - words->str
    size_t offset = ptr - words->str;

    // pointer to the next newline char
    // NULL if none found till the end of the string
    next = memchr(ptr, '\n', words->len - offset);
    if (!next)
      break;

    // more pointer arithmetic
    size_t end = next - ptr;
    lineLengths[line] = end;
    offsets[line] = offset;

    // next word
    ptr += end + 1;
    line++;
  }

  // fill the struct
  wi->lastLine = line - 1;
  wi->lineOffsets = offsets;
  wi->lineLengths = lineLengths;
}

void concat(String *dest, const String *src) {
  concatRaw(dest, src->str, src->len);
}

// automatically resizes
void concatRaw(String *dest, const char *src, size_t srcLen) {
  size_t newLen = dest->len + srcLen;
  if (newLen > dest->size) {
    while (newLen > dest->size)
      dest->size *= 2;
    dest->str = reallocOrFatal(dest->str, dest->size);
  }
  memcpy(dest->str + dest->len, src, srcLen);
  dest->len = newLen;
}

// substring references the original string (no copy made)
String substring(const String *src, size_t start, size_t end) {
  end = MIN(end, src->len);
  start = MIN(start, end);
  size_t size = end - start;

  return (String) {
    .str = src->str + start,
    .size = size,
    .len = size
  };
}

// splits a number into three 16-bit parts (lowest 16 bits first)
// size_t is 64-bits on my machine so this ignores the upper 16-bits of the seed
static void split48Lowest16(size_t seed, unsigned short dest[3]) {
  dest[0] = seed & 0xffff;
  dest[1] = (seed >> 16) & 0xffff;
  dest[2] = (seed >> 32) & 0xffff;
}
