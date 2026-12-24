option casemap:none

extrn printf:proc
extrn SetConsoleOutputCP:proc
extrn GetProcessHeap:proc
extrn HeapAlloc:proc
extrn HeapAlloc:proc
extrn HeapFree:proc

N_KEY           equ 0
N_LEFT          equ 8
N_RIGHT         equ 16
NODE_SIZE       equ 24
HEAP_ZERO_MEMORY equ 8

; Коды результата удаления
DEL_NOT_FOUND   equ 0
DEL_LEAF        equ 1
DEL_ONE_CHILD   equ 2
DEL_TWO_CHILD   equ 3

.data
hHeap       dq 0
root        dq 0                    ; указатель на корень дерева

; ----------------------------- наборы данных -------------------------
ds1         dq 50, 30, 70, 20, 40, 60, 80, 35, 45, 65
DS1_LEN     equ ($ - ds1) / 8
ds2         dq 1, 2, 3, 4, 5, 6, 7, 8
DS2_LEN     equ ($ - ds2) / 8
ds3         dq -15, 8, -3, 0, 22, -40, 8, -3, 17, -100, 0
DS3_LEN     equ ($ - ds3) / 8

; ----------------------------- строки --------------------------------
sTitle      db "===== Лабораторная работа №2: двоичное дерево поиска =====", 10, 0
sSet0       db 10, "########## Набор 0: пустое дерево (граничные случаи) ##########", 10, 0
sSet1       db 10, "########## Набор 1: сбалансированное дерево ##########", 10, 0
sSet2       db 10, "########## Набор 2: возрастающая последовательность (вырожденное дерево) ##########", 10, 0
sSet3       db 10, "########## Набор 3: отрицательные числа и повторы ##########", 10, 0
sLoad       db "Загрузка набора из %lld ключей:", 10, 0

sInsOk      db "  insert %lld -> добавлен", 10, 0
sInsDup     db "  insert %lld -> уже есть в дереве, повтор не добавлен", 10, 0
sInsNoMem   db "  insert %lld -> ОШИБКА: нет памяти", 10, 0
sFound      db "  search %lld -> найден (узел по адресу 0x%llX)", 10, 0
sNotFound   db "  search %lld -> не найден", 10, 0
sDel0       db "  delete %lld -> ключа нет в дереве, ничего не удалено", 10, 0
sDel1       db "  delete %lld -> удалён лист (0 потомков)", 10, 0
sDel2       db "  delete %lld -> удалён узел с 1 потомком (потомок поднят на его место)", 10, 0
sDel3       db "  delete %lld -> удалён узел с 2 потомками (заменён минимальным ключом правого поддерева)", 10, 0
delMsgs     dq sDel0, sDel1, sDel2, sDel3

sTreeHdr    db "  --- %s ---", 10, 0
sEmpty      db "  (дерево пустое)", 10, 0
sInorder    db "  Обход in-order (отсортировано): ", 0
sPreorder   db "  Обход pre-order (корень-лево-право): ", 0
sKey        db "%lld ", 0
sNL         db 10, 0
sStruct     db "  Структура (корень слева, правое поддерево сверху):", 10, 0
sTreeLine   db "      %*s%lld", 10, 0
sBlank      db 0
sStats      db "  Узлов: %lld, высота: %lld", 10, 0
sFreed      db "  Дерево освобождено (все узлы возвращены в кучу).", 10, 0
sEnd        db 10, "Программа завершена.", 10, 0

tInitial    db "дерево после загрузки", 0
tAfterDel   db "дерево после удалений", 0
tAfterOne   db "дерево после вставки 1", 0
tAfterAll   db "дерево после удаления 1", 0

.code

create_node PROC
    push    rbx
    sub     rsp, 20h
    mov     rbx, rcx
    mov     rcx, hHeap
    mov     edx, HEAP_ZERO_MEMORY
    mov     r8d, NODE_SIZE
    call    HeapAlloc
    test    rax, rax
    jz      cn_done
    mov     [rax + N_KEY], rbx
cn_done:
    add     rsp, 20h
    pop     rbx
    ret
create_node ENDP

bst_insert PROC
    push    rbx
    push    rsi
    sub     rsp, 28h
    mov     rbx, rcx
    mov     rsi, rdx
ins_loop:
    mov     rax, [rbx]
    test    rax, rax
    jz      ins_create
    cmp     rsi, [rax + N_KEY]
    je      ins_dup
    jl      ins_go_left
    lea     rbx, [rax + N_RIGHT]
    jmp     ins_loop
ins_go_left:
    lea     rbx, [rax + N_LEFT]
    jmp     ins_loop
ins_create:
    mov     rcx, rsi
    call    create_node
    test    rax, rax
    jz      ins_nomem
    mov     [rbx], rax
    mov     eax, 1
    jmp     ins_done
ins_dup:
    xor     eax, eax
    jmp     ins_done
ins_nomem:
    mov     rax, -1
ins_done:
    add     rsp, 28h
    pop     rsi
    pop     rbx
    ret
bst_insert ENDP

bst_search PROC
    mov     rax, rcx
srch_loop:
    test    rax, rax
    jz      srch_done
    cmp     rdx, [rax + N_KEY]
    je      srch_done
    jl      srch_left
    mov     rax, [rax + N_RIGHT]
    jmp     srch_loop
srch_left:
    mov     rax, [rax + N_LEFT]
    jmp     srch_loop
srch_done:
    ret
bst_search ENDP

bst_delete PROC
    push    rbx
    push    rsi
    push    rdi
    sub     rsp, 20h
    mov     rbx, rcx
    mov     rsi, rdx
del_find:
    mov     rax, [rbx]
    test    rax, rax
    jz      del_not_found
    cmp     rsi, [rax + N_KEY]
    je      del_found
    jl      del_go_left
    lea     rbx, [rax + N_RIGHT]
    jmp     del_find
del_go_left:
    lea     rbx, [rax + N_LEFT]
    jmp     del_find

del_found:
    mov     rdi, rax
    cmp     qword ptr [rdi + N_LEFT], 0
    je      del_no_left
    cmp     qword ptr [rdi + N_RIGHT], 0
    je      del_only_left

    ; ---- два потомка
    mov     esi, DEL_TWO_CHILD
    lea     rbx, [rdi + N_RIGHT]
del_min:
    mov     rax, [rbx]
    cmp     qword ptr [rax + N_LEFT], 0
    je      del_min_found
    lea     rbx, [rax + N_LEFT]
    jmp     del_min
del_min_found:
    mov     rcx, [rax + N_KEY]
    mov     [rdi + N_KEY], rcx
    mov     rdi, rax
    mov     rcx, [rdi + N_RIGHT]
    mov     [rbx], rcx
    jmp     del_free

del_no_left:
    mov     rcx, [rdi + N_RIGHT]
    mov     [rbx], rcx
    mov     esi, DEL_LEAF
    test    rcx, rcx
    jz      del_free
    mov     esi, DEL_ONE_CHILD
    jmp     del_free

del_only_left:
    mov     rcx, [rdi + N_LEFT]
    mov     [rbx], rcx
    mov     esi, DEL_ONE_CHILD

del_free:
    mov     rcx, hHeap
    xor     edx, edx
    mov     r8, rdi
    call    HeapFree
    mov     rax, rsi
    jmp     del_done
del_not_found:
    mov     eax, DEL_NOT_FOUND
del_done:
    add     rsp, 20h
    pop     rdi
    pop     rsi
    pop     rbx
    ret
bst_delete ENDP

bst_inorder PROC
    push    rbx
    sub     rsp, 20h
    mov     rbx, rcx
    test    rbx, rbx
    jz      io_done
    mov     rcx, [rbx + N_LEFT]
    call    bst_inorder
    lea     rcx, sKey
    mov     rdx, [rbx + N_KEY]
    call    printf
    mov     rcx, [rbx + N_RIGHT]
    call    bst_inorder
io_done:
    add     rsp, 20h
    pop     rbx
    ret
bst_inorder ENDP

bst_preorder PROC
    push    rbx
    sub     rsp, 20h
    mov     rbx, rcx
    test    rbx, rbx
    jz      po_done
    lea     rcx, sKey
    mov     rdx, [rbx + N_KEY]
    call    printf
    mov     rcx, [rbx + N_LEFT]
    call    bst_preorder
    mov     rcx, [rbx + N_RIGHT]
    call    bst_preorder
po_done:
    add     rsp, 20h
    pop     rbx
    ret
bst_preorder ENDP

bst_print PROC
    push    rbx
    push    rsi
    sub     rsp, 28h
    mov     rbx, rcx
    mov     rsi, rdx
    test    rbx, rbx
    jz      pr_done
    mov     rcx, [rbx + N_RIGHT]
    lea     rdx, [rsi + 1]
    call    bst_print
    lea     rcx, sTreeLine
    lea     rdx, [rsi + rsi*2]
    add     rdx, rdx
    lea     r8, sBlank
    mov     r9, [rbx + N_KEY]
    call    printf
    mov     rcx, [rbx + N_LEFT]
    lea     rdx, [rsi + 1]
    call    bst_print
pr_done:
    add     rsp, 28h
    pop     rsi
    pop     rbx
    ret
bst_print ENDP

bst_count PROC
    push    rbx
    push    rsi
    sub     rsp, 28h
    xor     eax, eax
    test    rcx, rcx
    jz      cnt_done
    mov     rbx, rcx
    mov     rcx, [rbx + N_LEFT]
    call    bst_count
    mov     rsi, rax
    mov     rcx, [rbx + N_RIGHT]
    call    bst_count
    lea     rax, [rax + rsi + 1]
cnt_done:
    add     rsp, 28h
    pop     rsi
    pop     rbx
    ret
bst_count ENDP

bst_height PROC
    push    rbx
    push    rsi
    sub     rsp, 28h
    xor     eax, eax
    test    rcx, rcx
    jz      h_done
    mov     rbx, rcx
    mov     rcx, [rbx + N_LEFT]
    call    bst_height
    mov     rsi, rax
    mov     rcx, [rbx + N_RIGHT]
    call    bst_height
    cmp     rax, rsi
    cmovl   rax, rsi
    inc     rax
h_done:
    add     rsp, 28h
    pop     rsi
    pop     rbx
    ret
bst_height ENDP

bst_free PROC
    push    rbx
    sub     rsp, 20h
    mov     rbx, rcx
    test    rbx, rbx
    jz      fr_done
    mov     rcx, [rbx + N_LEFT]
    call    bst_free
    mov     rcx, [rbx + N_RIGHT]
    call    bst_free
    mov     rcx, hHeap
    xor     edx, edx
    mov     r8, rbx
    call    HeapFree
fr_done:
    add     rsp, 20h
    pop     rbx
    ret
bst_free ENDP

do_insert PROC
    push    rbx
    sub     rsp, 20h
    mov     rbx, rcx
    lea     rcx, root
    mov     rdx, rbx
    call    bst_insert
    lea     rcx, sInsOk
    cmp     rax, 1
    je      di_print
    lea     rcx, sInsDup
    test    rax, rax
    jz      di_print
    lea     rcx, sInsNoMem
di_print:
    mov     rdx, rbx
    call    printf
    add     rsp, 20h
    pop     rbx
    ret
do_insert ENDP

do_search PROC
    push    rbx
    sub     rsp, 20h
    mov     rbx, rcx
    mov     rcx, root
    mov     rdx, rbx
    call    bst_search
    lea     rcx, sNotFound
    test    rax, rax
    jz      ds_print
    lea     rcx, sFound
ds_print:
    mov     rdx, rbx
    mov     r8, rax
    call    printf
    add     rsp, 20h
    pop     rbx
    ret
do_search ENDP

do_delete PROC
    push    rbx
    sub     rsp, 20h
    mov     rbx, rcx
    lea     rcx, root
    mov     rdx, rbx
    call    bst_delete
    lea     rcx, delMsgs
    mov     rcx, [rcx + rax*8]
    mov     rdx, rbx
    call    printf
    add     rsp, 20h
    pop     rbx
    ret
do_delete ENDP

show_tree PROC
    push    rbx
    sub     rsp, 20h
    mov     rdx, rcx
    lea     rcx, sTreeHdr
    call    printf
    cmp     root, 0
    jne     st_nonempty
    lea     rcx, sEmpty
    call    printf
    jmp     st_done
st_nonempty:
    lea     rcx, sInorder
    call    printf
    mov     rcx, root
    call    bst_inorder
    lea     rcx, sNL
    call    printf

    lea     rcx, sPreorder
    call    printf
    mov     rcx, root
    call    bst_preorder
    lea     rcx, sNL
    call    printf

    lea     rcx, sStruct
    call    printf
    mov     rcx, root
    xor     edx, edx
    call    bst_print
st_done:
    mov     rcx, root
    call    bst_count
    mov     rbx, rax
    mov     rcx, root
    call    bst_height
    lea     rcx, sStats
    mov     rdx, rbx
    mov     r8, rax
    call    printf
    add     rsp, 20h
    pop     rbx
    ret
show_tree ENDP

load_dataset PROC
    push    rbx
    push    rsi
    push    rdi
    sub     rsp, 20h
    mov     rdi, rcx
    mov     rsi, rdx
    lea     rcx, sLoad
    call    printf
    xor     ebx, ebx
ld_loop:
    cmp     rbx, rsi
    jge     ld_done
    mov     rcx, [rdi + rbx*8]
    call    do_insert
    inc     rbx
    jmp     ld_loop
ld_done:
    add     rsp, 20h
    pop     rdi
    pop     rsi
    pop     rbx
    ret
load_dataset ENDP

free_tree PROC
    sub     rsp, 28h
    mov     rcx, root
    call    bst_free
    mov     root, 0
    lea     rcx, sFreed
    call    printf
    add     rsp, 28h
    ret
free_tree ENDP

main PROC
    sub     rsp, 28h
    mov     ecx, 65001
    call    SetConsoleOutputCP
    call    GetProcessHeap
    mov     hHeap, rax

    lea     rcx, sTitle
    call    printf

    lea     rcx, sSet0
    call    printf
    lea     rcx, tInitial
    call    show_tree
    mov     rcx, 5
    call    do_search
    mov     rcx, 5
    call    do_delete
    mov     rcx, 1
    call    do_insert
    lea     rcx, tAfterOne
    call    show_tree
    mov     rcx, 1
    call    do_delete
    lea     rcx, tAfterAll
    call    show_tree

    lea     rcx, sSet1
    call    printf
    lea     rcx, ds1
    mov     rdx, DS1_LEN
    call    load_dataset
    lea     rcx, tInitial
    call    show_tree
    mov     rcx, 30
    call    do_insert
    mov     rcx, 45
    call    do_search
    mov     rcx, 99
    call    do_search
    mov     rcx, 30
    call    do_delete
    mov     rcx, 20
    call    do_delete
    mov     rcx, 60
    call    do_delete
    mov     rcx, 50
    call    do_delete
    mov     rcx, 999
    call    do_delete
    mov     rcx, 50
    call    do_search
    lea     rcx, tAfterDel
    call    show_tree
    call    free_tree

    lea     rcx, sSet2
    call    printf
    lea     rcx, ds2
    mov     rdx, DS2_LEN
    call    load_dataset
    lea     rcx, tInitial
    call    show_tree
    mov     rcx, 8
    call    do_search
    mov     rcx, 1
    call    do_delete
    mov     rcx, 8
    call    do_delete
    mov     rcx, 4
    call    do_delete
    lea     rcx, tAfterDel
    call    show_tree
    call    free_tree

    lea     rcx, sSet3
    call    printf
    lea     rcx, ds3
    mov     rdx, DS3_LEN
    call    load_dataset
    lea     rcx, tInitial
    call    show_tree
    mov     rcx, -40
    call    do_search
    mov     rcx, -41
    call    do_search
    mov     rcx, -15
    call    do_delete
    mov     rcx, -100
    call    do_delete
    mov     rcx, 22
    call    do_delete
    mov     rcx, -15
    call    do_delete
    lea     rcx, tAfterDel
    call    show_tree
    call    free_tree

    lea     rcx, sEnd
    call    printf
    xor     eax, eax
    add     rsp, 28h
    ret
main ENDP

END
