#include <stdlib.h>
#include <string.h>

char *stpcpy(char *target, const char *source) {
  while ((*target = *source++) != '\0') target++;
  return target;
}

char *stpncpy(char *target, const char *source, size_t size) {
  size_t length = strnlen(source, size);
  memcpy(target, source, length);
  memset(target + length, 0, size - length);
  return target + length;
}

int strcoll(const char *left, const char *right) { return strcmp(left, right); }

size_t strxfrm(char *target, const char *source, size_t size) {
  return strlcpy(target, source, size);
}

size_t strlcpy(char *target, const char *source, size_t size) {
  const size_t length = strlen(source);
  if (size > 0) {
    const size_t count = length < size - 1 ? length : size - 1;
    memcpy(target, source, count);
    target[count] = '\0';
  }
  return length;
}

size_t strlcat(char *target, const char *source, size_t size) {
  const size_t used = strnlen(target, size);
  if (used == size) return size + strlen(source);
  return used + strlcpy(target + used, source, size - used);
}

size_t strnlen(const char *text, size_t limit) {
  size_t length = 0;
  while (length < limit && text[length] != '\0') length++;
  return length;
}

char *strndup(const char *text, size_t limit) {
  const size_t length = strnlen(text, limit);
  char *const copy = malloc(length + 1);
  if (copy != NULL) {
    memcpy(copy, text, length);
    copy[length] = '\0';
  }
  return copy;
}

char *strtok_r(char *text, const char *separators, char **state) {
  if (text == NULL) text = *state;
  text += strspn(text, separators);
  if (*text == '\0') {
    *state = text;
    return NULL;
  }
  char *const end = text + strcspn(text, separators);
  if (*end == '\0') {
    *state = end;
  } else {
    *end = '\0';
    *state = end + 1;
  }
  return text;
}
