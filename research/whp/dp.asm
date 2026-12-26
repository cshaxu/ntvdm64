bits 16
org 100h
mov sp,0xff0
mov bx,0x100
mov ah,4ah
int 21h
jc fail
mov ax,1687h
int 2fh
or ax,ax
jnz fail
mov [entry],di
mov [entry+2],es
or si,si
jz launch
mov bx,si
mov ah,48h
int 21h
jc fail
mov es,ax
launch:
xor ax,ax
call far [entry]
jc fail
smsw ax
test ax,1
jz fail
mov ax,0400h
int 31h
jc fail
xor ax,ax
mov cx,1
int 31h
jc fail
mov bx,ax
mov ax,1
int 31h
jc fail
mov ax,4c36h
int 21h
fail:
mov ax,4c01h
int 21h
entry dd 0
