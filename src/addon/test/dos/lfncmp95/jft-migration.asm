bits 16
org 100h
 push cs
 pop ds
 mov sp,stack_end
 mov bx,(stack_end-$$+100h+15)/16
 mov ah,4ah
 int 21h
 jc fail
 mov ax,5100h
 int 21h
 mov [psp],bx
 mov ax,0e7a5h
 mov bx,4c46h
 mov cx,3
 int 2fh
 cmp ax,4c46h
 jne fail
 mov [entry],bx
 mov [entry+2],dx
 mov word [phase],1
 mov bx,32
 mov ax,6700h
 int 21h
 jc fail
 mov es,[psp]
 cmp word [es:34h],0
 jne fail
 mov ax,[es:36h]
 mov [old_segment],ax
 mov cx,25
.duplicate:
 push cx
 mov bx,1
 mov ah,45h
 int 21h
 pop cx
 jc fail
 mov bx,[opened]
 shl bx,1
 mov [handles+bx],ax
 inc word [opened]
 loop .duplicate
 mov word [phase],2
 push ds
 mov ds,[old_segment]
 xor si,si
 push cs
 pop es
 mov di,before
 mov cx,32
 cld
 rep movsb
 pop ds
 mov ax,4
 mov cx,48
 pushf
 call far [entry]
 jc fail
 mov word [phase],3
 mov es,[psp]
 cmp word [es:32h],48
 jne fail
 mov ax,[es:36h]
 mov [new_segment],ax
 mov ax,[es:34h]
 mov [new_offset],ax
 push ds
 lds si,[es:34h]
 push cs
 pop es
 mov di,after
 mov cx,48
 rep movsb
 pop ds
 mov si,before
 mov di,after
 mov cx,32
 repe cmpsb
 jne fail
 mov cx,16
.tail:
 cmp byte [di],0ffh
 jne fail
 inc di
 loop .tail
 mov ax,[old_segment]
 dec ax
 mov es,ax
 mov ax,[es:1]
 mov [old_owner_after],ax
 test ax,ax
 jnz fail
 mov word [phase],4
 jmp cleanup
fail:
 mov [error_ax],ax
 inc word [failures]
cleanup:
 mov cx,[opened]
 jcxz .shrink
 mov si,handles
.close:
 lodsw
 mov bx,ax
 push cx
 mov ah,3eh
 int 21h
 pop cx
 jc .close_failed
 inc word [closed]
.close_failed:
 loop .close
.shrink:
 mov bx,20
 mov ax,6700h
 int 21h
 jc .shrink_failed
 mov es,[psp]
 cmp word [es:32h],20
 jne .shrink_failed
 cmp word [es:34h],18h
 jne .shrink_failed
 mov ax,es
 cmp [es:36h],ax
 jne .shrink_failed
 mov word [restored],1
 jmp .write
.shrink_failed:
 inc word [failures]
.write:
 mov dx,name
 xor cx,cx
 mov ah,3ch
 int 21h
 jc .exit_failed
 mov bx,ax
 mov dx,record
 mov cx,record_end-record
 mov ah,40h
 int 21h
 mov ah,3eh
 int 21h
 mov ax,4c00h
 cmp word [failures],0
 je .exit
.exit_failed:
 mov ax,4c01h
.exit:
 int 21h
entry dd 0
handles times 25 dw 0
name db 'C:\JFTMIG.BIN',0
record db 'JFM1'
phase dw 0
failures dw 0
error_ax dw 0
psp dw 0
old_segment dw 0
new_segment dw 0
new_offset dw 0
old_owner_after dw 0ffffh
opened dw 0
closed dw 0
restored dw 0
before times 32 db 0
after times 48 db 0
record_end:
times 512 db 0
stack_end:
