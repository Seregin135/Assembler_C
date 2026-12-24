/* console.c — вывод чисел и строк, ввод строки с редактированием */
#include "console.h"
#include "bios.h"

#define KEY_ENTER     0x0D
#define KEY_BACKSPACE 0x08

void con_putc(char c)
{
    if (c == '\n')
        bios_putc('\r');            /* BIOS-телетайп: CR — в начало строки, LF — вниз */
    bios_putc(c);
}

void con_puts(const char *s)
{
    while (*s)
        con_putc(*s++);
}

void con_put_dec(u32 value)
{
    char buf[11];                   /* 4294967295 — 10 цифр + '\0' */
    int i = 10;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0);
    con_puts(&buf[i]);
}

void con_put_dec2(u32 value)
{
    con_putc((char)('0' + (value / 10) % 10));
    con_putc((char)('0' + value % 10));
}

void con_put_hex(u32 value, int digits)
{
    static const char hex[] = "0123456789ABCDEF";
    int shift;
    for (shift = (digits - 1) * 4; shift >= 0; shift -= 4)
        con_putc(hex[(value >> shift) & 0xF]);
}

void con_clear(void)
{
    bios_set_text_mode();
}

size_t con_readline(char *buf, size_t max)
{
    size_t len = 0;

    for (;;) {
        u16 key = bios_getkey();
        char c = (char)(key & 0xFF);    /* AL — ASCII, 0 у служебных клавиш */

        if (c == KEY_ENTER) {
            con_putc('\n');
            break;
        }
        if (c == KEY_BACKSPACE) {
            if (len > 0) {
                len--;
                con_puts("\b \b");      /* шаг назад, затереть пробелом, снова назад */
            }
            continue;
        }
        if (c >= 32 && c < 127 && len + 1 < max) {
            buf[len++] = c;
            con_putc(c);                /* эхо */
        }
        /* стрелки, F1..F12 и лишние символы при заполненном буфере игнорируются */
    }
    buf[len] = '\0';
    return len;
}
