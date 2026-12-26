bits 16
org 100h
mov ax,4300h
int 2fh
cmp al,80h
jne fail
mov ax,4310h
int 2fh
mov [entry],bx
mov [entry+2],es
mov ah,8
call far [entry]
mov [free],ax
mov [total],dx
mov [err],bx
mov ah,88h
int 15h
mov [bios],ax
mov ah,9
mov dx,4096
call far [entry]
mov [alloc],ax
mov [code1],bx
or ax,ax
jz report
mov [handle],dx
mov ah,0ch
call far [entry]
mov [lockok],ax
mov [addr],bx
mov [addr+2],dx
mov dx,[handle]
mov ah,0dh
call far [entry]
mov dx,[handle]
mov ah,0ah
call far [entry]
report:
mov dx,free
mov cx,20
mov bx,1
mov ah,40h
int 21h
mov ax,4c00h
int 21h
fail: mov ax,4c01h
int 21h
entry dd 0
free dw 0
total dw 0
err dw 0
bios dw 0

alloc dw 0
code1 dw 0
handle dw 0
lockok dw 0
addr dd 0
