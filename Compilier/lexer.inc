; ---------- Лексический анализ ----------
section .data
kw_int db "int",0
kw_float db "float",0
kw_print db "print",0
kw_if db "if",0
kw_else db "else",0
kw_while db "while",0
keywords dd kw_int,TOKEN_INT,kw_float,TOKEN_FLOAT,kw_print,TOKEN_PRINT
         dd kw_if,TOKEN_IF,kw_else,TOKEN_ELSE,kw_while,TOKEN_WHILE,0,0
; Названия токенов для демонстрационного дампа.
tn0 db "EOF",0
tn1 db "INT",0
tn2 db "FLOAT",0
tn3 db "PRINT",0
tn4 db "IDENTIFIER",0
tn5 db "NUMBER_INT",0
tn6 db "NUMBER_FLOAT",0
tn7 db "PLUS",0
tn8 db "MINUS",0
tn9 db "MUL",0
tn10 db "DIV",0
tn11 db "ASSIGN",0
tn12 db "SEMICOLON",0
tn13 db "LPAREN",0
tn14 db "RPAREN",0
tn15 db "LBRACE",0
tn16 db "RBRACE",0
tn17 db "IF",0
tn18 db "ELSE",0
tn19 db "WHILE",0
tn20 db "EQ",0
tn21 db "NE",0
tn22 db "LT",0
tn23 db "LE",0
tn24 db "GT",0
tn25 db "GE",0
token_names dd tn0,tn1,tn2,tn3,tn4,tn5,tn6,tn7,tn8,tn9,tn10,tn11,tn12
            dd tn13,tn14,tn15,tn16,tn17,tn18,tn19,tn20,tn21,tn22,tn23,tn24,tn25
msg_lex_char db "unknown character",0
msg_lex_length db "token longer than 31 characters",0
msg_lex_fraction db "expected digit after decimal point",0
msg_lex_count db "too many tokens",0
msg_lex_suffix db "invalid numeric literal",0
msg_token_line db "line ",0
msg_token_sep db " : ",0

section .text
; ESI указывает на исходник. LODSB загружает AL и увеличивает ESI.
lexer_main:
    mov dword [tokens_count],0
    mov dword [line_number],1
.loop:
    lodsb
    test al,al
    jz .eof
    cmp al,10
    je .newline
    cmp al,' '
    je .loop
    cmp al,9
    je .loop
    cmp al,13
    je .loop
    cmp al,'0'
    jb .try_id
    cmp al,'9'
    jbe .number
.try_id:
    call is_letter
    test edx,edx
    jnz .identifier
    cmp al,'+'
    je .plus
    cmp al,'-'
    je .minus
    cmp al,'*'
    je .mul
    cmp al,'/'
    je .slash
    cmp al,';'
    je .semicolon
    cmp al,'('
    je .lparen
    cmp al,')'
    je .rparen
    cmp al,'{'
    je .lbrace
    cmp al,'}'
    je .rbrace
    cmp al,'='
    je .assign
    cmp al,'!'
    je .not_equal
    cmp al,'<'
    je .less
    cmp al,'>'
    je .greater
    jmp lex_bad_char
.newline:
    inc dword [line_number]
    jmp .loop
.number:
    call lex_number
    jmp .loop
.identifier:
    call lex_identifier
    jmp .loop
.plus:
    mov ebx,TOKEN_PLUS
    jmp .one
.minus:
    mov ebx,TOKEN_MINUS
    jmp .one
.mul:
    mov ebx,TOKEN_MUL
    jmp .one
.slash:
    cmp byte [esi],'/'
    je .comment
    mov ebx,TOKEN_DIV
    jmp .one
.comment:
    inc esi
.skip:
    cmp byte [esi],0
    je .loop
    cmp byte [esi],10
    je .loop
    inc esi
    jmp .skip
.semicolon:
    mov ebx,TOKEN_SEMICOLON
    jmp .one
.lparen:
    mov ebx,TOKEN_LPAREN
    jmp .one
.rparen:
    mov ebx,TOKEN_RPAREN
    jmp .one
.lbrace:
    mov ebx,TOKEN_LBRACE
    jmp .one
.rbrace:
    mov ebx,TOKEN_RBRACE
    jmp .one
.assign:
    mov ebx,TOKEN_ASSIGN
    cmp byte [esi],'='
    jne .one
    mov ebx,TOKEN_EQ
    jmp .two
.not_equal:
    cmp byte [esi],'='
    jne lex_bad_char
    mov ebx,TOKEN_NE
    jmp .two
.less:
    mov ebx,TOKEN_LT
    cmp byte [esi],'='
    jne .one
    mov ebx,TOKEN_LE
    jmp .two
.greater:
    mov ebx,TOKEN_GT
    cmp byte [esi],'='
    jne .one
    mov ebx,TOKEN_GE
.two:
    mov [temp_buffer+T_TYPE],ebx
    mov [temp_buffer+T_TEXT],al
    mov byte [temp_buffer+T_TEXT+1],'='
    mov byte [temp_buffer+T_TEXT+2],0
    inc esi
    call add_token
    jmp .loop
.one:
    mov [temp_buffer+T_TYPE],ebx
    mov [temp_buffer+T_TEXT],al
    mov byte [temp_buffer+T_TEXT+1],0
    call add_token
    jmp .loop
.eof:
    mov dword [temp_buffer+T_TYPE],TOKEN_EOF
    mov byte [temp_buffer+T_TEXT],0
    call add_token
    ret

; AL = символ, EDX=1 если буква или '_', иначе EDX=0.
is_letter:
    xor edx,edx
    cmp al,'_'
    je .yes
    cmp al,'A'
    jb .end
    cmp al,'Z'
    jbe .yes
    cmp al,'a'
    jb .end
    cmp al,'z'
    ja .end
.yes:
    inc edx
.end:
    ret

; AL уже содержит первую цифру, ESI указывает на следующий символ.
lex_number:
    dec esi
    xor ecx,ecx
    mov dword [temp_buffer+T_TYPE],TOKEN_NUMBER_INT
.digits:
    mov al,[esi]
    cmp al,'0'
    jb .next
    cmp al,'9'
    ja .next
    call append_char
    jmp .digits
.next:
    cmp al,'.'
    jne .finish
    mov dword [temp_buffer+T_TYPE],TOKEN_NUMBER_FLOAT
    call append_char
    mov al,[esi]
    cmp al,'0'
    jb .bad_fraction
    cmp al,'9'
    ja .bad_fraction
.fraction:
    call append_char
    mov al,[esi]
    cmp al,'0'
    jb .finish
    cmp al,'9'
    jbe .fraction
.finish:
    call is_letter
    test edx,edx
    jnz .bad_suffix
    mov byte [temp_buffer+T_TEXT+ecx],0
    call add_token
    ret
.bad_fraction:
    lea esi,[msg_lex_fraction]
    jmp lex_error
.bad_suffix:
    lea esi,[msg_lex_suffix]
    jmp lex_error

lex_identifier:
    dec esi
    xor ecx,ecx
    mov dword [temp_buffer+T_TYPE],TOKEN_IDENTIFIER
.loop:
    mov al,[esi]
    call is_letter
    test edx,edx
    jnz .append
    cmp al,'0'
    jb .finish
    cmp al,'9'
    ja .finish
.append:
    call append_char
    jmp .loop
.finish:
    mov byte [temp_buffer+T_TEXT+ecx],0
    ; Сохраняем позицию в исходнике, пока сравниваем с ключевыми словами.
    push esi
    lea esi,[temp_buffer+T_TEXT]
    lea ebx,[keywords]
.keyword:
    mov edi,[ebx]
    test edi,edi
    jz .done
    call strcmp
    test eax,eax
    jnz .found
    add ebx,8
    jmp .keyword
.found:
    mov eax,[ebx+4]
    mov [temp_buffer+T_TYPE],eax
.done:
    pop esi
    call add_token
    ret

append_char:
    cmp ecx,MAX_TOKEN_LEN
    jae .too_long
    mov [temp_buffer+T_TEXT+ecx],al
    inc ecx
    inc esi
    ret
.too_long:
    lea esi,[msg_lex_length]
    jmp lex_error

add_token:
    pusha
    mov eax,[tokens_count]
    cmp eax,MAX_TOKENS
    jae .too_many
    imul eax,TOKEN_SIZE
    lea edi,[tokens_array+eax]
    mov eax,[line_number]
    mov [temp_buffer+T_LINE],eax
    lea esi,[temp_buffer]
    mov ecx,TOKEN_SIZE
    rep movsb
    inc dword [tokens_count]
    popa
    ret
.too_many:
    lea esi,[msg_lex_count]
    jmp lex_error

lex_bad_char:
    lea esi,[msg_lex_char]
lex_error:
    mov eax,[line_number]
    jmp fatal_line

dump_tokens:
    lea edi,[tokens_array]
    mov ecx,[tokens_count]
.loop:
    lea esi,[msg_token_line]
    call emit
    mov eax,[edi+T_LINE]
    call print_uint
    lea esi,[msg_token_sep]
    call emit
    mov eax,[edi+T_TYPE]
    mov esi,[token_names+eax*4]
    call emit
    lea esi,[space]
    call emit
    lea esi,[edi+T_TEXT]
    call emit
    lea esi,[nl]
    call emit
    add edi,TOKEN_SIZE
    dec ecx
    jnz .loop
    ret
