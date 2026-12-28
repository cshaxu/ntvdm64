; Page a 1040 KiB document through an EMS window and verify it in reverse.
bits 16
cpu 386
org 100h

    mov sp, stack_top
    mov bx, (stack_top - $$ + 10fh) / 16
    mov ah, 4ah
    int 21h
    jc fail
    mov ax, 4310h
    int 2fh
    mov [xms], bx
    mov [xms+2], es
    mov ah, 8
    call far [xms]
    mov [free_kb], dx
    mov dx, 65*16
    mov ah, 9
    call far [xms]
    test ax, ax
    jz fail
    mov [target], dx

    mov byte [phase], 'E'
    mov ah, 42h
    int 67h
    test ah, ah
    jnz fail
    mov [free_pages], bx
    mov byte [phase], 'F'
    mov ah, 41h
    int 67h
    test ah, ah
    jnz fail
    mov [source+4], bx
    mov byte [phase], 'A'
    mov bx, 1
    mov ah, 43h
    int 67h
    test ah, ah
    jnz fail
    mov [handle], dx
    mov byte [phase], 'M'
    xor bx, bx
    mov ax, 4400h
    int 67h
    test ah, ah
    jnz fail
    mov es, [source+4]
    mov byte [phase], 'W'
    cld
    mov bp, 1
.store:
    xor di, di
    mov ax, bp
    mov cx, 8192
    rep stosw
    call transfer
    add dword [target+2], 16384
    inc bp
    cmp bp, 66
    jne .store
    mov eax, [source+2]
    xchg eax, [target+2]
    mov [source+2], eax
    mov ax, [target]
    mov [source], ax
    mov word [target], 0
.load:
    mov byte [phase], 'R'
    sub dword [source+2], 16384
    call transfer
    dec bp
    mov ax, bp
    xor di, di
    mov cx, 8192
    mov byte [phase], 'V'
    repe scasw
    jne fail
    cmp bp, 1
    jne .load

    mov byte [phase], 'C'
    push ds
    pop es
    mov dx, [handle]
    mov ah, 45h
    int 67h
    test ah, ah
    jnz fail
    mov ah, 42h
    int 67h
    cmp bx, [free_pages]
    jne fail
    mov dx, [source]
    mov ah, 0ah
    call far [xms]
    test ax, ax
    jz fail
    mov ah, 8
    call far [xms]
    cmp dx, [free_kb]
    jne fail

    ; Enter the installed 16-bit DPMI host, reserve and release the same size.
    mov byte [phase], 'P'
    mov ax, 1687h
    int 2fh
    test ax, ax
    jnz fail
    mov [entry], di
    mov [entry+2], es
    mov bx, si
    test bx, bx
    jz .enter
    mov ah, 48h
    int 21h
    jc fail
    mov es, ax
.enter:
    xor ax, ax
    call far [entry]
    jc fail
    mov byte [phase], 'L'
    mov ax, 501h
    mov bx, 10h
    mov cx, 4000h
    int 31h
    jc fail
    mov byte [phase], 'U'
    mov ax, 502h
    int 31h
    jc fail
    mov dx, done
    mov ah, 9
    int 21h
    mov ax, 4c00h
    int 21h

transfer:
    mov si, block
    mov ah, 0bh
    call far [xms]
    test ax, ax
    jz fail
    ret
fail:
    mov dx, error
    mov ah, 9
    int 21h
    mov ax, 4c01h
    int 21h

block dd 16384
source dw 0,0,0
target dw 0,0,0
entry dd 0
xms dd 0
handle dw 0
free_kb dw 0
free_pages dw 0
done db '1040 KiB verified',13,10,'$'
error db 'Page failure '
phase db '1',13,10,'$'
align 16
times 1024 db 0
stack_top:
