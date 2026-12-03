bits 16
org 100h
push cs
pop ds
mov ax,[2ch]
mov es,ax
xor si,si
.search:
cmp byte [es:si],0
je .missing
cmp dword [es:si],'PROM'
jne .skip
cmp word [es:si+4],'PT'
jne .skip
cmp byte [es:si+6],'='
je .found
.skip:
cmp byte [es:si],0
lea si,[si+1]
jne .skip
jmp .search
.found:
add si,7
mov di,value
xor cx,cx
.copy:
mov al,[es:si]
inc si
test al,al
jz .write
mov [di],al
inc di
inc cx
cmp cx,128
jb .copy
jmp .write
.missing:
mov dword [value],'MISS'
mov word [value+4],'IN'
mov byte [value+6],'G'
mov cx,7
.write:
push cx
mov dx,path
mov ah,3ch
xor cx,cx
int 21h
pop cx
jc .exit
mov bx,ax
mov dx,value
mov ah,40h
int 21h
mov ah,3eh
int 21h
.exit:
mov ax,4c00h
int 21h
path db 'O:\tmp\p95\PATCH\PROMPT.BIN',0
value times 128 db 0
