bits 16
org 0
; DOS entry for the two native proof images. LINK supplies e_lfanew.
db 'MZ'
dw end_image % 512, (end_image + 511) / 512, 0, 4
dw 16, 0xffff, 0, 0x140, 0, 0, 0, 0x40, 0
times 64-($-$$) db 0
entry:
    push cs
    pop ds
    mov dx, receipt-entry
    mov ax, 3d01h
    int 21h
    jc fail
    xchg ax, bx
    xor cx, cx
    xor dx, dx
    mov ax, 4202h
    int 21h
    jc fail
    mov dx, letter-entry
    inc cx
    mov ah, 40h
    int 21h
    jc fail
    cmp ax, 1
    jne fail
    mov ah, 3eh
    int 21h
    jc fail
    mov ax, 4c00h
    int 21h
fail:
    mov ax, 4c01h
    int 21h
receipt db 'DOS.OK',0
letter db MARK
end_image equ $-$$
