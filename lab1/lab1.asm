; =====================================================================
; Лабораторная работа №1. Основы программирования на ассемблере
; Ассемблер: MASM x64 (ml64.exe), Windows x64, вывод через printf (CRT)
;
; Программа:
;   1) читает операнды из памяти, выполняет +, -, *, / в регистрах
;      и записывает результаты обратно в память;
;   2) выполняет побитовые операции AND, OR, XOR, NOT, SHL, SHR, SAR,
;      ROL, TEST, BT;
;   3) обходит массив в памяти (сумма, максимум, квадраты элементов);
;   4) показывает состояние флагов CF, PF, ZF, SF, OF после
;      специально подобранных операций.
;
; Соглашение о вызовах Windows x64:
;   аргументы: RCX, RDX, R8, R9, далее через стек ([rsp+20h] ...);
;   перед CALL нужно 32 байта "теневого" пространства и RSP, кратный 16;
;   RAX, RCX, RDX, R8-R11 могут портиться вызываемой функцией,
;   RBX, RSI, RDI, RBP, R12-R15 вызываемая функция обязана сохранить.
; =====================================================================
option casemap:none

extrn printf:proc
extrn SetConsoleOutputCP:proc

; ---------------------------------------------------------------------
; Макрос: сохранить текущие флаги (RFLAGS) и напечатать их с подписью.
; PUSHFQ кладёт RFLAGS в стек, POP RDX забирает их в регистр.
; Сами PUSHFQ/POP флаги не меняют, поэтому мы видим флаги
; именно той команды, что стояла перед макросом.
; ---------------------------------------------------------------------
SHOWFLAGS MACRO label_str
    pushfq
    pop     rdx
    lea     rcx, label_str
    call    show_flags
ENDM

; Номера битов флагов в регистре RFLAGS
CF_BIT  equ 0
PF_BIT  equ 2
ZF_BIT  equ 6
SF_BIT  equ 7
OF_BIT  equ 11

ARR_LEN equ 6

.data
; ----------------------------- исходные данные -----------------------
valA        dq 25
valB        dq 7
bitsVal     dq 0ABCDh          ; 1010 1011 1100 1101
maskVal     dq 0F0F0h          ; 1111 0000 1111 0000
negVal      dq -64
arr         dq 10, -3, 42, 7, 100, -18

; ----------------------------- результаты (пишем сюда) ---------------
resAdd      dq 0
resSub      dq 0
resMulLo    dq 0
resMulHi    dq 0
resQuot     dq 0
resRem      dq 0
resAnd      dq 0
resOr       dq 0
resXor      dq 0
resNot      dq 0
resShl      dq 0
resShr      dq 0
resSar      dq 0
resRol      dq 0
resSum      dq 0
resMax      dq 0
squares     dq ARR_LEN dup(0)

; ----------------------------- строки --------------------------------
sTitle      db "===== Лабораторная работа №1: регистры, память, флаги =====", 10, 0
sArith      db 10, "--- 1. Арифметика (A = %lld, B = %lld, читаем из памяти) ---", 10, 0
sAdd        db "ADD  : A + B          = %lld", 10, 0
sSub        db "SUB  : A - B          = %lld", 10, 0
sMul        db "IMUL : A * B          = %lld  (RDX:RAX = %016llX:%016llX)", 10, 0
sDiv        db "IDIV : A / B          = %lld, остаток %lld", 10, 0
sExpr       db "Выражение (A+B)*(A-B)/B = %lld (считали из ячеек памяти resAdd/resSub)", 10, 0

sBits       db 10, "--- 2. Побитовые операции (X = 0x%llX, MASK = 0x%llX) ---", 10, 0
sAnd        db "AND  : X & MASK        = 0x%llX", 10, 0
sOr         db "OR   : X | MASK        = 0x%llX", 10, 0
sXor        db "XOR  : X ^ MASK        = 0x%llX", 10, 0
sNot        db "NOT  : ~X              = 0x%016llX", 10, 0
sShl        db "SHL  : X << 4          = 0x%llX  (умножение на 16)", 10, 0
sShr        db "SHR  : X >> 4          = 0x%llX  (беззнаковое деление на 16)", 10, 0
sSar        db "SAR  : -64 >> 2        = %lld  (знаковый сдвиг сохраняет знак)", 10, 0
sRol        db "ROL  : X rol 8         = 0x%llX", 10, 0
sBt         db "BT   : бит 3 числа X   = %lld  (попал во флаг CF)", 10, 0
sXorSelf    db "XOR  : RAX ^ RAX       = %lld  (быстрое обнуление регистра)", 10, 0

sMem        db 10, "--- 3. Работа с массивом в памяти ---", 10, 0
sArrHead    db "Массив arr: ", 0
sItem       db "%lld ", 0
sNewLine    db 10, 0
sSum        db "Сумма элементов     = %lld", 10, 0
sMax        db "Максимум            = %lld", 10, 0
sSqHead     db "Квадраты (записаны в массив squares): ", 0

sFlags      db 10, "--- 4. Флаги процессора ---", 10, 0
sFlagFmt    db "CF=%lld PF=%lld ZF=%lld SF=%lld OF=%lld  | %s", 10, 0
fZ          db "5 - 5 = 0            (ZF=1)", 0
fNeg        db "3 - 5 = -2           (CF=1, SF=1)", 0
fOver       db "7FFF...FFFh + 1      (OF=1, SF=1)", 0
fCarry      db "FFFF...FFFh + 1      (CF=1, ZF=1)", 0
fParE       db "1 + 2 = 3 (0011b)    (PF=1: чётное число 1)", 0
fParO       db "3 + 4 = 7 (0111b)    (PF=0: нечётное число 1)", 0
fAndZ       db "0Fh AND F0h = 0      (ZF=1, CF=OF=0)", 0
fTest       db "TEST X, 1 (бит 0=1)  (ZF=0)", 0
fCmp        db "CMP A, B (25 vs 7)   (ZF=0, SF=OF => A>B)", 0
sCmpRes     db "Условный переход по флагам: JG сработал => A > B", 10, 0
sCmpRes2    db "Условный переход по флагам: JG не сработал => A <= B", 10, 0
sEnd        db 10, "Программа завершена.", 10, 0

.code

; ---------------------------------------------------------------------
; show_flags(RCX = адрес подписи, RDX = значение RFLAGS)
; Выделяет из RFLAGS отдельные биты и печатает их через printf.
; printf получает 7 аргументов: 4 в регистрах, 3 в стеке.
; ---------------------------------------------------------------------
show_flags PROC
    sub     rsp, 48h                ; 32 теневых + 3 аргумента + выравнивание
    mov     r10, rdx                ; R10 = RFLAGS
    mov     [rsp+30h], rcx          ; 7-й аргумент printf: подпись
    lea     rcx, sFlagFmt           ; 1-й аргумент: строка формата

    mov     rdx, r10                ; CF = бит 0 -> 2-й аргумент
    shr     rdx, CF_BIT
    and     rdx, 1

    mov     r8, r10                 ; PF = бит 2 -> 3-й аргумент
    shr     r8, PF_BIT
    and     r8, 1

    mov     r9, r10                 ; ZF = бит 6 -> 4-й аргумент
    shr     r9, ZF_BIT
    and     r9, 1

    mov     rax, r10                ; SF = бит 7 -> 5-й аргумент (в стек)
    shr     rax, SF_BIT
    and     rax, 1
    mov     [rsp+20h], rax

    mov     rax, r10                ; OF = бит 11 -> 6-й аргумент (в стек)
    shr     rax, OF_BIT
    and     rax, 1
    mov     [rsp+28h], rax

    call    printf
    add     rsp, 48h
    ret
show_flags ENDP

; ---------------------------------------------------------------------
; main
; ---------------------------------------------------------------------
main PROC
    push    rbx                     ; сохраняем неизменяемые регистры
    push    rsi
    push    rdi
    push    r12
    sub     rsp, 28h                ; 8 (адрес возврата) + 4*8 + 28h = 80 -> RSP кратен 16

    mov     ecx, 65001              ; кодовая страница UTF-8 для русского текста
    call    SetConsoleOutputCP

    lea     rcx, sTitle
    call    printf

; ======================= 1. АРИФМЕТИКА ===============================
    lea     rcx, sArith
    mov     rdx, valA
    mov     r8, valB
    call    printf

    ; --- сложение: память -> регистр -> память
    mov     rax, valA               ; чтение из памяти
    add     rax, valB               ; операнд прямо из памяти
    mov     resAdd, rax             ; запись в память
    lea     rcx, sAdd
    mov     rdx, rax
    call    printf

    ; --- вычитание
    mov     rax, valA
    sub     rax, valB
    mov     resSub, rax
    lea     rcx, sSub
    mov     rdx, rax
    call    printf

    ; --- умножение: однооперандная IMUL даёт 128-битный результат RDX:RAX
    mov     rax, valA
    imul    valB                    ; RDX:RAX = RAX * valB
    mov     resMulLo, rax
    mov     resMulHi, rdx
    lea     rcx, sMul
    mov     r8, rdx                 ; старшая часть
    mov     r9, rax                 ; младшая часть
    mov     rdx, rax                ; значение
    call    printf

    ; --- деление: CQO расширяет знак RAX в RDX, IDIV делит RDX:RAX
    mov     rax, valA
    cqo
    idiv    valB                    ; RAX = частное, RDX = остаток
    mov     resQuot, rax
    mov     resRem, rdx
    lea     rcx, sDiv
    mov     r8, rdx
    mov     rdx, rax
    call    printf

    ; --- составное выражение, промежуточные значения в RBX/RSI
    mov     rbx, resAdd             ; RBX = A + B   (32)
    mov     rsi, resSub             ; RSI = A - B   (18)
    mov     rax, rbx
    imul    rax, rsi                ; двухоперандная IMUL: RAX = RAX * RSI
    cqo
    idiv    valB
    lea     rcx, sExpr
    mov     rdx, rax
    call    printf

; ======================= 2. ПОБИТОВЫЕ ОПЕРАЦИИ =======================
    lea     rcx, sBits
    mov     rdx, bitsVal
    mov     r8, maskVal
    call    printf

    mov     rbx, bitsVal            ; RBX = X, держим весь раздел
    mov     r12, maskVal            ; R12 = MASK

    mov     rax, rbx
    and     rax, r12
    mov     resAnd, rax
    lea     rcx, sAnd
    mov     rdx, rax
    call    printf

    mov     rax, rbx
    or      rax, r12
    mov     resOr, rax
    lea     rcx, sOr
    mov     rdx, rax
    call    printf

    mov     rax, rbx
    xor     rax, r12
    mov     resXor, rax
    lea     rcx, sXor
    mov     rdx, rax
    call    printf

    mov     rax, rbx
    not     rax
    mov     resNot, rax
    lea     rcx, sNot
    mov     rdx, rax
    call    printf

    mov     rax, rbx
    shl     rax, 4
    mov     resShl, rax
    lea     rcx, sShl
    mov     rdx, rax
    call    printf

    mov     rax, rbx
    shr     rax, 4
    mov     resShr, rax
    lea     rcx, sShr
    mov     rdx, rax
    call    printf

    mov     rax, negVal
    sar     rax, 2
    mov     resSar, rax
    lea     rcx, sSar
    mov     rdx, rax
    call    printf

    mov     rax, rbx
    rol     rax, 8
    mov     resRol, rax
    lea     rcx, sRol
    mov     rdx, rax
    call    printf

    ; BT копирует указанный бит во флаг CF, SETC превращает CF в 0/1
    xor     edx, edx
    bt      rbx, 3
    setc    dl
    lea     rcx, sBt
    call    printf

    mov     rax, 12345
    xor     rax, rax
    lea     rcx, sXorSelf
    mov     rdx, rax
    call    printf

; ======================= 3. МАССИВ В ПАМЯТИ ==========================
    lea     rcx, sMem
    call    printf
    lea     rcx, sArrHead
    call    printf

    lea     rdi, arr                ; RDI = базовый адрес массива
    xor     rsi, rsi                ; RSI = индекс
print_loop:
    lea     rcx, sItem
    mov     rdx, [rdi + rsi*8]      ; адресация: база + индекс*масштаб
    call    printf
    inc     rsi
    cmp     rsi, ARR_LEN
    jl      print_loop
    lea     rcx, sNewLine
    call    printf

    ; сумма, максимум и квадраты в одном проходе
    xor     rbx, rbx                ; RBX = сумма
    mov     r12, [rdi]              ; R12 = максимум (начинаем с arr[0])
    lea     r8, squares             ; R8 = адрес массива результатов
    xor     rsi, rsi
calc_loop:
    mov     rax, [rdi + rsi*8]
    add     rbx, rax                ; сумма
    cmp     rax, r12
    jle     not_max                 ; знаковое сравнение
    mov     r12, rax
not_max:
    imul    rax, rax                ; квадрат
    mov     [r8 + rsi*8], rax       ; запись в память
    inc     rsi
    cmp     rsi, ARR_LEN
    jl      calc_loop
    mov     resSum, rbx
    mov     resMax, r12

    lea     rcx, sSum
    mov     rdx, resSum
    call    printf
    lea     rcx, sMax
    mov     rdx, resMax
    call    printf

    lea     rcx, sSqHead
    call    printf
    lea     rdi, squares
    xor     rsi, rsi
sq_loop:
    lea     rcx, sItem
    mov     rdx, [rdi + rsi*8]
    call    printf
    inc     rsi
    cmp     rsi, ARR_LEN
    jl      sq_loop
    lea     rcx, sNewLine
    call    printf

; ======================= 4. ФЛАГИ ====================================
    lea     rcx, sFlags
    call    printf

    mov     rax, 5
    sub     rax, 5
    SHOWFLAGS fZ

    mov     rax, 3
    sub     rax, 5
    SHOWFLAGS fNeg

    mov     rax, 7FFFFFFFFFFFFFFFh  ; максимальное знаковое 64-битное
    add     rax, 1                  ; знаковое переполнение
    SHOWFLAGS fOver

    mov     rax, -1                 ; FFFF...FFFF
    add     rax, 1                  ; беззнаковый перенос, результат 0
    SHOWFLAGS fCarry

    mov     rax, 1
    add     rax, 2
    SHOWFLAGS fParE

    mov     rax, 3
    add     rax, 4
    SHOWFLAGS fParO

    mov     rax, 0Fh
    and     rax, 0F0h
    SHOWFLAGS fAndZ

    mov     rax, bitsVal
    test    rax, 1                  ; AND без сохранения результата
    SHOWFLAGS fTest

    mov     rax, valA
    cmp     rax, valB               ; SUB без сохранения результата
    SHOWFLAGS fCmp

    ; условный переход использует те же флаги (повторяем CMP,
    ; т.к. вызов printf внутри SHOWFLAGS флаги испортил)
    mov     rax, valA
    cmp     rax, valB
    jg      a_greater
    lea     rcx, sCmpRes2
    jmp     print_cmp
a_greater:
    lea     rcx, sCmpRes
print_cmp:
    call    printf

    lea     rcx, sEnd
    call    printf

    xor     eax, eax                ; код возврата 0
    add     rsp, 28h
    pop     r12
    pop     rdi
    pop     rsi
    pop     rbx
    ret
main ENDP

END
