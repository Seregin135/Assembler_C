/* hashtable.h — хеш-таблица "строка -> накопленная статистика" */
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stddef.h>

/* Накопленные показатели для одного ключа (товара, категории, месяца) */
typedef struct {
    size_t rows;            /* число строк-продаж         */
    long   units;           /* продано единиц             */
    double revenue;         /* выручка                    */
    double min_price;       /* минимальная цена за ед.    */
    double max_price;       /* максимальная цена за ед.   */
} Stats;

typedef struct Entry {
    char *key;
    Stats stats;
    struct Entry *next;     /* цепочка при коллизии       */
} Entry;

typedef struct {
    Entry **buckets;        /* массив указателей на цепочки */
    size_t nbuckets;
    size_t size;            /* число ключей                */
} HashTable;

HashTable *ht_create(void);
/* Возвращает статистику по ключу, при отсутствии создаёт пустую */
Stats *ht_get_or_add(HashTable *ht, const char *key);
/* Поиск без добавления: NULL, если ключа нет */
const Stats *ht_find(const HashTable *ht, const char *key);
/* Массив указателей на все элементы (для сортировки); освобождать free() */
Entry **ht_entries(const HashTable *ht);
void ht_free(HashTable *ht);

/* Добавить одну продажу в статистику */
void stats_add(Stats *st, long qty, double price);

#endif
