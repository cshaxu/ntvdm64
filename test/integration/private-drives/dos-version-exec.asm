; Execute an explicit guest filename through original INT21/4B, independent
; of the host launcher's extension classification (notably VMM32.VXD).
bits 16
org 100h
 mov ax,cs
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,stack_end
 mov bx,(stack_end-$$+100h+15)/16
 mov ah,4ah
 int 21h
 jc failed
 xor cx,cx
 mov cl,[80h]
 mov si,81h
.space:
 jcxz failed
 cmp byte [si],' '
 jne .copy
 inc si
 dec cx
 jmp .space
.copy:
 mov di,filename
 rep movsb
 mov byte [di],0
 mov [parameters+4],cs
 mov [parameters+8],cs
 mov [parameters+12],cs
 mov dx,filename
 mov bx,parameters
 mov ax,4b00h
 int 21h
 jc failed
 mov ah,4dh
 int 21h
 mov ah,4ch
 int 21h
failed:
 mov ax,4c02h
 int 21h
parameters: dw 0,tail,0,5ch,0,6ch,0
tail: db 0,13
filename: times 128 db 0
times 256 db 0
stack_end:
