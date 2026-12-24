/* kstring.c — строковые функции без стандартной библиотеки */
#include "kstring.h"

size_t k_strlen(const char *s)
{
    size_t n = 0;
    while (s[n])
        n++;
    return n;
}

int k_strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (u8)*a - (u8)*b;
}

int k_isspace(char c)
{
    return c == ' ' || c == '\t';
}

const char *k_skip_spaces(const char *s)
{
    while (k_isspace(*s))
        s++;
    return s;
}

void *memset(void *dst, int value, size_t n)
{
    u8 *p = (u8 *)dst;
    while (n--)
        *p++ = (u8)value;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n)
{
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    while (n--)
        *d++ = *s++;
    return dst;
}
