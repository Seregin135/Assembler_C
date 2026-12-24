/* report.c — группировка данных и печать таблиц */
#include <string.h>

#include "common.h"
#include "report.h"

#define KEY_WIDTH 26
#define MONTH_KEY_LEN 8     /* "ГГГГ-ММ" + '\0' */

/* Ширина строки UTF-8 в символах (кириллица занимает 2 байта) */
static size_t utf8_width(const char *s)
{
    size_t n = 0;
    for (; *s; s++)
        if (((unsigned char)*s & 0xC0) != 0x80)
            n++;
    return n;
}

/* Печать текста с выравниванием по левому краю до width символов.
   Слишком длинный текст обрезается и завершается многоточием "...". */
static void print_cell(const char *s, size_t width)
{
    size_t w = utf8_width(s);
    if (w >= width) {
        size_t keep = width - 4, chars = 0;     /* место под "..." и пробел */
        const char *p = s;
        while (*p) {
            if (((unsigned char)*p & 0xC0) != 0x80) {
                if (chars == keep)
                    break;
                chars++;
            }
            putchar(*p++);
        }
        fputs("... ", stdout);
        return;
    }
    fputs(s, stdout);
    while (w++ < width)
        putchar(' ');
}

static void print_line(size_t len)
{
    while (len--)
        putchar('-');
    putchar('\n');
}

void aggregates_build(const SaleList *list, Aggregates *agg)
{
    const Sale *s;
    char month[MONTH_KEY_LEN];

    agg->by_product = ht_create();
    agg->by_category = ht_create();
    agg->by_month = ht_create();

    for (s = list->head; s != NULL; s = s->next) {
        snprintf(month, sizeof(month), "%04d-%02d", s->date.year, s->date.month);
        stats_add(ht_get_or_add(agg->by_product, s->product), s->quantity, s->price);
        stats_add(ht_get_or_add(agg->by_category, s->category), s->quantity, s->price);
        stats_add(ht_get_or_add(agg->by_month, month), s->quantity, s->price);
    }
}

void aggregates_free(Aggregates *agg)
{
    ht_free(agg->by_product);
    ht_free(agg->by_category);
    ht_free(agg->by_month);
    agg->by_product = agg->by_category = agg->by_month = NULL;
}

double total_revenue(const SaleList *list)
{
    double sum = 0;
    const Sale *s;
    for (s = list->head; s != NULL; s = s->next)
        sum += sale_revenue(s);
    return sum;
}

static int date_cmp(const Date *a, const Date *b)
{
    if (a->year != b->year)
        return a->year - b->year;
    if (a->month != b->month)
        return a->month - b->month;
    return a->day - b->day;
}

void report_overall(const SaleList *list)
{
    const Sale *s, *best = NULL;
    Date first, last;
    long units = 0;
    double revenue = 0;

    if (list->head == NULL) {
        printf("Нет данных для анализа.\n");
        return;
    }
    first = last = list->head->date;
    for (s = list->head; s != NULL; s = s->next) {
        units += s->quantity;
        revenue += sale_revenue(s);
        if (date_cmp(&s->date, &first) < 0)
            first = s->date;
        if (date_cmp(&s->date, &last) > 0)
            last = s->date;
        if (best == NULL || sale_revenue(s) > sale_revenue(best))
            best = s;
    }

    printf("\n=== Общая сводка ===\n");
    printf("Период:                     %04d-%02d-%02d .. %04d-%02d-%02d\n",
           first.year, first.month, first.day, last.year, last.month, last.day);
    printf("Корректных записей:         %zu\n", list->size);
    printf("Продано единиц:             %ld\n", units);
    printf("Суммарная выручка:          %.2f\n", revenue);
    printf("Средний чек (на продажу):   %.2f\n", revenue / (double)list->size);
    printf("Средняя цена единицы:       %.2f\n", revenue / (double)units);
    printf("Крупнейшая продажа:         %s, %ld шт. x %.2f = %.2f (%04d-%02d-%02d)\n",
           best->product, best->quantity, best->price, sale_revenue(best),
           best->date.year, best->date.month, best->date.day);
}

/* ---- сравнение элементов для qsort ---- */
static int cmp_revenue_desc(const void *a, const void *b)
{
    const Entry *x = *(const Entry *const *)a;
    const Entry *y = *(const Entry *const *)b;
    if (x->stats.revenue != y->stats.revenue)
        return x->stats.revenue < y->stats.revenue ? 1 : -1;
    return strcmp(x->key, y->key);
}

static int cmp_units_desc(const void *a, const void *b)
{
    const Entry *x = *(const Entry *const *)a;
    const Entry *y = *(const Entry *const *)b;
    if (x->stats.units != y->stats.units)
        return x->stats.units < y->stats.units ? 1 : -1;
    return strcmp(x->key, y->key);
}

static int cmp_key_asc(const void *a, const void *b)
{
    const Entry *x = *(const Entry *const *)a;
    const Entry *y = *(const Entry *const *)b;
    return strcmp(x->key, y->key);
}

void report_table(const char *title, const char *key_header,
                  const HashTable *ht, SortMode mode, size_t limit,
                  double total)
{
    Entry **items;
    size_t i, n = ht->size;
    int (*cmp)(const void *, const void *);

    switch (mode) {
    case SORT_BY_UNITS: cmp = cmp_units_desc; break;
    case SORT_BY_KEY:   cmp = cmp_key_asc;    break;
    default:            cmp = cmp_revenue_desc; break;
    }

    items = ht_entries(ht);
    qsort(items, n, sizeof(Entry *), cmp);
    if (limit != 0 && limit < n)
        n = limit;

    printf("\n=== %s ===\n", title);
    print_cell(key_header, KEY_WIDTH);
    {
        /* заголовки выравниваем по правому краю с учётом UTF-8 */
        static const char *heads[] = {"Продаж", "Единиц", "Выручка", "Ср.цена",
                                      "Мин.цена", "Макс.цена", "Доля"};
        static const size_t widths[] = {7, 9, 13, 11, 11, 11, 8};
        size_t h;
        for (h = 0; h < ARRAY_LEN(heads); h++) {
            size_t w = utf8_width(heads[h]);
            while (w++ < widths[h])
                putchar(' ');
            fputs(heads[h], stdout);
        }
        putchar('\n');
    }
    print_line(KEY_WIDTH + 70);
    for (i = 0; i < n; i++) {
        const Stats *st = &items[i]->stats;
        print_cell(items[i]->key, KEY_WIDTH);
        printf("%7zu %8ld %12.2f %10.2f %10.2f %10.2f %6.1f%%\n",
               st->rows, st->units, st->revenue,
               st->revenue / (double)st->units,     /* средняя цена за единицу */
               st->min_price, st->max_price,
               total > 0 ? st->revenue * 100.0 / total : 0.0);
    }
    if (n < ht->size)
        printf("... показаны %zu из %zu\n", n, ht->size);
    free(items);
}
