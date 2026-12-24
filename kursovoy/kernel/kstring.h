/* kstring.h — минимальная замена <string.h> */
#ifndef KSTRING_H
#define KSTRING_H

#include "types.h"

size_t k_strlen(const char *s);
int    k_strcmp(const char *a, const char *b);
int    k_isspace(char c);
/* Пропуск пробелов в начале строки */
const char *k_skip_spaces(const char *s);

/* Компилятор может сам вставлять вызовы memset/memcpy (например, при
   инициализации массивов), поэтому они реализованы под стандартными именами. */
void *memset(void *dst, int value, size_t n);
void *memcpy(void *dst, const void *src, size_t n);

#endif
