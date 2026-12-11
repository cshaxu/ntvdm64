; Independent EXEC observer of original SETUP; optional private-sector controls.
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
    mov dl,2
    mov ah,0eh
    int 21h
    mov dx,working_directory
    mov ah,3bh
    int 21h
    jc fail
%ifdef ENABLE_GUEST_INT21_TRACE
    ; Temporary parent-owned interrupt observer. Original vector is chained.
    mov ax,3521h
    int 21h
    mov [old21],bx
    mov [old21+2],es
    push cs
    pop es
    mov dx,trace21
    mov ax,2521h
    int 21h
%endif
%ifdef ENABLE_INT13_ADDON
    ; FATCMP95.SYS must have initialized during CONFIG.NT processing.
    mov ax,0d7a1h
    mov bx,134dh
    int 2fh
    cmp ax,4d13h
    jne fail
    push cs
    pop ds
    push cs
    pop es
    ; Unsupported extended DPB must fail so callers can query the standard DPB.
    push ds
    push cs
    pop es
    mov di,addon_buffer
    mov ax,0a5a5h               ; Caller storage need not be zero-initialized.
    mov cx,32
    cld
    rep stosw
    mov di,addon_buffer
    mov cx,63
    mov dx,3
    mov ax,7302h
    clc
    int 21h
    jnc fail
    cmp ax,1
    jne fail
    cmp word [addon_buffer],0a5a5h
    jne fail
    mov ah,32h
    mov dl,3
    int 21h
    test al,al
    jnz fail
    pop ds
    push cs
    pop es
    ; Real-mode control: unique failure and unchanged buffer, no disk write.
    mov bx,addon_buffer
    mov ax,0201h
    mov cx,1
    mov dx,80h
    int 13h
%ifdef VIRTUAL_BOOT_METADATA
    jc fail
    cmp word [addon_buffer+510],0aa55h
    jne fail
    cmp word [addon_buffer+446],0180h
    jne fail
    mov ax,0201h
    mov cx,1
    mov dx,0180h
    int 13h
    jc fail
    cmp word [addon_buffer+11],512
    jne fail
    cmp word [addon_buffer+28],63
    jne fail
%ifdef VIRTUAL_DOS_BOOT
    mov ax,2
    mov cx,1
    xor dx,dx
    int 25h
    pop dx
    jc fail
    cmp word [addon_buffer+11],512
    jne fail
%endif
%ifdef VERIFY_FAT_WRITES
    ; Persist a private VBR OEM-byte update, read back, restore and re-read.
    mov al,[addon_buffer+3]
    mov [saved_oem],al
    xor byte [addon_buffer+3],1
    mov ax,0301h
    mov cx,1
    mov dx,0180h
    int 13h
    jc fail
    mov byte [addon_buffer+3],0
    mov ax,0201h
    int 13h
    jc fail
    mov al,[saved_oem]
    xor al,1
    cmp [addon_buffer+3],al
    jne fail
    mov al,[saved_oem]
    mov [addon_buffer+3],al
    mov ax,0301h
    int 13h
    jc fail
    ; A geometry-changing write must fail, preserving the prior BPB.
    mov word [addon_buffer+11],1024
    mov ax,0301h
    int 13h
    jnc fail
    mov ax,0201h
    int 13h
    jc fail
    cmp word [addon_buffer+11],512
    jne fail
    mov al,[saved_oem]
    cmp [addon_buffer+3],al
    jne fail
%endif
    ; Missing sector must fail, leaving previous buffer untouched.
    mov ax,0201h
    mov cx,2
    mov dx,80h
    int 13h
    jnc fail
    cmp ah,0aah
    jne fail
    cmp word [addon_buffer+11],512
    jne fail
%else
    jnc fail
    cmp ah,0aah
    jne fail
    cmp word [addon_buffer],0a55ah
    jne fail
%endif
    call addon_dump
%endif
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
%ifdef ENABLE_INT13_ADDON
    call addon_dump
%endif
%ifdef ENABLE_GUEST_INT21_TRACE
    ; Restore before any logging calls. The guest's own bytes stay untouched.
    mov dx,[old21]
    mov ax,[old21+2]
    mov ds,ax
    mov ax,2521h
    int 21h
    push cs
    pop ds
    mov dx,trace_name
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,trace_data
    mov cx,[trace_used]
    mov ah,40h
    int 21h
    mov ah,3eh
    int 21h
%endif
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
%ifdef ENABLE_GUEST_INT21_TRACE
trace21:
    pushf
    pusha
    push es
    push ds
    push cs
    pop ds
    mov bp,sp
    mov di,[trace_used]
    cmp di,trace_capacity-86
    ja .full
    add di,trace_data
    ; Original AX,BX,CX,DX,DS,ES, caller IP,CS,FLAGS,SI,DI.
    mov ax,[ss:bp+18]
    mov [di],ax
    mov ax,[ss:bp+12]
    mov [di+2],ax
    mov ax,[ss:bp+16]
    mov [di+4],ax
    mov ax,[ss:bp+14]
    mov [di+6],ax
    mov ax,[ss:bp]
    mov [di+8],ax
    mov ax,[ss:bp+2]
    mov [di+10],ax
    mov ax,[ss:bp+22]
    mov [di+12],ax
    mov ax,[ss:bp+24]
    mov [di+14],ax
    mov ax,[ss:bp+26]
    mov [di+16],ax
    mov ax,[ss:bp+6]
    mov [di+18],ax
    mov ax,[ss:bp+4]
    mov [di+20],ax
    add word [trace_used],86
    mov ax,[ss:bp+18]
    cmp ah,3bh
    je .path
    cmp ah,3dh
    je .path
    cmp ah,4bh
    jne .full
.path:
    add di,22
    push cs
    pop es
    mov si,[ss:bp+14]
    mov ax,[ss:bp]
    mov ds,ax
    mov cx,64
    cld
.copy:
    lodsb
    stosb
    test al,al
    jz .full
    loop .copy
.full:
    pop ds
    pop es
    popa
    popf
    jmp far [cs:old21]
old21 dd 0
trace_used dw 0
trace_name db 'C:\INT21.BIN',0
trace_capacity equ 22000
trace_data times trace_capacity db 0
%endif
%ifdef ENABLE_INT13_ADDON
addon_dump:
    mov ax,0d7a1h
    mov bx,134dh
    int 2fh
    cmp ax,4d13h
    jne fail
    push es
    push di
    push cx
    mov dx,addon_log
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    pop cx
    pop dx
    pop ds
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    push cs
    pop ds
    push cs
    pop es
    ret
saved_oem db 0
addon_log db 'C:\INT13.BIN',0
addon_buffer dw 0a55ah
    times 510 db 0a5h
%endif
working_directory db 'C:\SETUPIN',0
%ifdef DIRECT_DOSSETUP
program db 'C:\SETUPIN\DOSSETUP.BIN',0
%else
program db 'C:\SETUPIN\SETUP.EXE',0
%endif
output db 'C:\SETUPOUT.TXT',0
status_name db 'C:\SETUPSTA.BIN',0
result_name db 'C:\RESULT.TXT',0
result_text db 'DOS-MAP-OK',13,10
result_end:
status db 0,0,0
params dw 0,tail,0,5ch,0,6ch,0
tail db tail_end-tail-2
%ifdef SETUP_SKIP_SCAN
    db " /IS",13
%else
    db 13
%endif
tail_end:
align 16
    times 512 db 0
stack_top:
image_end:
