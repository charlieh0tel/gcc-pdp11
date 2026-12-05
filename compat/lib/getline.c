#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

enum { INITIAL_SIZE = 64 };

/* The largest buffer: a line of SSIZE_MAX bytes and its terminator. */
#define MAX_SIZE ((size_t)SSIZE_MAX + 1)

ssize_t getdelim(char **line, size_t *size, int delimiter, FILE *file) {
  size_t length = 0;
  int c;
  if (*line == NULL || *size == 0) {
    char *const allocated = realloc(*line, INITIAL_SIZE);
    if (allocated == NULL) return -1;
    *line = allocated;
    *size = INITIAL_SIZE;
  }
  while ((c = getc(file)) != EOF) {
    if (length + 1 >= *size) {
      if (*size >= MAX_SIZE) {
        errno = ENOMEM;
        return -1;
      }
      const size_t larger = *size <= MAX_SIZE / 2 ? *size * 2 : MAX_SIZE;
      char *const grown = realloc(*line, larger);
      if (grown == NULL) return -1;
      *line = grown;
      *size = larger;
    }
    (*line)[length++] = c;
    if (c == delimiter) break;
  }
  if (length == 0 || ferror(file)) return -1;
  (*line)[length] = '\0';
  return length;
}

ssize_t getline(char **line, size_t *size, FILE *file) {
  return getdelim(line, size, '\n', file);
}
