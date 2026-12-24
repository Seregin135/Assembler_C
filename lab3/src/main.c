/* main.c — разбор аргументов, загрузка CSV, вызов отчётов
 *
 * Использование:  csvstat <файл.csv> [--top N]
 */
#include <string.h>
#ifdef _WIN32
#include <windows.h>        /* SetConsoleOutputCP — русский текст в консоли */
#endif
/* Отладочная сборка MSVC (/MTd /D_DEBUG): при выходе отладочная куча CRT
   печатает в stderr все неосвобождённые блоки памяти. */
#if defined(_MSC_VER) && defined(_DEBUG)
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#define ENABLE_LEAK_CHECK()                                                  \
    do {                                                                     \
        _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);        \
        _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);                     \
        _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);                   \
    } while (0)
#else
#define ENABLE_LEAK_CHECK() ((void)0)
#endif

#include "common.h"
#include "csv.h"
#include "sale.h"
#include "report.h"

#define DEFAULT_TOP 5
#define ERR_TEXT_SIZE 160

/* Счётчики результата загрузки */
typedef struct {
    size_t lines;       /* строк данных (без заголовка) */
    size_t blank;       /* пустых строк                 */
    size_t errors;      /* отброшенных строк            */
} LoadInfo;

static void report_error(LoadInfo *info, size_t line_no, const char *msg)
{
    info->errors++;
    if (info->errors <= MAX_REPORTED_ERRORS)
        printf("  строка %zu: %s — пропущена\n", line_no, msg);
}

/* Загружает файл в список. Возвращает 0 при успехе, иначе код ошибки. */
static int load_csv(const char *path, SaleList *list, LoadInfo *info)
{
    FILE *f;
    char *line, *hdr;
    char *fields[CSV_MAX_FIELDS];
    char delim, err[ERR_TEXT_SIZE];
    int n;
    size_t line_no = 1;

    memset(info, 0, sizeof(*info));
    f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "Ошибка: не удалось открыть файл \"%s\"\n", path);
        return 1;
    }

    /* ---- заголовок ---- */
    line = csv_read_line(f);
    if (line == NULL) {
        fprintf(stderr, "Ошибка: файл \"%s\" пуст\n", path);
        fclose(f);
        return 2;
    }
    hdr = line;
    if ((unsigned char)hdr[0] == 0xEF && (unsigned char)hdr[1] == 0xBB &&
        (unsigned char)hdr[2] == 0xBF)
        hdr += 3;                               /* пропускаем UTF-8 BOM */
    delim = csv_detect_delim(hdr);
    n = csv_split(hdr, delim, fields, CSV_MAX_FIELDS);
    if (n != COL_COUNT) {
        fprintf(stderr, "Ошибка: в заголовке %d столбцов, ожидается %d "
                        "(дата, товар, категория, количество, цена)\n", n, COL_COUNT);
        free(line);
        fclose(f);
        return 3;
    }
    printf("Файл: %s\nРазделитель: '%c'\nСтолбцы: %s | %s | %s | %s | %s\n",
           path, delim, fields[0], fields[1], fields[2], fields[3], fields[4]);
    free(line);

    /* ---- данные ---- */
    printf("\nРазбор строк:\n");
    while ((line = csv_read_line(f)) != NULL) {
        line_no++;
        if (csv_is_blank(line)) {
            info->blank++;
            free(line);
            continue;
        }
        info->lines++;
        n = csv_split(line, delim, fields, CSV_MAX_FIELDS);
        if (n < 0) {
            report_error(info, line_no, "незакрытая кавычка или слишком много полей");
        } else {
            Sale *s = sale_parse(fields, n, err, sizeof(err));
            if (s == NULL)
                report_error(info, line_no, err);
            else
                sale_list_append(list, s);
        }
        free(line);
    }
    if (ferror(f)) {
        fprintf(stderr, "Ошибка чтения файла \"%s\"\n", path);
        fclose(f);
        return 4;
    }
    fclose(f);

    if (info->errors > MAX_REPORTED_ERRORS)
        printf("  ... и ещё %zu ошибок\n", info->errors - MAX_REPORTED_ERRORS);
    if (info->errors == 0)
        printf("  ошибок нет\n");
    printf("Итого: строк данных %zu, принято %zu, отброшено %zu, пустых %zu\n",
           info->lines, list->size, info->errors, info->blank);
    return 0;
}

static void usage(void)
{
    printf("Использование: csvstat <файл.csv> [--top N]\n"
           "Формат: дата(ГГГГ-ММ-ДД);товар;категория;количество;цена\n"
           "Разделитель ';' или ',' определяется автоматически.\n");
}

int main(int argc, char **argv)
{
    SaleList list;
    LoadInfo info;
    Aggregates agg;
    const char *path = NULL;
    long top = DEFAULT_TOP;
    double total;
    int i, rc;

    ENABLE_LEAK_CHECK();
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--top") == 0 && i + 1 < argc) {
            char *end;
            top = strtol(argv[++i], &end, 10);
            if (*end != '\0' || top <= 0) {
                fprintf(stderr, "Ошибка: --top ожидает положительное число\n");
                return 1;
            }
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage();
            return 0;
        } else if (path == NULL) {
            path = argv[i];
        } else {
            usage();
            return 1;
        }
    }
    if (path == NULL) {
        usage();
        return 1;
    }

    sale_list_init(&list);
    rc = load_csv(path, &list, &info);
    if (rc != 0) {
        sale_list_free(&list);
        return rc;
    }
    if (list.size == 0) {
        printf("\nНет ни одной корректной записи — анализ невозможен.\n");
        return 5;
    }

    total = total_revenue(&list);
    report_overall(&list);

    aggregates_build(&list, &agg);
    report_table("Статистика по товарам (по выручке)", "Товар",
                 agg.by_product, SORT_BY_REVENUE, 0, total);
    report_table("Статистика по категориям", "Категория",
                 agg.by_category, SORT_BY_REVENUE, 0, total);
    report_table("Динамика по месяцам", "Месяц",
                 agg.by_month, SORT_BY_KEY, 0, total);
    {
        char title[64];
        snprintf(title, sizeof(title), "Топ-%ld товаров по количеству", top);
        report_table(title, "Товар", agg.by_product, SORT_BY_UNITS, (size_t)top, total);
    }

    aggregates_free(&agg);
    sale_list_free(&list);
    return 0;
}
