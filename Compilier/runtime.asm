; Вспомогательные функции, добавляемые к сгенерированной программе.
; Никаких внешних библиотек: Linux int 0x80 и x87.
section .data
rt_scale dd 1000000
rt_minus db 45
rt_dot db 46
rt_nl db 10
rt_zero_msg db "Runtime error: division by zero",10
rt_zero_len equ $-rt_zero_msg
rt_over_msg db "Runtime error: integer division overflow",10
rt_over_len equ $-rt_over_msg
rt_float_msg db "Runtime error: non-finite float or float too large to print",10
rt_float_len equ $-rt_float_msg

section .bss
rt_digits resb 16
rt_scaled resq 1

section .text
; EAX — знаковое целое.
rt_print_int:
    pusha
    test eax,eax
    jns .positive
    push eax
    lea ecx,[rt_minus]
    mov edx,1
    call rt_write
    pop eax
    neg eax
.positive:
    call rt_print_uint
    call rt_newline
    popa
    ret

; EAX — беззнаковое целое.
rt_print_uint:
    pusha
    lea edi,[rt_digits+16]
    mov ebx,10
.convert:
    xor edx,edx
    div ebx
    add dl,'0'
    dec edi
    mov [edi],dl
    test eax,eax
    jnz .convert
    mov ecx,edi
    lea edx,[rt_digits+16]
    sub edx,edi
    call rt_write
    popa
    ret

; Аргумент double в стеке: [esp+4] в момент входа.
rt_print_float:
    pusha
    mov esi,[esp+40]
    fld qword [esp+36]
    fabs
    fimul dword [rt_scale]
    fistp qword [rt_scaled]
    mov eax,[rt_scaled]
    mov edx,[rt_scaled+4]
    mov ebx,1000000
    cmp edx,ebx
    jae rt_float_error
    div ebx
    mov edi,edx
    push eax
    test esi,esi
    jns .unsigned
    lea ecx,[rt_minus]
    mov edx,1
    call rt_write
.unsigned:
    pop eax
    call rt_print_uint
    lea ecx,[rt_dot]
    mov edx,1
    call rt_write
    mov eax,edi
    lea edi,[rt_digits+6]
    mov ecx,6
    mov ebx,10
.frac:
    xor edx,edx
    div ebx
    add dl,'0'
    dec edi
    mov [edi],dl
    dec ecx
    jnz .frac
    lea ecx,[rt_digits]
    mov edx,6
    call rt_write
    call rt_newline
    popa
    ret

rt_newline:
    pusha
    lea ecx,[rt_nl]
    mov edx,1
    call rt_write
    popa
    ret

; ECX — адрес, EDX — размер. Обрабатывает неполный write.
rt_write:
    pusha
.loop:
    test edx,edx
    jz .done
    mov eax,4
    mov ebx,1
    int 0x80
    test eax,eax
    jle .fail
    add ecx,eax
    sub edx,eax
    jmp .loop
.done:
    popa
    ret
.fail:
    mov eax,1
    mov ebx,2
    int 0x80

rt_divzero:
    lea ecx,[rt_zero_msg]
    mov edx,rt_zero_len
    jmp rt_error
rt_overflow:
    lea ecx,[rt_over_msg]
    mov edx,rt_over_len
    jmp rt_error
rt_float_error:
    lea ecx,[rt_float_msg]
    mov edx,rt_float_len
rt_error:
    mov eax,4
    mov ebx,2
    int 0x80
    mov eax,1
    mov ebx,1
    int 0x80
