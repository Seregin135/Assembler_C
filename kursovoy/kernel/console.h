/* console.h — собственные функции ввода-вывода поверх BIOS */
#ifndef CONSOLE_H
#define CONSOLE_H

#include "types.h"

void con_putc(char c);              /* '\n' превращается в CR+LF */
void con_puts(const char *s);
void con_put_dec(u32 value);        /* десятичное число */
void con_put_dec2(u32 value);       /* две цифры с ведущим нулём: 07 */
void con_put_hex(u32 value, int digits);
void con_clear(void);

/* Чтение строки с клавиатуры с эхом и поддержкой Backspace.
   Читает не больше max-1 символов, завершает строку нулём.
   Возвращает длину строки. */
size_t con_readline(char *buf, size_t max);

#endif
