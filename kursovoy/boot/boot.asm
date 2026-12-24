; =====================================================================
; boot.asm — загрузочный сектор (512 байт), NASM, реальный режим x86
;
; BIOS читает сектор 0 диска по адресу 0000:7C00 и передаёт управление,
; в DL — номер загрузочного диска (00h — дискета, 80h — жёсткий диск).
;
; Загрузчик:
;   1) настраивает сегменты и стек;
;   2) узнаёт геометрию диска (INT 13h, AH=08h);
;   3) читает KERNEL_SECTORS секторов ядра, начиная с LBA 1,
;      по адресу 0000:8000 (INT 13h, AH=02h, по одному сектору,
;      LBA переводится в цилиндр/головку/сектор);
;   4) прыгает на 0000:8000, передавая номер диска в DL.
;
; KERNEL_SECTORS подставляется сценарием сборки: nasm -DKERNEL_SECTORS=n
; =====================================================================
BITS 16
ORG 0x7C00

KERNEL_OFFSET   equ 0x8000          ; линейный адрес загрузки ядра
MAX_SECTORS     equ 64              ; 64 * 512 = 32 КБ: 0x8000..0xFFFF
READ_RETRIES    equ 3

%ifndef KERNEL_SECTORS
  %error "KERNEL_SECTORS не задан: nasm -DKERNEL_SECTORS=n"
%endif
%if KERNEL_SECTORS > MAX_SECTORS
  %error "Ядро больше 32 КБ и не помещается в сегмент"
%endif

start:
    jmp     0x0000:init             ; CS:IP = 0000:7Cxx (некоторые BIOS дают 07C0:0000)

init:
    cli                             ; на время смены SS:SP прерывания запрещены
    xor     ax, ax
    mov     ds, ax
    mov     es, ax
    mov     ss, ax
    mov     sp, 0x7C00              ; стек растёт вниз от загрузчика
    sti
    cld

    mov     [boot_drive], dl

    mov     si, msg_loading
    call    print

    ; ---------- геометрия диска: INT 13h AH=08h ----------
    ; CL[5:0] = секторов на дорожке, DH = номер последней головки
    ; Для дискет BIOS возвращает в ES:DI адрес своей таблицы параметров
    ; дисковода, поэтому ES сохраняется и восстанавливается: иначе ядро
    ; было бы прочитано в чужой сегмент (ES:BX), а не в 0000:8000.
    push    es
    mov     ah, 0x08
    mov     dl, [boot_drive]
    xor     di, di                  ; ES:DI = 0 (обход ошибок некоторых BIOS)
    int     0x13
    pop     es                      ; POP не меняет флаги: CF от INT 13h сохранён
    jc      read_kernel             ; не удалось — остаются значения по умолчанию
    and     cl, 0x3F
    jz      read_kernel
    mov     [sectors_per_track], cl
    inc     dh
    mov     [heads], dh

    ; ---------- чтение ядра ----------
read_kernel:
    mov     bx, KERNEL_OFFSET       ; ES:BX = 0000:8000 — буфер

read_next:
    ; LBA -> CHS
    ;   sector   = LBA % SPT + 1
    ;   head     = (LBA / SPT) % HEADS
    ;   cylinder = (LBA / SPT) / HEADS
    mov     ax, [lba]
    xor     dx, dx
    movzx   si, byte [sectors_per_track]
    div     si                      ; AX = LBA / SPT, DX = LBA % SPT
    inc     dx
    mov     cl, dl                  ; CL[5:0] = сектор
    xor     dx, dx
    movzx   si, byte [heads]
    div     si                      ; AX = цилиндр, DX = головка
    mov     dh, dl                  ; DH = головка
    mov     ch, al                  ; CH = младшие 8 бит цилиндра
    shl     ah, 6
    or      cl, ah                  ; CL[7:6] = биты 8-9 цилиндра
    mov     dl, [boot_drive]

    mov     byte [retries], READ_RETRIES
.try:
    pusha                           ; BIOS может испортить регистры
    mov     ax, 0x0201              ; AH=02h чтение, AL=1 сектор
    int     0x13
    popa                            ; POPA не меняет флаги: CF от INT 13h сохранён
    jnc     .ok
    pusha
    xor     ah, ah                  ; AH=00h — сброс контроллера и повтор
    int     0x13
    popa
    dec     byte [retries]
    jnz     .try
    jmp     disk_error

.ok:
    mov     ax, 0x0E2E              ; точка — индикатор прогресса
    push    bx
    mov     bx, 0x0007
    int     0x10
    pop     bx

    add     bx, 512
    inc     word [lba]
    dec     word [sectors_left]
    jnz     read_next

    mov     si, msg_ok
    call    print

    ; ---------- передача управления ядру ----------
    mov     dl, [boot_drive]
    jmp     0x0000:KERNEL_OFFSET

disk_error:
    mov     si, msg_disk_error
    call    print
.halt:
    cli
    hlt
    jmp     .halt

; print(SI = строка с нулём в конце) — вывод через BIOS INT 10h AH=0Eh
print:
    pusha
    mov     ah, 0x0E
    mov     bx, 0x0007
.next:
    lodsb
    test    al, al
    jz      .done
    int     0x10
    jmp     .next
.done:
    popa
    ret

; ---------- данные ----------
boot_drive          db 0
sectors_per_track   db 18           ; по умолчанию — дискета 1.44 МБ
heads               db 2
retries             db 0
lba                 dw 1            ; ядро начинается со 2-го сектора (LBA 1)
sectors_left        dw KERNEL_SECTORS

msg_loading     db "MiniOS boot: loading kernel", 0
msg_ok          db " OK", 13, 10, 0
msg_disk_error  db 13, 10, "Disk read error. System halted.", 0

; ---------- заполнение до 510 байт и сигнатура ----------
times 510 - ($ - $$) db 0
dw 0xAA55                           ; в памяти байты 55h AAh
