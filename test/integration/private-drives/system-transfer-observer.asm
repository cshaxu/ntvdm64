; Independent observer of unmodified SYS. No sector writes in this probe.
bits 16
org 100h
    cli
    mov ax,cs
    mov ss,ax
    mov sp,stack_top
    sti
    mov ds,ax
    mov es,ax
    mov bx,(image_end-$$+100h+15)/16
    mov ah,4ah
    int 21h
    jc fail
    mov ax,cs
    mov [params+4],ax
    mov [params+8],ax
    mov [params+12],ax
    mov dx,output
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov cx,1
    mov ah,46h
    int 21h
    jc fail
    mov cx,2
    mov ah,46h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    mov dx,program
    mov bx,params
    mov ax,4b00h
    int 21h
    push cs
    pop ds
    mov [status+1],ax
    jc .exec_failed
    mov byte [status],0
    mov ah,4dh
    int 21h
    mov [status+1],ax
    jmp .record
.exec_failed:
    mov byte [status],1
.record:
    mov dx,status_name
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,status
    mov cx,3
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    mov dx,result_name
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,result_text
    mov cx,result_end-result_text
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    mov ax,4c25h
    int 21h
fail:
    mov ax,4c61h
    int 21h
program db 'C:\SYS.COM',0
output db 'C:\SYSOUT.TXT',0
status_name db 'C:\SYSSTAT.BIN',0
result_name db 'C:\RESULT.TXT',0
result_text db 'DOS-MAP-OK',13,10
result_end:
status db 0,0,0
params dw 0,tail,0,5ch,0,6ch,0
tail db tail_end-tail-2
%ifdef SYSTEM_SOURCE
    db ' C:\SYSIN C:',13
%else
    db ' C:',13
%endif
tail_end:
align 16
    times 512 db 0
stack_top:
image_end:
