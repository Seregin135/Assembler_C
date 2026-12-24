/* sale.h — запись о продаже и динамический список записей */
#ifndef SALE_H
#define SALE_H

#include <stddef.h>

/* Ожидаемые столбцы входного файла (порядок фиксирован) */
enum {
    COL_DATE = 0,   /* дата ГГГГ-ММ-ДД            */
    COL_PRODUCT,    /* название товара            */
    COL_CATEGORY,   /* категория                  */
    COL_QTY,        /* количество, целое > 0      */
    COL_PRICE,      /* цена за единицу, >= 0      */
    COL_COUNT       /* число обязательных столбцов */
};

typedef struct {
    int year, month, day;
} Date;

typedef struct Sale {
    Date date;
    char *product;          /* строки — в динамической памяти */
    char *category;
    long quantity;
    double price;           /* цена за единицу */
    struct Sale *next;      /* следующий элемент списка */
} Sale;

/* Односвязный список с указателем на хвост: добавление за O(1),
   порядок записей совпадает с порядком строк в файле. */
typedef struct {
    Sale *head;
    Sale *tail;
    size_t size;
} SaleList;

/* Преобразует массив текстовых полей в запись.
   Возвращает новую запись или NULL; при NULL в err пишется причина. */
Sale *sale_parse(char **fields, int nfields, char *err, size_t errsz);

double sale_revenue(const Sale *s);

void sale_list_init(SaleList *list);
void sale_list_append(SaleList *list, Sale *s);
void sale_list_free(SaleList *list);

#endif
