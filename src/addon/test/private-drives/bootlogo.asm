; Authored runtime contract probe. No original guest instructions are changed.
bits 16
org 100h
 push cs
 pop ds
 cmp byte [80h],0
 je child
 mov sp,stack_end
 mov bx,(stack_end-$$+100h+15)/16
 mov ah,4ah
 int 21h
 jc failed
 mov [parameters+4],cs
 mov [parameters+8],cs
 mov [parameters+12],cs
 mov di,record
 call vectors
 mov dx,other
 call execute
 mov di,before
 call diagnostic
 cmp word [before+2],0
 jne failed
 mov dx,installed
 call execute
 ; Check the state before any AX=160Eh query. The child did not change mode.
 mov di,before
 call diagnostic
 cmp word [before],0
 jne failed
 cmp word [before+2],1
 jne failed
 cmp word [before+4],1
 jne failed
 cmp word [before+6],1
 jne failed
 mov di,final_vectors
 call vectors
 jmp save
execute:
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
 ret
child:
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
save:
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
other db 'C:\WIN.COM',0
installed db 'C:\Windows\win.com',0
parameters dw 0,tail,0,5ch,0,6ch,0
tail db 0,13
times 512 db 0
stack_end:
