bits 16
org 100h
mov ax,3
int 10h
xor ax,ax
int 33h
or ax,ax
jz absent
mov ax,1
int 33h
mov dx,ready
mov ah,9
int 21h
xor ax,ax
int 16h
cmp al,'k'
jne bad
mov dx,mouse
mov ah,9
int 21h
poll:
mov ax,3
int 33h
test bx,1
jz poll
mov ax,4c27h
int 21h
absent: mov ax,4c02h
int 21h
bad: mov ax,4c03h
int 21h
ready db 'PRESSKEY$'
mouse db 'MOUSEWAIT$'
