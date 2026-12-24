; Real DOS redirector NetGetUserName service (INT 2Fh/1180h).
bits 16
org 100h

start:
    ; A nonempty OEM name needs at least one byte plus its terminator.
    ; Exercise both the zero-length and one-byte paths through real REDIR.
    xor cx, cx
.short:
    push cx
    call get_name
    pop cx
    jnc failure
    cmp ax, 2123                    ; NERR_BufTooSmall
    jne api_failure
    cmp word [user_name], 0a5a5h
    jne failure
    inc cx
    cmp cx, 2
    jb .short
    mov cx, 64
    call get_name
    jc api_failure
    cmp bx, 1
    jne failure
    cmp byte [user_name], 0
    je failure
    mov di, user_name
    mov cx, 64
    xor al, al
    cld
    repne scasb
    jne failure
    jmp success_write

get_name:
    push cs
    pop es
    mov ax, 1180h
    mov di, user_name
    int 2fh
    ; The original redirector service owns its BOP register context.  Restore
    ; this COM program's data segment before examining/writing local bytes.
    push cs
    pop ds
    push cs
    pop es
    ret

success_write:
    mov dx, success
    mov cx, success_end-success
    mov bx, 1
    mov ah, 40h
    int 21h
    mov ax, 4c00h
    int 21h

failure:
    mov dx, failed
    mov cx, failed_end-failed
    mov bx, 1
    mov ah, 40h
    int 21h
    mov ax, 4c01h
    int 21h

api_failure:
    mov [error_code], ax
    mov ax, [error_code]
    mov di, error_hex+3
    mov cx, 4
.hex:
    mov bx, ax
    and bx, 0fh
    add bl, '0'
    cmp bl, '9'
    jbe .store
    add bl, 7
.store:
    mov [di], bl
    dec di
    shr ax, 4
    loop .hex
    mov dx, error_hex
    mov cx, error_hex_end-error_hex
    mov bx, 1
    mov ah, 40h
    int 21h
    jmp failure

user_name times 64 db 0a5h
error_code dw 0
error_hex db 'NETAPI-AX=0000',13,10
error_hex_end:
success db 'NETAPI-OK',13,10
success_end:
failed db 'NETAPI-FAIL',13,10
failed_end:
