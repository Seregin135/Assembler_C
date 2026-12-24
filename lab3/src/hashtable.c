/* hashtable.c — хеш-таблица с цепочками и автоматическим расширением */
#include <string.h>

#include "common.h"
#include "hashtable.h"

/* Хеш-функция djb2 (Д. Бернштейн): h = h * 33 + c */
static size_t hash_str(const char *s)
{
    size_t h = 5381;
    unsigned char c;
    while ((c = (unsigned char)*s++) != 0)
        h = ((h << 5) + h) + c;
    return h;
}

HashTable *ht_create(void)
{
    HashTable *ht = (HashTable *)malloc(sizeof(HashTable));
    CHECK_ALLOC(ht);
    ht->nbuckets = HT_INIT_BUCKETS;
    ht->size = 0;
    ht->buckets = (Entry **)calloc(ht->nbuckets, sizeof(Entry *));
    CHECK_ALLOC(ht->buckets);
    return ht;
}

/* Удвоение числа корзин и перераспределение элементов */
static void ht_grow(HashTable *ht)
{
    size_t new_n = ht->nbuckets * 2;
    size_t i;
    Entry **nb = (Entry **)calloc(new_n, sizeof(Entry *));
    CHECK_ALLOC(nb);

    for (i = 0; i < ht->nbuckets; i++) {
        Entry *e = ht->buckets[i];
        while (e != NULL) {
            Entry *next = e->next;
            size_t idx = hash_str(e->key) % new_n;
            e->next = nb[idx];
            nb[idx] = e;
            e = next;
        }
    }
    free(ht->buckets);
    ht->buckets = nb;
    ht->nbuckets = new_n;
    DBG("hash table resized to %zu buckets\n", new_n);
}

const Stats *ht_find(const HashTable *ht, const char *key)
{
    const Entry *e = ht->buckets[hash_str(key) % ht->nbuckets];
    for (; e != NULL; e = e->next)
        if (strcmp(e->key, key) == 0)
            return &e->stats;
    return NULL;
}

Stats *ht_get_or_add(HashTable *ht, const char *key)
{
    size_t idx = hash_str(key) % ht->nbuckets;
    Entry *e;

    for (e = ht->buckets[idx]; e != NULL; e = e->next)
        if (strcmp(e->key, key) == 0)
            return &e->stats;

    /* ключа нет — при высокой загрузке расширяемся и добавляем */
    if ((ht->size + 1) * HT_MAX_LOAD_DEN > ht->nbuckets * HT_MAX_LOAD_NUM) {
        ht_grow(ht);
        idx = hash_str(key) % ht->nbuckets;
    }

    e = (Entry *)calloc(1, sizeof(Entry));
    CHECK_ALLOC(e);
    e->key = str_dup(key);
    e->next = ht->buckets[idx];
    ht->buckets[idx] = e;
    ht->size++;
    return &e->stats;
}

Entry **ht_entries(const HashTable *ht)
{
    size_t i, k = 0;
    Entry **arr = (Entry **)malloc((ht->size ? ht->size : 1) * sizeof(Entry *));
    CHECK_ALLOC(arr);
    for (i = 0; i < ht->nbuckets; i++) {
        Entry *e;
        for (e = ht->buckets[i]; e != NULL; e = e->next)
            arr[k++] = e;
    }
    return arr;
}

void ht_free(HashTable *ht)
{
    size_t i;
    if (ht == NULL)
        return;
    for (i = 0; i < ht->nbuckets; i++) {
        Entry *e = ht->buckets[i];
        while (e != NULL) {
            Entry *next = e->next;
            free(e->key);
            free(e);
            e = next;
        }
    }
    free(ht->buckets);
    free(ht);
}

void stats_add(Stats *st, long qty, double price)
{
    if (st->rows == 0 || price < st->min_price)
        st->min_price = price;
    if (st->rows == 0 || price > st->max_price)
        st->max_price = price;
    st->rows++;
    st->units += qty;
    st->revenue += (double)qty * price;
}
