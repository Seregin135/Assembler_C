/* linker.ld — раскладка ядра в памяти
 * Ядро — «плоский» двоичный файл без заголовков: первый байт файла
 * окажется по адресу 0x8000, куда его положит загрузчик.
 */
ENTRY(_start)

SECTIONS
{
    . = 0x8000;

    .text : {
        *(.entry)               /* entry.asm обязан быть первым */
        *(.text .text.*)
    }
    .rodata : { *(.rodata .rodata.*) }
    .data   : { *(.data .data.*) }

    /* .bss не попадает в файл: её обнуляет entry.asm */
    .bss (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        __bss_end = .;
    }
    __kernel_end = .;

    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}

/* В реальном режиме с нулевыми сегментами адресуются только первые 64 КБ */
ASSERT(__kernel_end <= 0x10000, "kernel does not fit below 64 KB")
