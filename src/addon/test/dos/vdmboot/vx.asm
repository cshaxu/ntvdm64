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
push cs
pop ds
cmp byte [80h],0
jne exercise
mov ax,4c00h
int 21h
fail:
mov ax,4c01h
int 21h

; L4 /R in prompt A only. Exercise one redirected open inside the
; V86 EXEC stack allocation. A.REN is private to this desktop.
exercise:
mov ax,3521h
int 21h
mov [dos],bx
mov [dos+2],es
mov dx,allocate
mov ax,2521h
int 21h
mov dx,(resident+15)/16
mov ax,3100h
int 21h

allocate:
pushf
cmp ah,48h
jne .forward
cmp bx,64
jne .forward
cmp byte [cs:mark],'+'
je .forward
mov [cs:caller],sp
mov [cs:caller+2],ss
push cs
pop ss
mov sp,resident
pushad
push ds
push es
push cs
pop ds
mov byte [mark],'+'
mov dx,receipt
mov ax,3d02h
pushf
call far [cs:dos]
jc .done
mov bx,ax
mov cx,1
mov dx,mark
mov ah,40h
pushf
call far [cs:dos]
mov ah,3eh
pushf
call far [cs:dos]
.done:
pop es
pop ds
popad
lss sp,[cs:caller]
.forward:
popf
jmp far [cs:dos]
dos dd 0
caller dd 0
receipt db 'A.REN',0
mark db '-'
resident equ $-$$+100h+512
