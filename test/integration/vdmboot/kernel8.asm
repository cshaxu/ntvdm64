; DOS 8 kernel probe selected through CONFIG.SYS SHELL=. No shell or Windows claim.
cpu 386
bits 16
org 100h
    mov ax,3306h
    int 21h
    mov [version],bx
    mov ax,1683h
    mov bx,1
    int 2fh
    mov [vm],bx
    mov ax,160eh
    mov bx,6
    xor dx,dx
    int 2fh
    mov [mode],dl
    mov dx,first
    mov ax,3d00h
    int 21h
    jc create
    mov bx,ax
    mov cx,5
    mov dx,received
    mov ah,3fh
    int 21h
    jc fail
    cmp ax,cx
    jne fail
    mov si,received
    mov di,version
    repe cmpsb
    jne fail
    mov ah,3eh
    int 21h
    jc fail
    mov dx,second
create:
    xor cx,cx
    mov ah,5bh
    int 21h
    jc fail
    mov bx,ax
    mov cx,5
    mov dx,version
    mov ah,40h
    int 21h
    jc fail
    cmp ax,cx
    jne fail
    mov ah,3eh
    int 21h
    jc fail
    mov ah,0dh
    int 21h
    mov ax,5307h
    mov bx,1
    mov cx,3
    int 15h
fail:
    int 18h
first db 'C:\BOOT1.BIN',0
second db 'C:\BOOT2.BIN',0
version dw 0
vm dw 0
mode db 0
received times 5 db 0
