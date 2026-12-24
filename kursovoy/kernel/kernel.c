/* kernel.c — главная функция ядра
 *
 * Вызывается из entry.asm: kmain(boot_drive).
 * Стандартной библиотеки и рантайма нет: никакого printf, malloc, main —
 * всё, что нужно, реализовано в console.c, kstring.c и bios.c.
 */
#include "types.h"
#include "console.h"
#include "shell.h"

void kmain(u32 boot_drive)
{
    con_clear();
    con_puts("========================================\n");
    con_puts("  MiniOS 1.0  (x86 real mode, BIOS)\n");
    con_puts("========================================\n");
    con_puts("Kernel loaded at 0x8000, boot drive 0x");
    con_put_hex(boot_drive, 2);
    con_puts("\nType 'help' for the list of commands.\n\n");

    shell_run(boot_drive);              /* не возвращается */
}
