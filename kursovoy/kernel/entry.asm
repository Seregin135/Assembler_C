; =====================================================================
; entry.asm — точка входа ядра (первые байты kernel.bin, адрес 0x8000)
;
; Загрузчик прыгает сюда с DL = номер загрузочного диска.
; Задачи: настроить сегменты и 32-битный указатель стека, обнулить .bss
; (её нет в файле ядра) и вызвать kmain(boot_drive) на C.
;
; Код на C собран с clang -m16: он работает в реальном режиме, но
; использует 32-битные регистры и соглашение cdecl с 4-байтным адресом
; возврата. Поэтому вызов делается командой CALL с префиксом 32 бит.
; =====================================================================
BITS 16

section .entry progbits alloc exec

global _start
extern kmain
extern __bss_start
extern __bss_end

_start:
    cli
    xor     ax, ax
    mov     ds, ax
    mov     es, ax
    mov     fs, ax
    mov     gs, ax
    mov     ss, ax
    mov     esp, 0x7C00             ; весь ESP: старшая половина должна быть 0
    sti
    cld

    movzx   edx, dl                 ; сохранить номер диска
    push    edx

    ; обнуление .bss: ES:EDI = начало, ECX = длина
    mov     edi, __bss_start
    mov     ecx, __bss_end
    sub     ecx, edi
    xor     al, al
    a32 rep stosb

    ; kmain(boot_drive) — аргумент уже лежит в стеке
    call    dword kmain

.hang:                              ; kmain не должна возвращаться
    cli
    hlt
    jmp     .hang
