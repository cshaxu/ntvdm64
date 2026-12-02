; Synthetic dual-format KERNEL for the real DOS EXEC boundary test.
bits 16
org 0
    db 'MZ'
    dw (image_end-$$) % 512, (image_end-$$+511)/512
    dw 0,20h,80h,0ffffh,0,800h,0,0,0,40h,0
    times 3ch-($-$$) db 0
    dd new_header
    times 200h-($-$$) db 0
    push cs
    pop ds
    mov si,150h
    add si,1ffh
    and si,0fe00h
    cmp word [cs:si],454eh
    jne .bad
    mov ax,4c2ah
    int 21h
.bad:
    mov ax,4c01h
    int 21h
    times 400h-($-$$) db 0
new_header:
    db 'NE',5,1
    dw 60h,2
    dd 0
    dw 8001h,1,0,0
    dd 0,0
    dw 1,0,names_end-export_names
    dw 40h,48h,50h,60h,60h
    dd export_names
    dw 0,4,0
    db 2,0
    dw 0,0,0,300h
    ; One valid segment table record.
    dw 20h,100h,0,100h
    times 450h-($-$$) db 0
    db 6,'KERNEL'
    dw 0
    db 0
    times 460h-($-$$) db 0
    dw 0
export_names:
    db 10,'EXITKERNEL'
    dw 2
    db 10,'GETVERSION'
    dw 3
    db 8,'INITTASK'
    dw 91
    db 0
names_end:
image_end:
