/* csv.c — чтение строк и разбиение на поля */
#include <ctype.h>
#include <string.h>

#include "common.h"
#include "csv.h"

char *str_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = (char *)malloc(n);
    CHECK_ALLOC(copy);
    memcpy(copy, s, n);
    return copy;
}

char *csv_read_line(FILE *f)
{
    size_t cap = LINE_INIT_SIZE;
    size_t len = 0;
    int c;
    char *buf = (char *)malloc(cap);
    CHECK_ALLOC(buf);

    while ((c = fgetc(f)) != EOF) {
        if (c == '\n')
            break;
        if (len + 1 >= cap) {               /* +1 под завершающий '\0' */
            char *bigger;
            cap *= 2;
            bigger = (char *)realloc(buf, cap);
            CHECK_ALLOC(bigger);
            buf = bigger;
        }
        buf[len++] = (char)c;
    }

    if (c == EOF && len == 0) {             /* файл закончился */
        free(buf);
        return NULL;
    }
    if (len > 0 && buf[len - 1] == '\r')    /* окончание строки Windows */
        len--;
    buf[len] = '\0';
    return buf;
}

char csv_detect_delim(const char *line)
{
    int semi = 0, comma = 0, in_quotes = 0;
    const char *p;
    for (p = line; *p; p++) {
        if (*p == '"')
            in_quotes = !in_quotes;
        else if (!in_quotes && *p == ';')
            semi++;
        else if (!in_quotes && *p == ',')
            comma++;
    }
    return semi >= comma ? ';' : ',';
}

int csv_is_blank(const char *line)
{
    while (*line) {
        if (!isspace((unsigned char)*line))
            return 0;
        line++;
    }
    return 1;
}

/* Обрезает пробелы в начале и в конце строки (на месте) */
static char *trim(char *s)
{
    char *end;
    while (*s == ' ' || *s == '\t')
        s++;
    end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t'))
        end--;
    *end = '\0';
    return s;
}

int csv_split(char *line, char delim, char **fields, int max_fields)
{
    int count = 0;
    char *src = line;           /* откуда читаем */

    for (;;) {
        char *start = src;      /* начало поля */
        char *dst = src;        /* куда пишем (для удаления кавычек) */
        int quoted = 0;

        if (count == max_fields)
            return -1;

        /* пропуск пробелов перед открывающей кавычкой */
        while (*src == ' ' || *src == '\t')
            src++;

        if (*src == '"') {                      /* поле в кавычках */
            quoted = 1;
            src++;
            start = dst = src;
            for (;;) {
                if (*src == '\0')
                    return -1;                  /* кавычка не закрыта */
                if (*src == '"') {
                    if (src[1] == '"') {        /* "" -> " */
                        *dst++ = '"';
                        src += 2;
                        continue;
                    }
                    src++;                      /* закрывающая кавычка */
                    break;
                }
                *dst++ = *src++;
            }
            /* после кавычки допускаются только пробелы до разделителя */
            while (*src == ' ' || *src == '\t')
                src++;
            if (*src != delim && *src != '\0')
                return -1;
        } else {
            src = start;
            while (*src != delim && *src != '\0')
                src++;
            dst = src;
        }

        {
            char end_char = *src;
            *dst = '\0';
            fields[count++] = quoted ? start : trim(start);
            if (end_char == '\0')
                break;
            src++;                              /* пропускаем разделитель */
        }
    }
    return count;
}
