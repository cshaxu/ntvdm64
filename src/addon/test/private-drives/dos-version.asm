; Authored contract probe, not an original guest binary.
; Run identical bytes under listed and unlisted program names.
bits 16
org 100h
start:
 push cs
 pop ds
 mov ax,3000h
 call query
 mov di,record30
 call save
 mov ax,3306h
 call query
 mov di,record33
 call save
 mov ax,0e798h
 mov bx,095abh
 int 2fh
 mov [presence],ax
 mov dx,filename
 xor cx,cx
 mov ah,3ch
 int 21h
 jc failed
 mov bx,ax
 mov dx,records
 mov cx,records_end-records
 mov ah,40h
 int 21h
 jc failed
 cmp ax,records_end-records
 jne failed
 mov ah,3eh
 int 21h
 jc failed
 mov ax,4c00h
 int 21h
failed:
 mov ax,4c01h
 int 21h
query:
 mov bx,1234h
 mov cx,5678h
 mov dx,9abch
 mov si,1357h
 mov di,2468h
 mov bp,369ch
 sti
 stc
 int 21h
 pushf
 pop word [flags]
 ret
save:
 mov [di],ax
 mov [di+2],bx
 mov [di+4],cx
 mov [di+6],dx
 mov [di+8],si
 mov [di+10],bp
 mov ax,[flags]
 mov [di+12],ax
 ret
filename: db 'C:\VERSION.BIN',0
flags: dw 0
records:
 db 'VER1'
record30: times 7 dw 0
record33: times 7 dw 0
presence: dw 0
records_end:
