/* bios.h — обёртки над прерываниями BIOS (единственный способ ядра
 * общаться с экраном, клавиатурой, часами и памятью) */
#ifndef BIOS_H
#define BIOS_H

#include "types.h"

/* Время и дата из микросхемы часов реального времени (RTC).
   BIOS возвращает их в двоично-десятичном коде (BCD), здесь — уже обычные числа. */
typedef struct {
    u8 hours, minutes, seconds;
} BiosTime;

typedef struct {
    u16 year;
    u8 month, day;
} BiosDate;

void bios_putc(char c);                 /* INT 10h, AH=0Eh — вывод символа (телетайп) */
void bios_set_text_mode(void);          /* INT 10h, AH=00h, AL=03h — 80x25, очистка экрана */
u16  bios_getkey(void);                 /* INT 16h, AH=00h — ждать клавишу: AH=скан-код, AL=ASCII */
int  bios_get_time(BiosTime *t);        /* INT 1Ah, AH=02h; 0 — ошибка (часы не идут) */
int  bios_get_date(BiosDate *d);        /* INT 1Ah, AH=04h */
u16  bios_get_conventional_kb(void);    /* INT 12h — объём базовой памяти в КБ */
u32  bios_get_ticks(void);              /* INT 1Ah, AH=00h — тики таймера с полуночи (~18.2 Гц) */
void bios_reboot(void);                 /* перезагрузка через контроллер клавиатуры */

#endif
