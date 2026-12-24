/* report.h — анализ данных и вывод отчётов */
#ifndef REPORT_H
#define REPORT_H

#include "sale.h"
#include "hashtable.h"

typedef enum {
    SORT_BY_REVENUE,    /* по выручке, по убыванию   */
    SORT_BY_UNITS,      /* по количеству, по убыванию */
    SORT_BY_KEY         /* по ключу, по возрастанию   */
} SortMode;

/* Группирует продажи по товару, категории и месяцу (ГГГГ-ММ) */
typedef struct {
    HashTable *by_product;
    HashTable *by_category;
    HashTable *by_month;
} Aggregates;

void aggregates_build(const SaleList *list, Aggregates *agg);
void aggregates_free(Aggregates *agg);

/* Общая сводка по всем записям */
void report_overall(const SaleList *list);

/* Таблица по группам; limit = 0 — без ограничения числа строк */
void report_table(const char *title, const char *key_header,
                  const HashTable *ht, SortMode mode, size_t limit,
                  double total_revenue);

double total_revenue(const SaleList *list);

#endif
