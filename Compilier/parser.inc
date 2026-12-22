; ---------- Синтаксический и семантический анализ ----------
section .data
msg_expected db "unexpected token; expected ",0
msg_stmt db "expected declaration, assignment, print, if or while",0
msg_expr db "expected number, identifier or parenthesized expression",0
msg_nodes db "too many AST nodes",0
msg_symbols db "too many declarations",0
msg_duplicate db "variable already declared in this scope",0
msg_undefined db "variable is not declared",0
msg_types db "cannot assign float to int",0
msg_condition db "condition must be int (use a comparison)",0
msg_int_range db "integer literal exceeds 2147483647",0
msg_lparen db " (",0
msg_rparen db ")",0
msg_idnum db " #",0
ty_int db "int",0
ty_float db "float",0
nn0 db "?",0
nn1 db "BLOCK",0
nn2 db "DECL",0
nn3 db "ASSIGN",0
nn4 db "PRINT",0
nn5 db "IF",0
nn6 db "WHILE",0
nn7 db "BINARY",0
nn8 db "NEGATE",0
nn9 db "INT",0
nn10 db "FLOAT",0
nn11 db "IDENTIFIER",0
node_names dd nn0,nn1,nn2,nn3,nn4,nn5,nn6,nn7,nn8,nn9,nn10,nn11

section .text
; EAX = вид узла. Возвращает адрес нулевого узла фиксированного размера.
ast_alloc:
    mov edx,[ast_count]
    cmp edx,MAX_NODES
    jae .full
    inc dword [ast_count]
    imul edx,NODE_SIZE
    lea edx,[ast_pool+edx]
    mov [edx+N_KIND],eax
    mov dword [edx+N_VALUE],0
    mov dword [edx+N_LEFT],0
    mov dword [edx+N_RIGHT],0
    mov dword [edx+N_EXTRA],0
    mov dword [edx+N_NEXT],0
    mov dword [edx+N_TYPE],0
    mov eax,edx
    ret
.full:
    lea esi,[msg_nodes]
    jmp parse_error

; Возвращает код текущего токена; EDI не меняется.
peek:
    mov edx,[cur_token]
    mov eax,[edx+T_TYPE]
    ret

; EAX = ожидаемый тип. EDI = адрес прочитанного токена.
expect:
    mov edi,[cur_token]
    cmp eax,[edi+T_TYPE]
    jne .bad
    add dword [cur_token],TOKEN_SIZE
    ret
.bad:
    mov dword [output_fd],2
    push eax
    lea esi,[msg_error]
    call emit
    lea esi,[msg_line]
    call emit
    mov eax,[edi+T_LINE]
    call print_uint
    lea esi,[msg_colon]
    call emit
    lea esi,[msg_expected]
    call emit
    pop eax
    mov esi,[token_names+eax*4]
    call emit
    lea esi,[nl]
    call emit
    mov eax,1
    mov ebx,1
    int 0x80

parse_error:
    mov eax,[cur_token]
    mov eax,[eax+T_LINE]
    jmp fatal_line

parser:
    lea eax,[tokens_array]
    mov [cur_token],eax
    mov dword [ast_count],0
    mov dword [symbol_count],0
    mov dword [scope_depth],0
    mov eax,TOKEN_EOF
    call parse_list
    ret

; EAX = завершающий токен; результат — BLOCK со списком операторов.
parse_list:
    push ebx
    push esi
    push edi
    push ebp
    mov ebp,eax
    mov eax,NODE_BLOCK
    call ast_alloc
    mov ebx,eax                 ; BLOCK
    xor esi,esi                 ; последний добавленный оператор
.loop:
    call peek
    cmp eax,ebp
    je .done
    cmp eax,TOKEN_EOF
    jne .statement
    mov eax,ebp
    call expect
.statement:
    call parse_stmt
    test esi,esi
    jnz .link
    mov [ebx+N_LEFT],eax
    jmp .advance
.link:
    mov [esi+N_NEXT],eax
.advance:
    mov esi,eax
    jmp .loop
.done:
    mov eax,ebx
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret

parse_stmt:
    call peek
    cmp eax,TOKEN_INT
    je parse_decl
    cmp eax,TOKEN_FLOAT
    je parse_decl
    cmp eax,TOKEN_IDENTIFIER
    je parse_assign
    cmp eax,TOKEN_PRINT
    je parse_print
    cmp eax,TOKEN_IF
    je parse_if
    cmp eax,TOKEN_WHILE
    je parse_while
    lea esi,[msg_stmt]
    jmp parse_error

parse_decl:
    push ebx
    push esi
    push edi
    push ebp
    mov ebx,eax                 ; TOKEN_INT/FLOAT = TYPE_INT/FLOAT
    call expect
    mov eax,TOKEN_IDENTIFIER
    call expect
    mov ebp,edi                 ; имя
    mov eax,TOKEN_ASSIGN
    call expect
    call parse_expr
    mov esi,eax
    mov eax,ebx
    call check_assignment_type
    mov eax,TOKEN_SEMICOLON
    call expect
    mov edi,ebp
    mov eax,ebx
    call declare_symbol
    mov edi,eax
    mov eax,NODE_DECL
    call ast_alloc
    mov [eax+N_VALUE],edi
    mov [eax+N_LEFT],esi
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret

parse_assign:
    push ebx
    push esi
    push edi
    mov eax,TOKEN_IDENTIFIER
    call expect
    call lookup_symbol
    mov ebx,eax
    mov eax,TOKEN_ASSIGN
    call expect
    call parse_expr
    mov esi,eax
    imul edx,ebx,SYMBOL_SIZE
    mov eax,[symbols+edx+S_TYPE]
    call check_assignment_type
    mov eax,TOKEN_SEMICOLON
    call expect
    mov eax,NODE_ASSIGN
    call ast_alloc
    mov [eax+N_VALUE],ebx
    mov [eax+N_LEFT],esi
    pop edi
    pop esi
    pop ebx
    ret

parse_print:
    push esi
    push edi
    mov eax,TOKEN_PRINT
    call expect
    call parse_expr
    mov esi,eax
    mov eax,TOKEN_SEMICOLON
    call expect
    mov eax,NODE_PRINT
    call ast_alloc
    mov [eax+N_LEFT],esi
    pop edi
    pop esi
    ret

parse_if:
    push ebx
    push esi
    push edi
    push ebp
    mov eax,TOKEN_IF
    call expect
    call parse_condition
    mov esi,eax
    call parse_block
    mov ebx,eax
    xor ebp,ebp
    call peek
    cmp eax,TOKEN_ELSE
    jne .no_else
    call expect
    call parse_block
    mov ebp,eax
.no_else:
    mov eax,NODE_IF
    call ast_alloc
    mov [eax+N_LEFT],esi
    mov [eax+N_RIGHT],ebx
    mov [eax+N_EXTRA],ebp
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret

parse_while:
    push ebx
    push esi
    push edi
    mov eax,TOKEN_WHILE
    call expect
    call parse_condition
    mov esi,eax
    call parse_block
    mov ebx,eax
    mov eax,NODE_WHILE
    call ast_alloc
    mov [eax+N_LEFT],esi
    mov [eax+N_RIGHT],ebx
    pop edi
    pop esi
    pop ebx
    ret

parse_condition:
    push esi
    push edi
    mov eax,TOKEN_LPAREN
    call expect
    call parse_expr
    mov esi,eax
    cmp dword [esi+N_TYPE],TYPE_INT
    jne .bad
    mov eax,TOKEN_RPAREN
    call expect
    mov eax,esi
    pop edi
    pop esi
    ret
.bad:
    lea esi,[msg_condition]
    jmp parse_error

parse_block:
    push ebx
    push esi
    push edi
    mov eax,TOKEN_LBRACE
    call expect
    inc dword [scope_depth]
    mov eax,TOKEN_RBRACE
    call parse_list
    mov esi,eax
    mov eax,TOKEN_RBRACE
    call expect
    ; Конец области видимости: скрываем ее переменные, но оставляем слоты.
    mov ecx,[symbol_count]
    lea edi,[symbols]
    mov edx,[scope_depth]
.hide_loop:
    test ecx,ecx
    jz .hidden
    cmp [edi+S_DEPTH],edx
    jne .next
    mov dword [edi+S_ACTIVE],0
.next:
    add edi,SYMBOL_SIZE
    dec ecx
    jmp .hide_loop
.hidden:
    dec dword [scope_depth]
    mov eax,esi
    pop edi
    pop esi
    pop ebx
    ret

; EAX = тип назначения, ESI = дерево выражения.
check_assignment_type:
    cmp eax,TYPE_INT
    jne .ok
    cmp dword [esi+N_TYPE],TYPE_FLOAT
    je .bad
.ok:
    ret
.bad:
    lea esi,[msg_types]
    jmp parse_error

; EDI = токен имени, EAX = тип. Возвращает номер нового символа.
declare_symbol:
    push ebx
    push esi
    push edi
    push ebp
    mov ebp,eax
    lea esi,[edi+T_TEXT]
    mov ebx,[scope_depth]
    xor ecx,ecx
.scan:
    cmp ecx,[symbol_count]
    jae .insert
    imul edx,ecx,SYMBOL_SIZE
    cmp dword [symbols+edx+S_ACTIVE],0
    je .next
    cmp [symbols+edx+S_DEPTH],ebx
    jne .next
    mov edi,[symbols+edx+S_NAME]
    call strcmp
    test eax,eax
    jnz .duplicate
.next:
    inc ecx
    jmp .scan
.insert:
    cmp ecx,MAX_SYMBOLS
    jae .full
    imul edx,ecx,SYMBOL_SIZE
    mov [symbols+edx+S_NAME],esi
    mov [symbols+edx+S_TYPE],ebp
    mov [symbols+edx+S_DEPTH],ebx
    mov dword [symbols+edx+S_ACTIVE],1
    inc dword [symbol_count]
    mov eax,ecx
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret
.duplicate:
    mov eax,[esi-T_TEXT+T_LINE]
    lea esi,[msg_duplicate]
    jmp fatal_line
.full:
    lea esi,[msg_symbols]
    jmp parse_error

; EDI = токен имени. Ищем с конца для поддержки затенения.
lookup_symbol:
    push esi
    push edi
    lea esi,[edi+T_TEXT]
    mov ecx,[symbol_count]
.scan:
    test ecx,ecx
    jz .missing
    dec ecx
    imul edx,ecx,SYMBOL_SIZE
    cmp dword [symbols+edx+S_ACTIVE],0
    je .scan
    mov edi,[symbols+edx+S_NAME]
    call strcmp
    test eax,eax
    jz .scan
    mov eax,ecx
    pop edi
    pop esi
    ret
.missing:
    pop edi
    mov eax,[edi+T_LINE]
    lea esi,[msg_undefined]
    jmp fatal_line

; Expr = Sum [ CompareOp Sum ].
parse_expr:
    push ebx
    push esi
    push edi
    push ebp
    call parse_sum
    mov ebx,eax
    call peek
    cmp eax,TOKEN_EQ
    jb .done
    cmp eax,TOKEN_GE
    ja .done
    mov ebp,eax
    call expect
    call parse_sum
    mov esi,eax
    mov eax,ebp
    call make_bin
    mov ebx,eax
.done:
    mov eax,ebx
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret

; Sum = Term { ("+" | "-") Term }.
parse_sum:
    push ebx
    push esi
    push edi
    push ebp
    call parse_term
    mov ebx,eax
.loop:
    call peek
    cmp eax,TOKEN_PLUS
    je .operator
    cmp eax,TOKEN_MINUS
    jne .done
.operator:
    mov ebp,eax
    call expect
    call parse_term
    mov esi,eax
    mov eax,ebp
    call make_bin
    mov ebx,eax
    jmp .loop
.done:
    mov eax,ebx
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret

; Term = Unary { ("*" | "/") Unary }.
parse_term:
    push ebx
    push esi
    push edi
    push ebp
    call parse_unary
    mov ebx,eax
.loop:
    call peek
    cmp eax,TOKEN_MUL
    je .operator
    cmp eax,TOKEN_DIV
    jne .done
.operator:
    mov ebp,eax
    call expect
    call parse_unary
    mov esi,eax
    mov eax,ebp
    call make_bin
    mov ebx,eax
    jmp .loop
.done:
    mov eax,ebx
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret

; Unary = "-" Unary | Primary.
parse_unary:
    push esi
    push edi
    call peek
    cmp eax,TOKEN_MINUS
    jne .primary
    call expect
    call parse_unary
    mov esi,eax
    mov eax,NODE_NEG
    call ast_alloc
    mov [eax+N_LEFT],esi
    mov edx,[esi+N_TYPE]
    mov [eax+N_TYPE],edx
    jmp .done
.primary:
    call parse_primary
.done:
    pop edi
    pop esi
    ret

parse_primary:
    push ebx
    push esi
    push edi
    call peek
    cmp eax,TOKEN_NUMBER_INT
    je .integer
    cmp eax,TOKEN_NUMBER_FLOAT
    je .float
    cmp eax,TOKEN_IDENTIFIER
    je .identifier
    cmp eax,TOKEN_LPAREN
    je .parentheses
    lea esi,[msg_expr]
    jmp parse_error
.integer:
    call expect
    lea esi,[edi+T_TEXT]
    xor ebx,ebx
.digits:
    movzx edx,byte [esi]
    test edx,edx
    jz .int_done
    sub edx,'0'
    imul ebx,ebx,10
    jo .range
    add ebx,edx
    jo .range
    inc esi
    jmp .digits
.int_done:
    mov eax,NODE_INT
    call ast_alloc
    mov [eax+N_VALUE],ebx
    mov dword [eax+N_TYPE],TYPE_INT
    jmp .done
.range:
    mov eax,[edi+T_LINE]
    lea esi,[msg_int_range]
    jmp fatal_line
.float:
    call expect
    mov eax,NODE_FLOAT
    call ast_alloc
    mov [eax+N_VALUE],edi       ; токен хранит десятичный текст
    mov dword [eax+N_TYPE],TYPE_FLOAT
    jmp .done
.identifier:
    call expect
    call lookup_symbol
    mov ebx,eax
    mov eax,NODE_ID
    call ast_alloc
    mov [eax+N_VALUE],ebx
    imul edx,ebx,SYMBOL_SIZE
    mov edx,[symbols+edx+S_TYPE]
    mov [eax+N_TYPE],edx
    jmp .done
.parentheses:
    call expect
    call parse_expr
    mov esi,eax
    mov eax,TOKEN_RPAREN
    call expect
    mov eax,esi
.done:
    pop edi
    pop esi
    pop ebx
    ret

; EAX=оператор, EBX=левый узел, ESI=правый. Возвращает BINARY.
make_bin:
    push edi
    mov edi,eax
    mov eax,NODE_BIN
    call ast_alloc
    mov [eax+N_VALUE],edi
    mov [eax+N_LEFT],ebx
    mov [eax+N_RIGHT],esi
    mov edx,TYPE_INT
    cmp edi,TOKEN_EQ
    jae .type
    cmp dword [ebx+N_TYPE],TYPE_FLOAT
    je .float
    cmp dword [esi+N_TYPE],TYPE_FLOAT
    jne .type
.float:
    mov edx,TYPE_FLOAT
.type:
    mov [eax+N_TYPE],edx
    pop edi
    ret

; ---------- Печать AST ----------
; EAX = узел (0 значит пусто), ECX = уровень вложенности.
dump_ast:
    test eax,eax
    jz .return
    pusha
    mov ebx,eax
    mov ebp,ecx
    mov edx,ecx
.indent:
    test edx,edx
    jz .name
    lea esi,[indent]
    call emit
    dec edx
    jmp .indent
.name:
    mov eax,[ebx+N_KIND]
    mov esi,[node_names+eax*4]
    call emit
    cmp eax,NODE_INT
    je .int
    cmp eax,NODE_FLOAT
    je .float
    cmp eax,NODE_DECL
    je .symbol
    cmp eax,NODE_ASSIGN
    je .symbol
    cmp eax,NODE_ID
    je .symbol
    cmp eax,NODE_BIN
    je .operator
    jmp .type
.int:
    lea esi,[space]
    call emit
    mov eax,[ebx+N_VALUE]
    call print_uint
    jmp .type
.float:
    lea esi,[space]
    call emit
    mov esi,[ebx+N_VALUE]
    add esi,T_TEXT
    call emit
    jmp .type
.symbol:
    lea esi,[space]
    call emit
    mov eax,[ebx+N_VALUE]
    imul edx,eax,SYMBOL_SIZE
    mov esi,[symbols+edx+S_NAME]
    call emit
    lea esi,[msg_idnum]
    call emit
    call print_uint
    cmp dword [ebx+N_KIND],NODE_DECL
    jne .type
    mov eax,[symbols+edx+S_TYPE]
    jmp .print_type
.operator:
    lea esi,[space]
    call emit
    mov eax,[ebx+N_VALUE]
    mov esi,[token_names+eax*4]
    call emit
.type:
    mov eax,[ebx+N_TYPE]
    test eax,eax
    jz .children
.print_type:
    lea esi,[msg_lparen]
    call emit
    lea esi,[ty_int]
    cmp eax,TYPE_FLOAT
    jne .emit_type
    lea esi,[ty_float]
.emit_type:
    call emit
    lea esi,[msg_rparen]
    call emit
.children:
    lea esi,[nl]
    call emit
    lea ecx,[ebp+1]
    cmp dword [ebx+N_KIND],NODE_BLOCK
    je .block
    mov eax,[ebx+N_LEFT]
    call dump_ast
    mov eax,[ebx+N_RIGHT]
    call dump_ast
    mov eax,[ebx+N_EXTRA]
    call dump_ast
    jmp .end
.block:
    mov edi,[ebx+N_LEFT]
.block_loop:
    test edi,edi
    jz .end
    mov eax,edi
    call dump_ast
    mov edi,[edi+N_NEXT]
    jmp .block_loop
.end:
    popa
.return:
    ret
