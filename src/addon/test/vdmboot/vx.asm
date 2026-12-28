bits 16
org 100h

; MLTITASK V86 entry and INSIGNIA's VMD callback in a new DOS box.
mov ax,1684h
mov bx,7f80h
xor di,di
mov es,di
int 2fh
mov ax,es
or ax,di
jz fail
mov ax,1607h
mov bx,0ch
mov cx,1
int 2fh
test ax,ax
jnz fail
cmp dword [si],0cbbfc4c4h
jne fail
mov ax,4c00h
int 21h
fail:
mov ax,4c01h
int 21h
