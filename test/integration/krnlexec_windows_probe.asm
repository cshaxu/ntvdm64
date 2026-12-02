; Wrap WIN.COM to prove the installed hook handled a kernel EXEC in this VM.
bits 16
org 100h
%ifndef MODE
%define MODE 'S'
%endif
    push cs
    pop ds
    push cs
    pop es
    mov sp,stack_end
    mov bx,(stack_end-$$+100h+15)/16
    mov ah,4ah
    int 21h
    jc fail
    mov [params+4],cs
    mov [params+8],cs
    mov [params+12],cs
    call query
    jc fail
    mov ax,[es:di+6]
    mov [before],ax
    push cs
    pop es
    mov bx,params
    mov dx,program
    mov ax,4b00h
    int 21h
    jc fail
    call query
    jc fail
    mov ax,[es:di+6]
    mov [after],ax
    cmp ax,[before]
    je fail
    xor bp,bp
    xor si,si
    mov ax,5307h
    int 21h
    mov [dosonly],al
    test al,al
    jnz fail
    mov dx,okay
    xor si,si
    jmp report
query:
    mov ax,0e7a2h
    mov bx,4b45h
    int 2fh
    cmp ax,4b45h
    jne .bad
    clc
    ret
.bad: stc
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
    mov dx,record
    mov cx,9
    mov ah,40h
    int 21h
    mov ah,3eh
    int 21h
.exit:
    mov ax,si
    mov ah,4ch
    int 21h
record db 'KXW1'
before dw 0
after dw 0
dosonly db 0ffh
params dw 0,tail,0,fcb,0,fcb,0
tail db 2,'/',MODE,13
fcb times 37 db 0
program db 'WIN.COM',0
okay db 'KXWIN.OK',0
bad db 'KXWIN.BAD',0
times 512 db 0
stack_end:
