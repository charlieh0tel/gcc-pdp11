#include <stdio.h>
#include <stdlib.h>

enum { INITIAL_SIZE = 64 };

ssize_t getdelim(char **line, size_t *size, int delimiter, FILE *file) {
  size_t length = 0;
  int c;
  if (*line == NULL || *size == 0) {
    *line = realloc(*line, INITIAL_SIZE);
    if (*line == NULL) return -1;
    *size = INITIAL_SIZE;
  }
  while ((c = getc(file)) != EOF) {
    if (length + 1 >= *size) {
      const size_t larger = *size * 2;
      char *const grown = realloc(*line, larger);
      if (grown == NULL) return -1;
      *line = grown;
      *size = larger;
    }
    (*line)[length++] = c;
    if (c == delimiter) break;
  }
  if (length == 0) return -1;
  (*line)[length] = '\0';
  return length;
}

ssize_t getline(char **line, size_t *size, FILE *file) {
  return getdelim(line, size, '\n', file);
}
