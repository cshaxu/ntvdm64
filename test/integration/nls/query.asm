bits 16
org 100h
push cs
pop ds
mov dx,buffer
mov ax,3800h
int 21h
mov [cs:result],ax
mov [cs:result+2],bx
pushf
pop word [cs:result+4]
push cs
pop ds
mov ax,6601h
int 21h
mov [cs:result+6],ax
mov [cs:result+8],bx
mov [cs:result+10],dx
pushf
pop word [cs:result+12]
mov ax,6300h
mov si,0ffffh
clc
int 21h
mov [cs:result+14],ax
pushf
pop word [cs:result+16]
cmp al,0
jne .done
cmp si,0ffffh
je .done
push cs
pop es
mov di,result+18
mov cx,8
cld
rep movsw
.done:
push cs
pop ds
mov dx,filename
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,result
mov cx,34
mov ah,40h
int 21h
jc fail
mov ah,3eh
int 21h
mov ax,4c00h
int 21h
fail:mov ax,4c01h
int 21h
result times 34 db 0
buffer times 64 db 0
filename db 'C:\NLS.BIN',0
