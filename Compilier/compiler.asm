; MiniLang: учебный компилятор, целиком на NASM x86 (32 бита), Linux.
bits 32

; Номера исходных токенов сохранены из первого лексера.
%define TOKEN_EOF           0
%define TOKEN_INT           1
%define TOKEN_FLOAT         2
%define TOKEN_PRINT         3
%define TOKEN_IDENTIFIER    4
%define TOKEN_NUMBER_INT    5
%define TOKEN_NUMBER_FLOAT  6
%define TOKEN_PLUS          7
%define TOKEN_MINUS         8
%define TOKEN_MUL           9
%define TOKEN_DIV          10
%define TOKEN_ASSIGN       11
%define TOKEN_SEMICOLON    12
%define TOKEN_LPAREN       13
%define TOKEN_RPAREN       14
%define TOKEN_LBRACE       15
%define TOKEN_RBRACE       16
%define TOKEN_IF           17
%define TOKEN_ELSE         18
%define TOKEN_WHILE        19
%define TOKEN_EQ           20
%define TOKEN_NE           21
%define TOKEN_LT           22
%define TOKEN_LE           23
%define TOKEN_GT           24
%define TOKEN_GE           25

%define MAX_TOKEN_LEN     31
%define TOKEN_SIZE        40
%define T_TYPE             0
%define T_TEXT             4
%define T_LINE            36
%define MAX_TOKENS      4096
%define MAX_SOURCE     16384

; Узел AST: тип, значение, дети, следующий оператор и тип выражения.
%define NODE_BLOCK         1
%define NODE_DECL          2
%define NODE_ASSIGN        3
%define NODE_PRINT         4
%define NODE_IF            5
%define NODE_WHILE         6
%define NODE_BIN           7
%define NODE_NEG           8
%define NODE_INT           9
%define NODE_FLOAT        10
%define NODE_ID           11
%define N_KIND             0
%define N_VALUE            4
%define N_LEFT             8
%define N_RIGHT           12
%define N_EXTRA           16
%define N_NEXT            20
%define N_TYPE            24
%define NODE_SIZE         28
%define MAX_NODES       2048

%define TYPE_INT            1
%define TYPE_FLOAT          2

; Символ: адрес имени, тип, глубина области видимости, признак активности.
%define S_NAME              0
%define S_TYPE              4
%define S_DEPTH             8
%define S_ACTIVE           12
%define SYMBOL_SIZE        16
%define MAX_SYMBOLS       256

section .data
default_input db "test.myl",0
default_output db "output.asm",0
msg_usage db "Usage: ./compiler [source.myl [output.asm]]",10,0
msg_source db "=== SOURCE ===",10,0
msg_tokens db "=== TOKENS ===",10,0
msg_ast db "=== AST ===",10,0
msg_ok db "Generated: ",0
msg_error db "Error",0
msg_line db " at line ",0
msg_colon db ": ",0
msg_open db "cannot open source file",0
msg_read db "cannot read source file",0
msg_size db "source exceeds 16384 bytes",0
msg_nul db "NUL byte in source",0
msg_create db "cannot create output file",0
msg_write db "cannot write output",0
msg_same db "input and output must be different files",0
msg_stat db "cannot inspect file",0
nl db 10,0
space db " ",0
indent db "  ",0

section .bss
source_buffer resb MAX_SOURCE+2
source_size resd 1
input_fd resd 1
input_path resd 1
output_path resd 1
output_fd resd 1
number_buffer resb 16
input_stat resb 96
output_stat resb 96

tokens_array resb TOKEN_SIZE*MAX_TOKENS
tokens_count resd 1
temp_buffer resb TOKEN_SIZE
line_number resd 1
cur_token resd 1

ast_pool resb NODE_SIZE*MAX_NODES
ast_count resd 1
ast_root resd 1

symbols resb SYMBOL_SIZE*MAX_SYMBOLS
symbol_count resd 1
scope_depth resd 1
label_count resd 1

section .text
global _start
_start:
    cld
    mov dword [output_fd],1
    lea eax,[default_input]
    mov [input_path],eax
    lea eax,[default_output]
    mov [output_path],eax
    mov eax,[esp]
    cmp eax,3
    ja .usage
    cmp eax,2
    jb .paths_ready
    mov eax,[esp+8]
    mov [input_path],eax
    cmp dword [esp],3
    jb .paths_ready
    mov eax,[esp+12]
    mov [output_path],eax
.paths_ready:
    mov esi,[input_path]
    mov edi,[output_path]
    call strcmp
    test eax,eax
    jnz .same
    call read_source
    lea esi,[msg_source]
    call emit
    lea esi,[source_buffer]
    call emit
    lea esi,[nl]
    call emit

    lea esi,[source_buffer]
    call lexer_main
    lea esi,[msg_tokens]
    call emit
    call dump_tokens

    call parser
    mov [ast_root],eax
    lea esi,[msg_ast]
    call emit
    mov eax,[ast_root]
    xor ecx,ecx
    call dump_ast

    ; Открываем целевой файл только после успешного синтаксического анализа.
    mov eax,5
    mov ebx,[output_path]
    mov ecx,65                  ; O_WRONLY | O_CREAT (пока без O_TRUNC)
    mov edx,420                 ; 0644
    int 0x80
    test eax,eax
    js .create_error
    mov [output_fd],eax
    ; Сравнение устройства и inode через fstat64 защищает исходник
    ; даже при альтернативном пути, символической или жесткой ссылке.
    mov ebx,eax
    lea ecx,[output_stat]
    mov eax,197
    int 0x80
    test eax,eax
    js .stat_error
    mov eax,[input_stat]
    cmp eax,[output_stat]
    jne .truncate
    mov eax,[input_stat+4]
    cmp eax,[output_stat+4]
    jne .truncate
    mov eax,[input_stat+88]
    cmp eax,[output_stat+88]
    jne .truncate
    mov eax,[input_stat+92]
    cmp eax,[output_stat+92]
    je .same
.truncate:
    mov eax,93                  ; ftruncate(fd,0)
    mov ebx,[output_fd]
    xor ecx,ecx
    int 0x80
    test eax,eax
    js .write_error
    call generate_code
    mov eax,6
    mov ebx,[output_fd]
    int 0x80
    test eax,eax
    js .write_error
    mov dword [output_fd],1
    lea esi,[msg_ok]
    call emit
    mov esi,[output_path]
    call emit
    lea esi,[nl]
    call emit
    mov eax,1
    xor ebx,ebx
    int 0x80
.usage:
    lea esi,[msg_usage]
    jmp fatal
.same:
    lea esi,[msg_same]
    jmp fatal
.create_error:
    lea esi,[msg_create]
    jmp fatal
.stat_error:
    lea esi,[msg_stat]
    jmp fatal
.write_error:
    lea esi,[msg_write]
    jmp fatal

; Загрузка исходного файла: read может вернуть меньше запрошенного.
read_source:
    mov eax,5
    mov ebx,[input_path]
    xor ecx,ecx
    xor edx,edx
    int 0x80
    test eax,eax
    js .bad_open
    mov [input_fd],eax
    mov ebx,eax
    lea ecx,[input_stat]
    mov eax,197                 ; fstat64 на Linux i386
    int 0x80
    test eax,eax
    js .bad_stat
    xor edi,edi
.read:
    mov eax,3
    mov ebx,[input_fd]
    lea ecx,[source_buffer+edi]
    mov edx,MAX_SOURCE+1
    sub edx,edi
    int 0x80
    test eax,eax
    js .bad_read
    jz .done
    add edi,eax
    cmp edi,MAX_SOURCE
    ja .bad_size
    jmp .read
.done:
    mov [source_size],edi
    mov byte [source_buffer+edi],0
    mov eax,6
    mov ebx,[input_fd]
    int 0x80
    xor ecx,ecx
.check_nul:
    cmp ecx,edi
    jae .ok
    cmp byte [source_buffer+ecx],0
    je .bad_nul
    inc ecx
    jmp .check_nul
.ok:
    ret
.bad_open:
    lea esi,[msg_open]
    jmp fatal
.bad_stat:
    lea esi,[msg_stat]
    jmp fatal
.bad_read:
    lea esi,[msg_read]
    jmp fatal
.bad_size:
    lea esi,[msg_size]
    jmp fatal
.bad_nul:
    lea esi,[msg_nul]
    jmp fatal

; ESI = строка с завершающим нулем. Сохраняет регистры.
emit:
    pusha
    mov ecx,esi
    xor edx,edx
.len:
    cmp byte [ecx+edx],0
    je .write
    inc edx
    jmp .len
.write:
    test edx,edx
    jz .done
    mov eax,4
    mov ebx,[output_fd]
    int 0x80
    test eax,eax
    jle .fail
    add ecx,eax
    sub edx,eax
    jmp .write
.done:
    popa
    ret
.fail:
    ; Не вызываем fatal через emit повторно при ошибке write.
    mov eax,1
    mov ebx,2
    int 0x80

; EAX = беззнаковое число, печатается десятичными цифрами.
print_uint:
    pusha
    lea edi,[number_buffer+15]
    mov byte [edi],0
    mov ebx,10
.digit:
    xor edx,edx
    div ebx
    add dl,'0'
    dec edi
    mov [edi],dl
    test eax,eax
    jnz .digit
    mov esi,edi
    call emit
    popa
    ret

; Сравнение строк ESI и EDI. EAX=1 при равенстве, 0 иначе.
strcmp:
    push esi
    push edi
    push ebx
.loop:
    mov al,[esi]
    mov bl,[edi]
    cmp al,bl
    jne .no
    test al,al
    jz .yes
    inc esi
    inc edi
    jmp .loop
.yes:
    mov eax,1
    jmp .done
.no:
    xor eax,eax
.done:
    pop ebx
    pop edi
    pop esi
    ret

; fatal: ESI = сообщение. fatal_line: EAX = строка исходника.
fatal:
    xor eax,eax
fatal_line:
    mov dword [output_fd],2
    push esi
    lea esi,[msg_error]
    call emit
    test eax,eax
    jz .message
    lea esi,[msg_line]
    call emit
    call print_uint
.message:
    lea esi,[msg_colon]
    call emit
    pop esi
    call emit
    lea esi,[nl]
    call emit
    mov eax,1
    mov ebx,1
    int 0x80

%include "lexer.inc"
%include "parser.inc"
%include "codegen.inc"
