/* sale.c — преобразование текстовых полей в запись и работа со списком */
#include <errno.h>
#include <math.h>
#include <string.h>

#include "common.h"
#include "sale.h"

#define MAX_PRICE     1e9
#define MAX_QUANTITY  1000000L

static int is_leap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

/* Разбор даты строго в формате ГГГГ-ММ-ДД с проверкой дня месяца */
static int parse_date(const char *s, Date *d)
{
    static const int days_in_month[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int i, max_day;

    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-')
        return 0;
    for (i = 0; i < 10; i++)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
            return 0;

    d->year  = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 + (s[3] - '0');
    d->month = (s[5] - '0') * 10 + (s[6] - '0');
    d->day   = (s[8] - '0') * 10 + (s[9] - '0');

    if (d->month < 1 || d->month > 12 || d->year < 1900)
        return 0;
    max_day = days_in_month[d->month - 1];
    if (d->month == 2 && is_leap(d->year))
        max_day = 29;
    return d->day >= 1 && d->day <= max_day;
}

/* Целое число: вся строка должна быть числом (strtol + проверка конца) */
static int parse_long(const char *s, long *out)
{
    char *end;
    long v;
    if (*s == '\0')
        return 0;
    errno = 0;
    v = strtol(s, &end, 10);
    if (errno == ERANGE || *end != '\0')
        return 0;
    *out = v;
    return 1;
}

/* Дробное число; допускается десятичная запятая ("12,50"),
   которая часто встречается в CSV с разделителем ';'. */
static int parse_double(const char *s, double *out)
{
    char buf[64];
    char *end, *p;
    double v;
    size_t n = strlen(s);

    if (n == 0 || n >= sizeof(buf))
        return 0;
    memcpy(buf, s, n + 1);
    p = strchr(buf, ',');
    if (p != NULL)
        *p = '.';

    errno = 0;
    v = strtod(buf, &end);
    if (errno == ERANGE || *end != '\0' || !isfinite(v))
        return 0;
    *out = v;
    return 1;
}

Sale *sale_parse(char **fields, int nfields, char *err, size_t errsz)
{
    Date date;
    long qty;
    double price;
    Sale *s;

    if (nfields != COL_COUNT) {
        snprintf(err, errsz, "ожидалось %d полей, получено %d", COL_COUNT, nfields);
        return NULL;
    }
    if (!parse_date(fields[COL_DATE], &date)) {
        snprintf(err, errsz, "некорректная дата \"%s\"", fields[COL_DATE]);
        return NULL;
    }
    if (fields[COL_PRODUCT][0] == '\0') {
        snprintf(err, errsz, "пустое название товара");
        return NULL;
    }
    if (fields[COL_CATEGORY][0] == '\0') {
        snprintf(err, errsz, "пустая категория");
        return NULL;
    }
    if (!parse_long(fields[COL_QTY], &qty) || qty <= 0 || qty > MAX_QUANTITY) {
        snprintf(err, errsz, "некорректное количество \"%s\"", fields[COL_QTY]);
        return NULL;
    }
    if (!parse_double(fields[COL_PRICE], &price) || price < 0 || price > MAX_PRICE) {
        snprintf(err, errsz, "некорректная цена \"%s\"", fields[COL_PRICE]);
        return NULL;
    }

    s = (Sale *)malloc(sizeof(Sale));
    CHECK_ALLOC(s);
    s->date = date;
    s->product = str_dup(fields[COL_PRODUCT]);
    s->category = str_dup(fields[COL_CATEGORY]);
    s->quantity = qty;
    s->price = price;
    s->next = NULL;
    return s;
}

double sale_revenue(const Sale *s)
{
    return (double)s->quantity * s->price;
}

void sale_list_init(SaleList *list)
{
    list->head = list->tail = NULL;
    list->size = 0;
}

void sale_list_append(SaleList *list, Sale *s)
{
    s->next = NULL;
    if (list->tail == NULL)
        list->head = s;
    else
        list->tail->next = s;
    list->tail = s;
    list->size++;
}

void sale_list_free(SaleList *list)
{
    Sale *cur = list->head;
    while (cur != NULL) {
        Sale *next = cur->next;
        free(cur->product);
        free(cur->category);
        free(cur);
        cur = next;
    }
    sale_list_init(list);
}
