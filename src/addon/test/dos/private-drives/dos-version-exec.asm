; Execute the explicit guest filenames through INT21/4B in one DOS session.
; Rename each identical probe's record before starting the next program.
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
 cmp cl,126
 ja failed
 mov bx,81h
 add bx,cx
 mov byte [bx],0
 mov si,81h
.skip_prefix_spaces:
 lodsb
 cmp al,' '
 je .skip_prefix_spaces
 test al,al
 jz failed
 mov di,filename
.copy_prefix:
 stosb
 lodsb
 test al,al
 jz failed
 cmp al,' '
 jne .copy_prefix
 mov al,'\'
 stosb
 mov [filename_tail],di
 mov [next_arg],si
 mov [parameters+4],cs
 mov [parameters+8],cs
 mov [parameters+12],cs
next_program:
 mov si,[next_arg]
.skip_spaces:
 lodsb
 cmp al,' '
 je .skip_spaces
 test al,al
 jz complete
 dec si
 mov di,[filename_tail]
.copy:
 lodsb
 test al,al
 jz .end_of_tail
 cmp al,' '
 je .terminate
 stosb
 jmp .copy
.end_of_tail:
 dec si
.terminate:
 mov byte [di],0
 mov [next_arg],si
 mov dx,filename
 mov bx,parameters
 mov ax,4b00h
 int 21h
 jc failed
 push cs
 pop ds
 mov ah,4dh
 int 21h
 test ax,ax
 jnz failed
 push cs
 pop es
 mov dx,source
 mov di,receipt
 mov ah,56h
 int 21h
 jc failed
 inc byte [receipt_digit]
 cmp byte [receipt_digit],'9'
 jbe next_program
 jmp failed
complete:
 cmp byte [receipt_digit],'1'
 je failed
 mov ax,4c00h
 int 21h
failed:
 mov ax,4c02h
 int 21h
parameters: dw 0,tail,0,5ch,0,6ch,0
tail: db 0,13
next_arg: dw 0
filename_tail: dw 0
filename: times 128 db 0
source: db 'C:\VERSION.BIN',0
receipt: db 'C:\VER'
receipt_digit: db '1'
 db '.BIN',0
times 256 db 0
stack_end:
