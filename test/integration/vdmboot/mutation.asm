; Exercise DOS directory and file metadata across a cold worker restart.
cpu 386
bits 16
org 100h

    cmp byte [80h], 0
    je mutate
    cmp byte [82h], 'R'
    je reopen
    ; Setup's real-mode restart notification. Delete alone must return.
    mov ah, 0dh
    int 21h
    push word 40h
    pop ds
    mov byte [17h], 0
    mov ax, 4f53h
    int 15h
    jnc fail
    mov byte [17h], 0ch
    mov ax, 4f53h
    int 15h
    jmp fail
mutate:
    mov dx, work
    mov di, saved
    mov ah, 56h
    int 21h
    jc fail
    mov dx, saved
    mov ax, 3d02h
    int 21h
    jc fail
    mov bx, ax
    mov cx, stamp_time
    mov dx, stamp_date
    mov ax, 5701h
    int 21h
    jc fail
    mov ah, 3eh
    int 21h
    jc fail
    mov dx, saved
    mov cx, 21h
    mov ax, 4301h
    int 21h
    jc fail
    mov dx, original
    mov di, renamed
    mov ah, 56h
    int 21h
    jc fail
    mov ah, 0dh
    int 21h
    mov ax, 40h
    mov ds, ax
    mov word [72h], 1234h
    int 19h
fail:
    int 18h

reopen:
    mov dx, final
    mov ax, 4300h
    int 21h
    jc fail
    test cl, 1
    jz fail
    mov dx, final
    mov ax, 3d00h
    int 21h
    jc fail
    mov bx, ax
    mov ax, 5700h
    int 21h
    jc fail
    cmp cx, stamp_time
    jne fail
    cmp dx, stamp_date
    jne fail
    mov ah, 3eh
    int 21h
    jc fail
    mov dx, final
    mov cx, 20h
    mov ax, 4301h
    int 21h
    jc fail
    mov ax, 4c00h
    int 21h

stamp_time equ (12 << 11) | (34 << 5) | (56 / 2)
stamp_date equ ((2020-1980) << 9) | (1 << 5) | 2
work db 'C:\TEMP\WORK.BIN',0
saved db 'C:\TEMP\SAVE.BIN',0
original db 'C:\TEMP',0
renamed db 'C:\KEPT',0
final db 'C:\KEPT\SAVE.BIN',0
