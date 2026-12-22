; ---------- Генерация NASM-кода ----------
section .data
cg_data db "bits 32",10,"section .data",10,0
cg_bss db "section .bss",10,0
cg_text db "section .text",10,"global _start",10,"_start:",10,"    finit",10,0
cg_exit db "    mov eax,1",10,"    xor ebx,ebx",10,"    int 0x80",10,10,0
cg_float_label db "flt_",0
cg_var db "var_",0
cg_label db "L_",0
cg_dq db ": dq ",0
cg_resq db ": resq 1",10,0
cg_push_zero db "    push dword 0",10,0
cg_push_int db "    push dword ",0
cg_push_var db "    push dword [var_",0
cg_read_float db "    fld qword [flt_",0
cg_read_var_float db "    fld qword [var_",0
cg_end_bracket db "]",10,0
cg_float_stack db "    sub esp,8",10,"    fstp qword [esp]",10,0
cg_neg_int db "    neg dword [esp]",10,0
cg_neg_float db "    fld qword [esp]",10,"    fchs",10,"    fstp qword [esp]",10,0
cg_store_int db "    mov eax,[esp]",10,"    add esp,8",10,"    mov [var_",0
cg_store_int_end db "],eax",10,0
cg_store_float db "    add esp,8",10,"    fstp qword [var_",0
cg_fild_top db "    fild dword [esp]",10,0
cg_fld_top db "    fld qword [esp]",10,0
cg_fild_left db "    fild dword [esp+8]",10,0
cg_fld_left db "    fld qword [esp+8]",10,0
cg_print_int db "    mov eax,[esp]",10,"    add esp,8",10,"    call rt_print_int",10,0
cg_print_float db "    call rt_print_float",10,"    add esp,8",10,0
cg_test db "    mov eax,[esp]",10,"    add esp,8",10,"    test eax,eax",10,"    jz L_",0
cg_jump db "    jmp L_",0
cg_label_end db ":",10,0
cg_pop_int db "    mov ecx,[esp]",10,"    mov eax,[esp+8]",10,"    add esp,16",10,0
cg_add db "    add eax,ecx",10,0
cg_sub db "    sub eax,ecx",10,0
cg_mul db "    imul eax,ecx",10,0
cg_cmp db "    cmp eax,ecx",10,0
cg_push_eax db "    push dword 0",10,"    push eax",10,0
cg_sete db "    sete al",10,0
cg_setne db "    setne al",10,0
cg_setl db "    setl al",10,0
cg_setle db "    setle al",10,0
cg_setg db "    setg al",10,0
cg_setge db "    setge al",10,0
cg_setb db "    setb al",10,0
cg_setbe db "    setbe al",10,0
cg_seta db "    seta al",10,0
cg_setae db "    setae al",10,0
cg_extend db "    movzx eax,al",10,0
cg_fcompare db "    fcomip st0,st1",10,"    fstp st0",10,"    jp rt_float_error",10,0
cg_drop db "    add esp,16",10,0
cg_fdiv_check db "    ftst",10,"    fnstsw ax",10,"    sahf",10,"    fstp st0",10,"    jp rt_float_error",10,"    jz rt_divzero",10,0
cg_fadd db "    fadd qword [esp]",10,0
cg_fsub db "    fsub qword [esp]",10,0
cg_fmul db "    fmul qword [esp]",10,0
cg_fdiv db "    fdiv qword [esp]",10,0
cg_fiadd db "    fiadd dword [esp]",10,0
cg_fisub db "    fisub dword [esp]",10,0
cg_fimul db "    fimul dword [esp]",10,0
cg_fidiv db "    fidiv dword [esp]",10,0
cg_div_check1 db "    test ecx,ecx",10,"    jz rt_divzero",10,"    cmp eax,0x80000000",10,"    jne L_",0
cg_div_check2 db "    cmp ecx,-1",10,"    je rt_overflow",10,0
cg_idiv db "    cdq",10,"    idiv ecx",10,0
cg_integer_ops dd cg_add,cg_sub,cg_mul
cg_float_ops dd cg_fadd,cg_fsub,cg_fmul,cg_fdiv
cg_mixed_ops dd cg_fiadd,cg_fisub,cg_fimul,cg_fidiv
cg_int_set dd cg_sete,cg_setne,cg_setl,cg_setle,cg_setg,cg_setge
cg_float_set dd cg_sete,cg_setne,cg_setb,cg_setbe,cg_seta,cg_setae
; Включаем текст runtime.asm внутрь самого компилятора.
runtime_text:
    incbin "runtime.asm"
    db 0

section .text
generate_code:
    mov dword [label_count],0
    lea esi,[cg_data]
    call emit
    ; Константы float: отдельный именованный qword для каждого узла.
    xor ebx,ebx
    lea edi,[ast_pool]
.constants:
    cmp ebx,[ast_count]
    jae .variables
    cmp dword [edi+N_KIND],NODE_FLOAT
    jne .next_const
    lea esi,[cg_float_label]
    call emit
    mov eax,ebx
    call print_uint
    lea esi,[cg_dq]
    call emit
    mov esi,[edi+N_VALUE]
    add esi,T_TEXT
    call emit
    lea esi,[nl]
    call emit
.next_const:
    inc ebx
    add edi,NODE_SIZE
    jmp .constants
.variables:
    lea esi,[cg_bss]
    call emit
    xor ebx,ebx
.var_loop:
    cmp ebx,[symbol_count]
    jae .text
    lea esi,[cg_var]
    call emit
    mov eax,ebx
    call print_uint
    lea esi,[cg_resq]
    call emit
    inc ebx
    jmp .var_loop
.text:
    lea esi,[cg_text]
    call emit
    mov eax,[ast_root]
    call gen_stmt
    lea esi,[cg_exit]
    call emit
    lea esi,[runtime_text]
    call emit
    ret

; EAX — адрес оператора. BLOCK хранит связанный список детей.
gen_stmt:
    test eax,eax
    jz .return
    pusha
    mov ebx,eax
    mov eax,[ebx+N_KIND]
    cmp eax,NODE_BLOCK
    je .block
    cmp eax,NODE_DECL
    je .store
    cmp eax,NODE_ASSIGN
    je .store
    cmp eax,NODE_PRINT
    je .print
    cmp eax,NODE_IF
    je .if
    cmp eax,NODE_WHILE
    je .while
    jmp .done
.block:
    mov edi,[ebx+N_LEFT]
.block_loop:
    test edi,edi
    jz .done
    mov eax,edi
    call gen_stmt
    mov edi,[edi+N_NEXT]
    jmp .block_loop
.store:
    mov edi,[ebx+N_LEFT]
    mov eax,edi
    call gen_expr
    mov ebp,[ebx+N_VALUE]
    imul edx,ebp,SYMBOL_SIZE
    cmp dword [symbols+edx+S_TYPE],TYPE_FLOAT
    je .store_float
    lea esi,[cg_store_int]
    call emit
    mov eax,ebp
    call print_uint
    lea esi,[cg_store_int_end]
    call emit
    jmp .done
.store_float:
    call load_top
    lea esi,[cg_store_float]
    call emit
    mov eax,ebp
    call print_uint
    lea esi,[cg_end_bracket]
    call emit
    jmp .done
.print:
    mov edi,[ebx+N_LEFT]
    mov eax,edi
    call gen_expr
    lea esi,[cg_print_int]
    cmp dword [edi+N_TYPE],TYPE_FLOAT
    jne .do_print
    lea esi,[cg_print_float]
.do_print:
    call emit
    jmp .done
.if:
    call new_label
    mov edi,eax                 ; ложная ветвь
    call new_label
    mov ebp,eax                 ; конец if
    mov eax,[ebx+N_LEFT]
    call gen_expr
    mov eax,edi
    call emit_cond_jump
    mov eax,[ebx+N_RIGHT]
    call gen_stmt
    mov eax,ebp
    call emit_jump
    mov eax,edi
    call emit_label
    mov eax,[ebx+N_EXTRA]
    call gen_stmt
    mov eax,ebp
    call emit_label
    jmp .done
.while:
    call new_label
    mov edi,eax                 ; начало цикла
    call new_label
    mov ebp,eax                 ; выход
    mov eax,edi
    call emit_label
    mov eax,[ebx+N_LEFT]
    call gen_expr
    mov eax,ebp
    call emit_cond_jump
    mov eax,[ebx+N_RIGHT]
    call gen_stmt
    mov eax,edi
    call emit_jump
    mov eax,ebp
    call emit_label
.done:
    popa
.return:
    ret

new_label:
    mov eax,[label_count]
    inc dword [label_count]
    ret

emit_cond_jump:
    lea esi,[cg_test]
    call emit
    call print_uint
    lea esi,[nl]
    call emit
    ret

emit_jump:
    lea esi,[cg_jump]
    call emit
    call print_uint
    lea esi,[nl]
    call emit
    ret

emit_label:
    lea esi,[cg_label]
    call emit
    call print_uint
    lea esi,[cg_label_end]
    call emit
    ret

; Каждое выражение оставляет 8 байт в СТЕКЕ ЦЕЛЕВОЙ программы.
; int: младшие 4 байта — знаковое число, старшие 4 = 0.
; float: все 8 байт — IEEE-754 double.
gen_expr:
    pusha
    mov ebx,eax
    mov eax,[ebx+N_KIND]
    cmp eax,NODE_INT
    je .int
    cmp eax,NODE_FLOAT
    je .float
    cmp eax,NODE_ID
    je .identifier
    cmp eax,NODE_NEG
    je .negate
    cmp eax,NODE_BIN
    je .binary
    jmp .done
.int:
    lea esi,[cg_push_zero]
    call emit
    lea esi,[cg_push_int]
    call emit
    mov eax,[ebx+N_VALUE]
    call print_uint
    lea esi,[nl]
    call emit
    jmp .done
.float:
    lea esi,[cg_read_float]
    call emit
    mov eax,ebx
    lea edx,[ast_pool]
    sub eax,edx
    xor edx,edx
    mov ecx,NODE_SIZE
    div ecx
    call print_uint
    lea esi,[cg_end_bracket]
    call emit
    lea esi,[cg_float_stack]
    call emit
    jmp .done
.identifier:
    cmp dword [ebx+N_TYPE],TYPE_FLOAT
    je .id_float
    lea esi,[cg_push_zero]
    call emit
    lea esi,[cg_push_var]
    call emit
    mov eax,[ebx+N_VALUE]
    call print_uint
    lea esi,[cg_end_bracket]
    call emit
    jmp .done
.id_float:
    lea esi,[cg_read_var_float]
    call emit
    mov eax,[ebx+N_VALUE]
    call print_uint
    lea esi,[cg_end_bracket]
    call emit
    lea esi,[cg_float_stack]
    call emit
    jmp .done
.negate:
    mov eax,[ebx+N_LEFT]
    call gen_expr
    lea esi,[cg_neg_int]
    cmp dword [ebx+N_TYPE],TYPE_FLOAT
    jne .neg_emit
    lea esi,[cg_neg_float]
.neg_emit:
    call emit
    jmp .done
.binary:
    call gen_binary
.done:
    popa
    ret

; EDI — узел, тип определяет команду загрузки с вершины стека.
load_top:
    lea esi,[cg_fild_top]
    cmp dword [edi+N_TYPE],TYPE_FLOAT
    jne .emit
    lea esi,[cg_fld_top]
.emit:
    call emit
    ret

load_left:
    lea esi,[cg_fild_left]
    cmp dword [edi+N_TYPE],TYPE_FLOAT
    jne .emit
    lea esi,[cg_fld_left]
.emit:
    call emit
    ret

; EBX — узел BINARY. Сначала генерируем оба поддерева.
gen_binary:
    mov eax,[ebx+N_LEFT]
    call gen_expr
    mov eax,[ebx+N_RIGHT]
    call gen_expr
    mov edi,[ebx+N_LEFT]
    cmp dword [edi+N_TYPE],TYPE_FLOAT
    je .floating
    mov edi,[ebx+N_RIGHT]
    cmp dword [edi+N_TYPE],TYPE_FLOAT
    je .floating
.integer:
    lea esi,[cg_pop_int]
    call emit
    mov eax,[ebx+N_VALUE]
    cmp eax,TOKEN_EQ
    jae .int_compare
    cmp eax,TOKEN_DIV
    je .int_div
    sub eax,TOKEN_PLUS
    mov esi,[cg_integer_ops+eax*4]
    call emit
    jmp .int_result
.int_div:
    call new_label
    lea esi,[cg_div_check1]
    call emit
    call print_uint
    lea esi,[nl]
    call emit
    lea esi,[cg_div_check2]
    call emit
    call emit_label
    lea esi,[cg_idiv]
    call emit
    jmp .int_result
.int_compare:
    lea esi,[cg_cmp]
    call emit
    sub eax,TOKEN_EQ
    mov esi,[cg_int_set+eax*4]
    call emit
    lea esi,[cg_extend]
    call emit
.int_result:
    lea esi,[cg_push_eax]
    call emit
    ret
.floating:
    mov eax,[ebx+N_VALUE]
    cmp eax,TOKEN_EQ
    jae .float_compare
    cmp eax,TOKEN_DIV
    jne .float_math
    mov edi,[ebx+N_RIGHT]
    call load_top
    lea esi,[cg_fdiv_check]
    call emit
.float_math:
    mov edi,[ebx+N_LEFT]
    call load_left
    mov eax,[ebx+N_VALUE]
    sub eax,TOKEN_PLUS
    mov edi,[ebx+N_RIGHT]
    mov esi,[cg_mixed_ops+eax*4]
    cmp dword [edi+N_TYPE],TYPE_FLOAT
    jne .float_op
    mov esi,[cg_float_ops+eax*4]
.float_op:
    call emit
    lea esi,[cg_drop]
    call emit
    lea esi,[cg_float_stack]
    call emit
    ret
.float_compare:
    ; ST0=левый, ST1=правый; после FCOMIP убирается левый операнд.
    mov edi,[ebx+N_RIGHT]
    call load_top
    mov edi,[ebx+N_LEFT]
    call load_left
    lea esi,[cg_fcompare]
    call emit
    mov eax,[ebx+N_VALUE]
    sub eax,TOKEN_EQ
    mov esi,[cg_float_set+eax*4]
    call emit
    lea esi,[cg_extend]
    call emit
    lea esi,[cg_drop]
    call emit
    jmp .int_result
