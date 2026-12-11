; Authored runtime contract probe. No original guest instructions are changed.
bits 16
org 100h
 push cs
 pop ds
 mov di,record
 call vectors
 mov ax,160eh
 xor bx,bx
 int 2fh
 cli
 mov di,before
 call diagnostic
 mov di,palette_before
 call palette
 call wait_ticks
 cli
 mov di,after
 call diagnostic
 mov di,palette_after
 call palette
 mov ax,3
 int 10h
 call wait_ticks
 cli
 mov di,retired
 call diagnostic
 mov di,final_vectors
 call vectors
 sti
 mov dx,filename
 xor cx,cx
 mov ah,3ch
 int 21h
 jc failed
 mov bx,ax
 mov dx,record
 mov cx,record_end-record
 mov ah,40h
 int 21h
 jc failed
 cmp ax,record_end-record
 jne failed
 mov ah,3eh
 int 21h
 jc failed
 mov ax,4c00h
 int 21h
failed:
 mov ax,4c02h
 int 21h

vectors:
 xor ax,ax
 mov es,ax
 mov eax,[es:10h*4]
 mov [di],eax
 mov eax,[es:1ch*4]
 mov [di+4],eax
 ret
diagnostic:
 push di
 mov ax,0e79ch
 mov bx,095abh
 int 2fh
 test ax,ax
 jnz failed
 mov si,di
 pop di
 push ds
 push es
 pop ds
 push cs
 pop es
 mov cx,8
 cld
 rep movsw
 pop ds
 ret
palette:
 push cs
 pop es
 mov dx,3c7h
 xor al,al
 out dx,al
 add dx,2
 mov cx,768
 cld
 rep insb
 ret
wait_ticks:
 sti
 xor ah,ah
 int 1ah
 mov bp,dx
.wait:
 xor ah,ah
 int 1ah
 sub dx,bp
 cmp dx,4
 jb .wait
 ret
filename: db 'C:\LOGOTEST.BIN',0
record:
 times 8 db 0
before: times 16 db 0
palette_before: times 768 db 0
after: times 16 db 0
palette_after: times 768 db 0
retired: times 16 db 0
final_vectors: times 8 db 0
record_end:
