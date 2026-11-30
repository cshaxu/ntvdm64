bits 16
org 100h
; Transient DOS witness: counts only, no environment values are written.
mov ax,[2ch]
test ax,ax
jz missing
mov es,ax
xor bx,bx
xor cx,cx
cmp byte [es:bx],0
je empty
entry:
inc cx
scan:
cmp byte [es:bx],0
je next
inc bx
jz overflow
jmp scan
next:
inc bx
jz overflow
cmp byte [es:bx],0
jne entry
inc bx
jz overflow
jmp counted
empty:
mov bx,2
counted:
mov [envbytes],bx
mov [entries],cx
jmp write
missing:
mov word [status],1
jmp write
overflow:
mov word [status],2
write:
mov dx,path
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,record
mov cx,10
mov ah,40h
int 21h
jc close_fail
cmp ax,10
jne close_fail
mov ah,3eh
int 21h
jc fail
mov ax,4c00h
int 21h
close_fail:
mov ah,3eh
int 21h
fail:
mov ax,4c01h
int 21h
record db 'ENV1'
envbytes dw 0
entries dw 0
status dw 0
path db 'O:\tmp\q95\ENVINFO.BIN',0
