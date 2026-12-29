; DOS 8 has no usable batch interpreter here. Its test shell runs the
; native program on first boot and the redirector on cold remount.
cpu 386
bits 16
org 100h
    mov sp,stack_top
    mov bx,(stack_top-$$+10fh)/16
    mov ah,4ah
    int 21h
    jc fail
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
    mov word [program],redirect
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
    mov [args+4],ds
    mov [args+8],ds
    mov [args+12],ds
    mov dx,[program]
    mov bx,args
    mov ax,4b00h
    int 21h                     ; both children power off independently
fail:
    int 18h
first db 'C:\BOOT1.BIN',0
second db 'C:\BOOT2.BIN',0
version dw 0
vm dw 0
mode db 0
received times 5 db 0
program dw native
native db 'C:\NATIVE.COM',0
redirect db 'C:\PROBE.COM',0
args dw 0,tail,0,5ch,0,6ch,0
tail db 0,13
times 1024 db 0
stack_top:
