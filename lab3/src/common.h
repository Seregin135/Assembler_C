/* common.h — общие макросы и настройки проекта */
#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>

/* Максимальное число полей в одной строке CSV */
#define CSV_MAX_FIELDS   16
/* Начальный размер буфера строки (буфер растёт при необходимости) */
#define LINE_INIT_SIZE   64
/* Начальное число корзин хеш-таблицы (растёт при заполнении > 75%) */
#define HT_INIT_BUCKETS  8
#define HT_MAX_LOAD_NUM  3
#define HT_MAX_LOAD_DEN  4
/* Сколько первых ошибок разбора печатать подробно */
#define MAX_REPORTED_ERRORS 20

/* Число элементов статического массива */
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* Проверка результата malloc/realloc: при ошибке — сообщение и выход.
   Используется там, где продолжать работу без памяти бессмысленно. */
#define CHECK_ALLOC(ptr)                                                   \
    do {                                                                   \
        if ((ptr) == NULL) {                                               \
            fprintf(stderr, "Ошибка: не хватает памяти (%s:%d)\n",         \
                    __FILE__, __LINE__);                                   \
            exit(EXIT_FAILURE);                                            \
        }                                                                  \
    } while (0)

/* Отладочная печать: включается ключом компилятора /DDEBUG */
#ifdef DEBUG
#define DBG(...) fprintf(stderr, "[debug] " __VA_ARGS__)
#else
#define DBG(...) ((void)0)
#endif

/* Копия строки в динамической памяти (strdup нет в стандарте C99) */
char *str_dup(const char *s);

#endif
