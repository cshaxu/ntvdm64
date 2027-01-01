bits 16
cpu 386
org 100h

    cmp byte [80h], 0
    je inspect
    mov di, 86
    mov bp, 936
    cmp byte [82h], '9'
    je switch
    mov di, 1
    mov bp, 437
switch:
    mov ax, 38ffh
    mov bx, di
    mov dx, -1
    int 21h
    jc fail
    mov ax, 6602h
    mov bx, bp
    int 21h
    jc fail
    mov ax, 3800h
    mov dx, buffer
    int 21h
    jc fail
    cmp bx, di
    jne fail
    mov ax, 6601h
    int 21h
    jc fail
    cmp bx, bp
    jne fail
    jmp success

inspect:
; Inspect the environment seen by an application after changing locale.
    mov byte [step], 'K'
    mov ax, 0ad80h
    int 2fh
    cmp al, 0ffh
    jne fail
    mov byte [step], 'C'
    mov ax, 6601h
    int 21h
    jc fail
    cmp bx, 936
    jne fail
    mov byte [step], 'S'
    cmp dx, 437
    jne fail
    mov byte [step], 'D'
    mov ax, 6300h
    mov si, 0ffffh
    int 21h
    test al, al
    jnz fail
    cmp si, 0ffffh
    je fail
    cmp word [si], 0fea1h
    jne fail
success:
    mov ax, 4c00h
    int 21h
fail:
    push cs
    pop ds
    mov dx, message
    mov ah, 9
    int 21h
    mov ax, 4c01h
    int 21h
message db 'DBCS check failed: '
step db '?',13,10,24h
buffer times 40 db 0
