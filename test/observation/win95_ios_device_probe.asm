bits 16
org 100h
push cs
pop ds
mov ax,0e7a3h
mov bx,4956h
int 2fh
cmp ax,4956h
jne .absent
mov word [installed],1
.absent:
mov dx,record_lpt
mov word [target],0a2h
mov si,lpt_name
call probe
mov dx,record_com
mov word [target],0b4h
mov si,com_name
call probe
push cs
pop ds
mov dx,path
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,record
mov cx,record_end-record
mov ah,40h
int 21h
pushf
mov ah,3eh
int 21h
popf
jc fail
mov ax,4c00h
int 21h
fail:
mov ax,4c01h
int 21h
probe:
mov [cs:outptr],dx
mov [cs:nameptr],si
mov ax,5200h
int 21h
lea di,[bx+22h]
mov bp,256
.search:
push di
add di,10
mov si,[cs:nameptr]
mov cx,8
push cs
pop ds
repe cmpsb
pop di
je .found
cmp word [es:di],0ffffh
je .missing
les di,[es:di]
dec bp
jnz .search
.missing:
mov di,[cs:outptr]
mov word [cs:di+22],0ffffh
ret
.found:
mov si,di
push es
pop ds
mov di,[cs:outptr]
mov [cs:di],si
mov [cs:di+2],ds
push si
add di,4
push cs
pop es
mov cx,18
cld
rep movsb
pop si
mov ax,[si+6]
mov [cs:entryptr],ax
mov [cs:entryptr+2],ds
mov bx,packet
mov byte [cs:packet],26
mov byte [cs:packet+2],0ffh
mov word [cs:packet+3],0
call far [cs:entryptr]
mov ax,[si+8]
mov [cs:entryptr],ax
call far [cs:entryptr]
mov ax,[cs:packet+3]
mov di,[cs:outptr]
mov [cs:di+22],ax
push cs
pop ds
ret
nameptr dw 0
outptr dw 0
target dw 0
entryptr dd 0
packet times 32 db 0
lpt_name db 'LPT3    '
com_name db 'COM2    '
%ifndef RESULT_PATH
%error RESULT_PATH required
%endif
path db RESULT_PATH,0
record db 'IVP1'
installed dw 0
record_lpt times 24 db 0
record_com times 24 db 0
record_end:
