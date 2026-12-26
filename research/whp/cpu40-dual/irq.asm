bits 16
org 100h
push cs
pop ds
mov ax,351ch
int 21h
mov [old],bx
mov [old+2],es
mov dx,tick
mov ax,251ch
int 21h
sti
mov ecx,0ffffffffh
spin: cmp word [cs:count],4
jae done
dec ecx
jnz spin
done:
lds dx,[cs:old]
mov ax,251ch
int 21h
mov al,[cs:count]
mov ah,4ch
int 21h
tick:
inc word [cs:count]
jmp far [cs:old]
old dd 0
count dw 0
