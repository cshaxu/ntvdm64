bits 16
org 100h
mov dx,name
xor cx,cx
mov ah,3ch
int 21h
jc error
mov bx,ax
push word 0b800h
pop ds
xor dx,dx
mov cx,4000
mov ah,40h
int 21h
jc error
cmp ax,cx
jne error
mov ah,3eh
int 21h
jc error
mov ax,4c00h
int 21h
error:
mov ax,4c01h
int 21h
name db 'SCREEN.BIN',0
