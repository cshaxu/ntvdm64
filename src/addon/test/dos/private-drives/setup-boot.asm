; Guest-side evidence for INIT95 lifetime and the subsequent original WIN.COM.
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
    mov dl,2
    mov ah,0eh
    int 21h
    mov dx,directory
    mov ah,3bh
    int 21h
    jc fail
    mov [parameters+4],cs
    mov [parameters+8],cs
    mov [parameters+12],cs
%ifdef SETVER_ONLY
    mov ah,30h
    int 21h
    mov [ordinary_version],ax
%endif
    mov ax,3306h
    int 21h
    mov [before_version],bx
    mov ax,3521h
    int 21h
    mov [before_vector],bx
    mov [before_vector+2],es
    mov dx,entry_evidence
    call write_record
%ifndef NO_INIT
    mov dx,initializer
    call execute
    mov [child_result],ax
    jc .record
    mov ah,4dh
    int 21h
    mov [child_result],ax
%endif
.record:
    mov ax,3306h
    int 21h
    mov [after_version],bx
    mov ax,3521h
    int 21h
    mov [after_vector],bx
    mov [after_vector+2],es
    mov dx,evidence
    call write_record
    jmp verify
write_record:
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,record
    mov cx,record_end-record
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    ret
verify:
    cmp word [child_result],0
    jne fail
    mov ax,[before_version]
    cmp ax,[after_version]
    jne fail
    mov ax,[before_vector]
    cmp ax,[after_vector]
    jne fail
    mov ax,[before_vector+2]
    cmp ax,[after_vector+2]
    jne fail
%ifdef SETVER_ONLY
    mov ax,4c00h
    int 21h
%endif
    mov dx,windows
    call execute
    jc fail
    mov ah,4dh
    int 21h
    mov ah,4ch
    int 21h
fail:
    mov ax,4c01h
    int 21h
execute:
    push cs
    pop es
    mov bx,parameters
    mov ax,4b00h
    int 21h
    push cs
    pop ds
    ret
directory db 'C:\WINDOWS',0
%ifdef SETVER_ONLY
%define DIRECT_INIT 1
%endif
%ifdef DIRECT_INIT
initializer db 'C:\WINDOWS\WININIT.EXE',0
%else
initializer db 'C:\WINDOWS\PATCH\INIT95.COM',0
%endif
windows db 'C:\WINDOWS\WIN.COM',0
evidence db 'C:\INITRET.BIN',0
entry_evidence db 'C:\INITBEG.BIN',0
parameters dw 0,tail,0,5ch,0,6ch,0
tail db 0,13
record db 'INI1'
before_version dw 0
before_vector dd 0
child_result dw 0
after_version dw 0
after_vector dd 0
%ifdef SETVER_ONLY
ordinary_version dw 0
%endif
record_end:
align 2
times 512 db 0
stack_top:
image_end:
