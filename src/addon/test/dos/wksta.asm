; Show the local DOS network client version in 50-line mode, then restore 25.
bits 16
cpu 386
org 100h

    mov ax, 1112h
    xor bx, bx
    int 10h
    mov dl, 49
    call geometry
    jne restore

    push ds
    pop es
    mov ax, 5f44h             ; NetWkstaGetInfo, local workstation, level zero
    xor bx, bx
    xor si, si
    mov di, buffer
    mov cx, 1024
    int 21h
    jc restore
    test ax, ax
    jnz restore
    cmp word [buffer+22], 0102h  ; packed wki0_ver_major / minor
    jne restore
    mov dx, message
    mov ah, 9
    int 21h
    mov byte [status], 0
restore:
    mov ax, 3
    int 10h
    mov dl, 24
    call geometry
    jne failed
    mov al, [status]
    mov ah, 4ch
    int 21h
failed:
    mov ax, 4c02h
    int 21h

geometry:
    mov ah, 0fh
    int 10h
    cmp ah, 80
    jne .done
    mov ax, 40h
    mov es, ax
    cmp [es:84h], dl
.done:
    ret

status db 1
message db 'LAN Manager 2.1',13,10,24h
buffer equ $
