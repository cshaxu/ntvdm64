bits 16
org 100h
mov ax,13h
int 10h
push word 0a000h
pop es
cld
mov bp,2
.pass:
xor di,di
mov cx,32000
mov ax,05aa5h
.fill:
stosw
loop .fill
dec bp
jnz .pass
xor di,di
mov cx,32000
mov word [es:32000],0123h
repe scasw
mov bx,73
jne .fail
mov bx,42
.fail:
mov ax,3
int 10h
mov ax,bx
mov ah,4ch
int 21h
