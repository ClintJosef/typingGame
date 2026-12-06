#include "textGen.h"
#include <stdlib.h>
#include <string.h>

/*
  words taken from /usr/share/dict/words
  bash commands to populate these (assuming $words is the path to ^):
  upper.txt: grep '^[[:upper:]][[:lower:]]\+$' $words | grep -Ee '^.{3,10}$' > \
             words/upper.txt
  lower.txt: grep '^[[:lower:]]\+$' $words | grep -Ee '^.{3,10}$' > \
             words/lower.txt
  adjust {3,10} for the length range of the words
*/

// neat way to include resources introduced in c23
// apparently have to manually add the null-byte (was causing issues without it)
static const char LOWER_WORDS[] = {
#embed "words/lower.txt"
  , '\0'
};
static const char UPPER_WORDS[] = {
#embed "words/upper.txt"
  , '\0'
};

// generate text of a specified size with a given seed
char *generateText(int seed, const TextSize *tsz) {
  WordsInfo lowerFi, upperFi;
  getWordsInfo(&lowerFi, LOWER_WORDS);
  getWordsInfo(&upperFi, UPPER_WORDS);

  char *text = calloc(1, sizeof(char));
  size_t textSize = 0;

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
        if (k > 0)
          word = randomWord(LOWER_WORDS, &lowerFi);
        else
          // first word
          word = randomWord(UPPER_WORDS, &upperFi);

        textSize = appendStr(&text, textSize, word);
        if (k < wordCount - 1) // no space at the end of a sentence
          textSize = appendStr(&text, textSize, " ");
        free(word);
      }

      textSize = appendStr(&text, textSize, "."); // end of sentence
      if (j < sntnCount - 1) // no space at the end of a paragraph
        textSize = appendStr(&text, textSize, " ");
    }

    if (i < tsz->paragraphs - 1) // no newline after the last paragraph
      textSize = appendStr(&text, textSize, "\n\n"); // end of paragraph
  }

  text[textSize] = '\0';

  return text;
}

// takes newline delimited words and their metadata (WordsInfo)
// returns a random word
char *randomWord(const char *words, const WordsInfo *wi) {
  size_t line = RAND_RANGE(0, wi->lastLine);
  size_t offset = wi->lineOffsets[line];
  size_t wordSize = wi->lineLengths[line];

  char *word = calloc(wordSize + 1, sizeof(char));
  memcpy(word, &words[offset], wordSize);

  return word;
}

// count the number of lines (words) and their offset in a char array
void getWordsInfo(WordsInfo *wi, const char *words) {
  // initial size
  size_t capac = 16;
  size_t *offsets = calloc(capac, sizeof(size_t));
  size_t *lineLengths = calloc(capac, sizeof(size_t));
  size_t line = 0;

  const char *wordPtr = words;
  while (*wordPtr != '\0') {
    // resize
    if (line == capac) {
      capac *= 2;
      offsets = realloc(offsets, capac * sizeof(size_t));
      lineLengths = realloc(lineLengths, capac * sizeof(size_t));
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

// returns the new size
size_t appendStr(char **str, size_t size, const char *add) {
  // resize
  size_t appendLen = strlen(add);
  *str = realloc(*str, sizeof(char) * (size + appendLen + 1));

  // append
  memcpy(*str + size, add, sizeof(char) * appendLen);

  return size + appendLen;
}
