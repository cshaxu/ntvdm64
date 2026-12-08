bits 16
org 100h
push cs
pop ds

mov dx,201h
xor al,al
out dx,al
in al,dx
mov [port_value],al

; The original MSCDEX TSR loads its host provider on the first query.
mov ax,1500h
mov bx,0ffffh
int 2fh
cmp bx,26
ja failed
mov [optical_drives],bx

mov dx,receipt
xor cx,cx
mov ah,3ch
int 21h
jc failed
mov bx,ax
mov dx,port_value
mov cx,3
mov ah,40h
int 21h
jc failed
cmp ax,3
jne failed
mov ah,3eh
int 21h
jc failed

; Leave the exact guest worker alive until its loaded module is observed.
waiting:
mov ax,1680h
int 2fh
mov dx,release
mov ax,3d00h
int 21h
jc waiting
mov bx,ax
mov ah,3eh
int 21h
mov ax,4c00h
int 21h
failed:
mov ax,4c01h
int 21h

port_value db 0
optical_drives dw 0
receipt db 'VDD.DAT',0
release db 'VDD.GO',0
