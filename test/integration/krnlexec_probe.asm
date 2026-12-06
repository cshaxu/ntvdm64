bits 16
org 100h
    push cs
    pop ds
    push cs
    pop es
    ; Leave conventional memory for the EXEC child without abandoning our stack.
    mov sp,stack_top
    mov bx,(stack_top+15)/16
    mov ah,4ah
    int 21h
    jc fail
    mov [params+4],cs
    mov [params+8],cs
    mov [params+12],cs
    call query
    jc fail
    mov ax,[es:di+6]
    mov [initial],ax
    mov cx,3
.loop:
    push cx
    push cs
    pop es
    mov bx,params
    mov dx,kernel
    mov ax,4b00h
    int 21h
    jc fail
    mov ah,4dh
    int 21h
    cmp ax,2ah
    jne fail
    call query
    jc fail
    mov bx,[es:di+4]
    mov ax,[es:di+2]
    mov es,ax
    cmp byte [es:bx],0
    jne fail
    cmp byte [es:bx+2],0
    jne fail
    pop cx
    loop .loop
    call query
    jc fail
    mov ax,[es:di+6]
    sub ax,[initial]
    cmp ax,3
    jne fail
    push cs
    pop es
    mov bx,params
    mov dx,missing
    mov ax,4b00h
    int 21h
    jnc fail
    cmp ax,2
    jne fail
    call query
    jc fail
    mov ax,[es:di+6]
    sub ax,[initial]
    cmp ax,3
    jne fail
    mov dx,okay
    xor si,si
    jmp report
query:
    mov ax,0e7a2h
    mov bx,4b45h
    int 2fh
    cmp ax,4b45h
    jne .bad
    cmp word [es:di],1
    jne .bad
    clc
    ret
.bad:
    stc
    ret
fail:
    mov dx,bad
    mov si,1
report:
    mov ax,3c00h
    xor cx,cx
    int 21h
    jc .exit
    mov bx,ax
    mov dx,message
    mov cx,message_end-message
    mov ah,40h
    int 21h
    mov ah,3eh
    int 21h
.exit:
    mov ax,si
    mov ah,4ch
    int 21h
initial dw 0
params dw 0,tail,0,fcb,0,fcb,0
tail db 0,13
fcb times 37 db 0
kernel db 'KRNTEST.EXE',0
missing db 'ABSENT-K.EXE',0
okay db 'KRN.OK',0
bad db 'KRN.BAD',0
message db 'KRNLEXEC three EXECs, consumed flag, DOSONLY=0, failure propagation',13,10
message_end:
stack_top equ ($-$$)+100h+512
