/* bios.c — вызовы BIOS через встроенный ассемблер
 *
 * Код ядра собран с clang -m16 и выполняется в реальном режиме, поэтому
 * команда INT работает напрямую. Регистры передаются через ограничения
 * GCC/Clang: "a" = EAX, "b" = EBX, "c" = ECX, "d" = EDX.
 * Некоторые BIOS портят регистры, которые обещают сохранить (например BP при
 * прокрутке экрана), поэтому вызовы вывода обёрнуты в PUSHAL/POPAL.
 */
#include "bios.h"

/* BCD -> двоичное: 0x59 -> 59 */
static u8 bcd_to_bin(u8 v)
{
    return (u8)((v >> 4) * 10 + (v & 0x0F));
}

void bios_putc(char c)
{
    u32 ax = 0x0E00u | (u8)c;           /* AH=0Eh, AL=символ */
    u32 bx = 0x0007u;                   /* BH=страница 0, BL=цвет (для графики) */
    __asm__ volatile("pushal\n\t"
                     "int $0x10\n\t"
                     "popal"
                     :
                     : "a"(ax), "b"(bx)
                     : "memory", "cc");
}

void bios_set_text_mode(void)
{
    __asm__ volatile("pushal\n\t"
                     "int $0x10\n\t"
                     "popal"
                     :
                     : "a"(0x0003u)     /* AH=00h, AL=03h: текст 80x25, 16 цветов */
                     : "memory", "cc");
}

u16 bios_getkey(void)
{
    u32 ax = 0x0000u;                   /* AH=00h — блокирующее чтение клавиши */
    __asm__ volatile("int $0x16"
                     : "+a"(ax)
                     :
                     : "memory", "cc");
    return (u16)ax;
}

int bios_get_time(BiosTime *t)
{
    u32 ax = 0x0200u, cx, dx;
    u8 failed;
    /* CLC: часть BIOS не сбрасывает CF при успехе */
    __asm__ volatile("clc\n\t"
                     "int $0x1a\n\t"
                     "setc %3"
                     : "+a"(ax), "=c"(cx), "=d"(dx), "=b"(failed)
                     :
                     : "memory", "cc");
    if (failed)
        return 0;
    t->hours   = bcd_to_bin((u8)(cx >> 8));     /* CH */
    t->minutes = bcd_to_bin((u8)cx);            /* CL */
    t->seconds = bcd_to_bin((u8)(dx >> 8));     /* DH */
    return 1;
}

int bios_get_date(BiosDate *d)
{
    u32 ax = 0x0400u, cx, dx;
    u8 failed;
    __asm__ volatile("clc\n\t"
                     "int $0x1a\n\t"
                     "setc %3"
                     : "+a"(ax), "=c"(cx), "=d"(dx), "=b"(failed)
                     :
                     : "memory", "cc");
    if (failed)
        return 0;
    d->year  = (u16)(bcd_to_bin((u8)(cx >> 8)) * 100 + bcd_to_bin((u8)cx)); /* CH=век, CL=год */
    d->month = bcd_to_bin((u8)(dx >> 8));       /* DH */
    d->day   = bcd_to_bin((u8)dx);              /* DL */
    return 1;
}

u16 bios_get_conventional_kb(void)
{
    u32 ax;
    __asm__ volatile("int $0x12" : "=a"(ax) : : "memory", "cc");
    return (u16)ax;
}

u32 bios_get_ticks(void)
{
    u32 ax = 0x0000u, cx, dx;
    __asm__ volatile("int $0x1a"
                     : "+a"(ax), "=c"(cx), "=d"(dx)
                     :
                     : "memory", "cc");
    return ((cx & 0xFFFFu) << 16) | (dx & 0xFFFFu);   /* CX:DX */
}

static void outb(u16 port, u8 value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static u8 inb(u16 port)
{
    u8 v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

void bios_reboot(void)
{
    /* Ждём, пока входной буфер контроллера клавиатуры 8042 освободится,
       и подаём команду 0xFE — импульс на линии сброса процессора. */
    while (inb(0x64) & 0x02)
        ;
    outb(0x64, 0xFE);
    /* Если не сработало — прыжок на вектор сброса FFFF:0000 */
    __asm__ volatile("ljmp $0xFFFF, $0x0000");
}
