/* shell.c — цикл REPL и реализация команд
 *
 * Строка разбирается так:   <пробелы> команда <пробелы> аргументы
 * Команда ищется в таблице commands[], её обработчик получает строку
 * аргументов (для echo — всё после имени команды, пробелы внутри сохраняются).
 */
#include "shell.h"
#include "console.h"
#include "bios.h"
#include "kstring.h"

#define LINE_MAX    78              /* ширина экрана 80 минус приглашение */
#define NAME_MAX    16
#define OS_NAME     "MiniOS"
#define OS_VERSION  "1.0"
#define TICKS_PER_SEC_X10 182       /* таймер BIOS: 18.2 тика в секунду */

extern char _start[];               /* символы из linker.ld */
extern char __kernel_end[];

static u32 g_boot_drive;

typedef struct {
    const char *name;
    const char *args;               /* подсказка по аргументам */
    const char *help;
    void (*handler)(const char *args);
} Command;

static void cmd_help(const char *args);
static void cmd_time(const char *args);
static void cmd_date(const char *args);
static void cmd_echo(const char *args);
static void cmd_clear(const char *args);
static void cmd_mem(const char *args);
static void cmd_uptime(const char *args);
static void cmd_reboot(const char *args);

static const Command commands[] = {
    {"help",   "",         "system information and list of commands", cmd_help},
    {"time",   "",         "current time from the BIOS real-time clock", cmd_time},
    {"echo",   "<text>",   "print the text",                          cmd_echo},
    {"date",   "",         "current date from the BIOS",              cmd_date},
    {"clear",  "",         "clear the screen",                        cmd_clear},
    {"mem",    "",         "memory map: conventional memory, kernel", cmd_mem},
    {"uptime", "",         "time since boot (BIOS timer ticks)",      cmd_uptime},
    {"reboot", "",         "restart the computer",                    cmd_reboot},
};
#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static u32 g_boot_ticks;

/* ------------------------------------------------------------------ */

static void cmd_help(const char *args)
{
    u32 i;
    (void)args;
    con_puts(OS_NAME " " OS_VERSION " - minimal real-mode operating system\n");
    con_puts("x86 Legacy BIOS, kernel in C, I/O via BIOS interrupts 10h/16h/1Ah\n");
    con_puts("Boot drive: 0x");
    con_put_hex(g_boot_drive, 2);
    con_puts(g_boot_drive >= 0x80 ? " (hard disk)\n" : " (floppy)\n");
    con_puts("\nCommands:\n");
    for (i = 0; i < COMMAND_COUNT; i++) {
        size_t w = k_strlen(commands[i].name) + k_strlen(commands[i].args);
        con_puts("  ");
        con_puts(commands[i].name);
        if (commands[i].args[0]) {
            con_putc(' ');
            con_puts(commands[i].args);
            w++;
        }
        while (w++ < 16)
            con_putc(' ');
        con_puts(commands[i].help);
        con_putc('\n');
    }
}

static void cmd_time(const char *args)
{
    BiosTime t;
    (void)args;
    if (!bios_get_time(&t)) {
        con_puts("Error: real-time clock is not running\n");
        return;
    }
    con_puts("Time: ");
    con_put_dec2(t.hours);
    con_putc(':');
    con_put_dec2(t.minutes);
    con_putc(':');
    con_put_dec2(t.seconds);
    con_puts(" (RTC, INT 1Ah AH=02h)\n");
}

static void cmd_date(const char *args)
{
    BiosDate d;
    (void)args;
    if (!bios_get_date(&d)) {
        con_puts("Error: real-time clock is not running\n");
        return;
    }
    con_puts("Date: ");
    con_put_dec(d.year);
    con_putc('-');
    con_put_dec2(d.month);
    con_putc('-');
    con_put_dec2(d.day);
    con_puts(" (RTC, INT 1Ah AH=04h)\n");
}

static void cmd_echo(const char *args)
{
    con_puts(args);
    con_putc('\n');
}

static void cmd_clear(const char *args)
{
    (void)args;
    con_clear();
}

static void cmd_mem(const char *args)
{
    u32 start = (u32)_start, end = (u32)__kernel_end;
    (void)args;
    con_puts("Conventional memory: ");
    con_put_dec(bios_get_conventional_kb());
    con_puts(" KB (INT 12h)\n");
    con_puts("  0x00000-0x003FF  interrupt vector table\n");
    con_puts("  0x00400-0x004FF  BIOS data area\n");
    con_puts("  0x00500-0x07BFF  free / kernel stack (grows down from 0x7C00)\n");
    con_puts("  0x07C00-0x07DFF  boot sector\n");
    con_puts("  0x");
    con_put_hex(start, 5);
    con_puts("-0x");
    con_put_hex(end - 1, 5);
    con_puts("  kernel (");
    con_put_dec(end - start);
    con_puts(" bytes incl. .bss)\n");
}

static void cmd_uptime(const char *args)
{
    u32 ticks = bios_get_ticks() - g_boot_ticks;
    u32 secs = ticks * 10 / TICKS_PER_SEC_X10;
    (void)args;
    con_puts("Uptime: ");
    con_put_dec(secs / 60);
    con_puts(" min ");
    con_put_dec(secs % 60);
    con_puts(" s (");
    con_put_dec(ticks);
    con_puts(" timer ticks)\n");
}

static void cmd_reboot(const char *args)
{
    (void)args;
    con_puts("Rebooting...\n");
    bios_reboot();
}

/* ------------------------------------------------------------------ */

/* Выполнить одну строку: выделить имя команды и найти её в таблице */
static void execute(const char *line)
{
    char name[NAME_MAX];
    size_t n = 0;
    u32 i;

    line = k_skip_spaces(line);
    if (*line == '\0')
        return;                                 /* пустая строка */

    while (*line && !k_isspace(*line)) {
        if (n + 1 < NAME_MAX)
            name[n++] = *line;
        line++;
    }
    name[n] = '\0';
    line = k_skip_spaces(line);                 /* теперь line — аргументы */

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (k_strcmp(name, commands[i].name) == 0) {
            commands[i].handler(line);
            return;
        }
    }
    con_puts("Unknown command: ");
    con_puts(name);
    con_puts(". Type 'help' for the list of commands.\n");
}

void shell_run(u32 boot_drive)
{
    char line[LINE_MAX];

    g_boot_drive = boot_drive;
    g_boot_ticks = bios_get_ticks();

    for (;;) {                                  /* REPL */
        con_puts(OS_NAME "> ");                 /* Print prompt */
        con_readline(line, sizeof(line));       /* Read */
        execute(line);                          /* Eval + Print */
    }                                           /* Loop */
}
