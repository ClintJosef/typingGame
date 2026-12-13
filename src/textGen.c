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
// apparently have to manually add the null-byte (was causing issues without it)
static constexpr char LOWER_WORDS[] = {
#embed "words/lower.txt"
  , '\0'
};
static constexpr char UPPER_WORDS[] = {
#embed "words/upper.txt"
  , '\0'
};

// generate text of a specified size with a given seed
char *generateText(int seed, const TextSize *tsz) {
  WordsInfo lowerWi, upperWi;
  getWordsInfo(&lowerWi, LOWER_WORDS);
  getWordsInfo(&upperWi, UPPER_WORDS);

  // initial size
  char *text = mallocOrFatal(1);
  size_t size = 0;

  // set seed for random
  srand(seed);

  for (int i = 0; i < tsz->paragraphs; i++) {
    // each paragraph with {minSntn} to {maxSntn} sentences
    int sntnCount = RAND_RANGE(tsz->minSntn, tsz->maxSntn);

    for (int j = 0; j < sntnCount; j++) {
      // each sentence with {minWordSntn} to {maxWordSntn} words
      int wordCount = RAND_RANGE(tsz->minWordSntn, tsz->maxWordSntn);

      for (int k = 0; k < wordCount; k++) {
        char *word;
        if (k == 0)
          // first word
          word = randomWord(UPPER_WORDS, &upperWi);
        else
          word = randomWord(LOWER_WORDS, &lowerWi);

        size = concat(&text, size, word);
        if (k < wordCount - 1) // no space at the end of a sentence
          size = concat(&text, size, " ");
        free(word);
      }

      size = concat(&text, size, "."); // end of sentence
      if (j < sntnCount - 1) // no space at the end of a paragraph
        size = concat(&text, size, " ");
    }

    if (i < tsz->paragraphs - 1) // no newline after the last paragraph
      size = concat(&text, size, "\n\n"); // end of paragraph
  }

  text[size] = '\0';

  // cleanup
  free(lowerWi.lineOffsets);
  free(lowerWi.lineLengths);
  free(upperWi.lineOffsets);
  free(upperWi.lineLengths);

  return text;
}

// takes newline delimited words and their metadata (WordsInfo)
// returns a random word
char *randomWord(const char *words, const WordsInfo *wi) {
  size_t line = RAND_RANGE(0, wi->lastLine);
  size_t offset = wi->lineOffsets[line];
  size_t wordSize = wi->lineLengths[line];

  char *word = callocOrFatal(wordSize + 1, sizeof(char));
  memcpy(word, &words[offset], wordSize);

  return word;
}

// count the number of lines (words) and their offset in a char array
void getWordsInfo(WordsInfo *wi, const char *words) {
  // initial size
  size_t capac = 16;
  size_t *offsets = callocOrFatal(capac, sizeof(size_t));
  size_t *lineLengths = callocOrFatal(capac, sizeof(size_t));
  size_t line = 0;

  const char *wordPtr = words;
  while (*wordPtr != '\0') {
    // resize
    if (line == capac) {
      capac *= 2;
      offsets = reallocOrFatal(offsets, capac * sizeof(size_t));
      lineLengths = reallocOrFatal(lineLengths, capac * sizeof(size_t));
    }

    // index of the char before the next newline
    size_t end = strcspn(wordPtr, "\n");
    lineLengths[line] = end;

    // pointer arithmetic
    // wordPtr = words + offset ('words' pointer advanced by the current offset)
    // => offset = wordPtr - words
    offsets[line] = wordPtr - words;

    // next line (word)
    wordPtr += end + 1;
    line++;
  }

  // fill the struct
  wi->lastLine = line - 1; // last line index
  wi->lineOffsets = offsets;
  wi->lineLengths = lineLengths;
}

// automatically resizes the string before appending in-place
// returns the new size
size_t concat(char **str, size_t size, const char *add) {
  size_t addLen = strlen(add);
  size_t newSize = size + addLen;
  char *temp = reallocOrFatal(*str, (newSize + 1) * sizeof(char));

  *str = temp;

  memcpy(*str + size, add, addLen);

  return newSize;
}
