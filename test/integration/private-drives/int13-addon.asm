; Independent test-only DOS TSR. No host or original guest binary changes.
; INT2F D7A1/BX=134D returns ES:DI log, CX bytes, AX=4D13.
; Metadata-only variants provide a bounded read view. ENABLE_FAT_VDD delegates
; disk requests to the isolated directory-backed FATADD test VDD; its geometry,
; file view and admitted writes are owned by that backend.
bits 16
%ifdef FATADD_SYS
org 0
    dd 0ffffffffh
    dw 8000h                    ; character device, no DOS drive allocation
    dw strategy,device_interrupt
    db 'FATADD  '
request_pointer dd 0
strategy:
    mov [cs:request_pointer],bx
    mov [cs:request_pointer+2],es
    retf
device_interrupt:
    pushf
    pusha
    push ds
    push es
    push cs
    pop ds
    les bx,[request_pointer]
    mov word [es:bx+3],8103h      ; done + unsupported command
    cmp byte [es:bx+2],0
    jne .return
    call install
    les bx,[request_pointer]
    jc .failed
    mov word [es:bx+3],0100h
    mov word [es:bx+14],resident_end
    mov [es:bx+16],cs
    jmp .return
.failed:
    mov word [es:bx+3],810ch      ; initialization failed: retain no memory
    mov word [es:bx+14],0
    mov [es:bx+16],cs
.return:
    pop es
    pop ds
    popa
    popf
    retf
%else
org 100h
    jmp install
%endif
old13 dd 0
old2f dd 0
%ifdef ENABLE_FAT_VDD
old26 dd 0
old21_vdd dd 0
vdd_handle dw 0
vdd_request times 8 dw 0
vdd_name db 'FATADD.DLL',0
vdd_init db 'FatInit',0
vdd_dispatch db 'FatDispatch',0
%endif
%ifdef VIRTUAL_DOS_BOOT
old25 dd 0
%endif
log_data db 'I13A'
    dw 2,record_size
used dw 12
dropped dw 0
%ifdef ENABLE_FAT_VDD
records times 32*32 db 0
%else
records times 256*32 db 0
%endif
record_size equ 32
log_end:
%macro log_request 1
    pushf
    pusha
    push ds
    push es
    push cs
    pop ds
    mov bp,sp
    mov di,[used]
    cmp di,log_end-log_data-record_size
    ja %%overflow
    add di,log_data
    ; AX BX CX DX ES, caller IP CS FLAGS, SMSW, BDA ticks, reserved.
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
    mov ax,[ss:bp+22]
    mov [di+10],ax
    mov ax,[ss:bp+24]
    mov [di+12],ax
    mov ax,[ss:bp+26]
    mov [di+14],ax
    smsw ax
    mov [di+16],ax
    mov ax,40h
    mov es,ax
    mov ax,[es:6ch]
    mov [di+18],ax
    mov ax,[es:6eh]
    mov [di+20],ax
    mov word [di+22],%1
    mov ax,[ss:bp+2]
    mov [di+24],ax
%if %1 = 25h
    mov es,ax
    mov ax,[ss:bp+14]
    mov [di+26],ax
    mov word [di+28],0
    mov ax,[ss:bp+16]
    mov [di+30],ax
    cmp ax,0ffffh
    jne %%packet_done
    mov si,[ss:bp+12]
    mov ax,[es:si]
    mov [di+26],ax
    mov ax,[es:si+2]
    mov [di+28],ax
    mov ax,[es:si+4]
    mov [di+30],ax
%%packet_done:
%endif
    add word [used],record_size
    jmp %%logged
%%overflow:
    inc word [dropped]
%%logged:
    pop es
    pop ds
    popa
    popf
%endmacro
int13_handler:
%ifdef ENABLE_FAT_VDD
    ; Own every hard-disk request. Unknown disks fail in the backend, never chain.
    cmp dl,80h
    jb .chain
%else
    cmp dl,80h
    jne .chain
%endif
    log_request 13h
%ifdef ENABLE_FAT_VDD
    mov word [cs:vdd_request],13h
    call vdd_call
    retf 2
%endif
%ifdef VIRTUAL_BOOT_METADATA
    cmp ah,0
    je .success
    cmp ah,8
    je .geometry
    cmp ax,0201h
    jne .deny
    cmp cx,1
    jne .deny
    cmp dh,0
    je .mbr
    cmp dh,1
    jne .deny
    push si
    mov si,virtual_vbr
    jmp .copy
.mbr:
    push si
    mov si,virtual_mbr
.copy:
    cmp bx,0fe00h
    ja .bad_buffer
    push ds
    push di
    push cx
    pushf
    push cs
    pop ds
    mov di,bx
    mov cx,256
    cld
    rep movsw
    popf
    pop cx
    pop di
    pop ds
    pop si
.success:
    xor ah,ah
    clc
    retf 2
.bad_buffer:
    pop si
    jmp .deny
.geometry:
    mov cx,7f3fh
    mov dx,0f01h
    xor ax,ax
    clc
    retf 2
%else
    cmp ah,2
    jb .chain
    cmp ah,5
    jbe .deny
    cmp ah,0ah
    jb .chain
    cmp ah,0bh
    jbe .deny
    cmp ah,42h
    je .deny
    cmp ah,43h
    je .deny
%endif
.chain:
    jmp far [cs:old13]
.deny:
    mov ah,0aah
    stc
    retf 2
%ifdef VIRTUAL_DOS_BOOT
int25_handler:
%ifndef ENABLE_FAT_VDD
    cmp al,2
    jne .chain
%endif
    log_request 25h
%ifdef ENABLE_FAT_VDD
    mov word [cs:vdd_request],25h
    call vdd_call
    retf
%endif
    pusha
    push ds
    push es
    cmp cx,0ffffh
    je .packet
    cmp cx,1
    jne .fail
    test dx,dx
    jnz .fail
    push ds
    pop es
    mov di,bx
    jmp .copy
.packet:
    cmp word [bx],0
    jne .fail
    cmp word [bx+2],0
    jne .fail
    cmp word [bx+4],1
    jne .fail
    mov di,[bx+6]
    mov ax,[bx+8]
    mov es,ax
.copy:
    cmp di,0fe00h
    ja .fail
    push cs
    pop ds
    mov si,virtual_vbr
    mov cx,256
    pushf
    cld
    rep movsw
    popf
    pop es
    pop ds
    popa
    xor ax,ax
    clc
    retf
.fail:
    pop es
    pop ds
    popa
    mov ax,2
    stc
    retf
.chain:
    jmp far [cs:old25]
%endif
%ifdef ENABLE_FAT_VDD
%ifdef ENABLE_FILE_TRACE
int21_vdd_handler:
    pushf
    cmp ah,3dh
    je .observe
    cmp ah,4eh
    je .observe
    cmp ah,43h
    je .observe
    cmp ah,4bh
    je .observe
    cmp ah,6ch
    jne .chain
.observe:
    mov word [cs:vdd_request],21h
    call vdd_call
.chain:
    popf
    jmp far [cs:old21_vdd]
%endif
int26_handler:
    log_request 26h
    mov word [cs:vdd_request],26h
    call vdd_call
    retf
.chain:
    jmp far [cs:old26]
vdd_call:
    mov [cs:vdd_request+2],ax
    mov [cs:vdd_request+4],bx
    mov [cs:vdd_request+6],cx
    mov [cs:vdd_request+8],dx
    mov [cs:vdd_request+10],ds
    mov [cs:vdd_request+12],es
    push ds
    push si
    push cs
    pop ds
    mov si,vdd_request
    mov ax,[cs:vdd_handle]
    db 0c4h,0c4h,58h,2
    pop si
    pop ds
    mov ax,[cs:vdd_request+2]
    mov cx,[cs:vdd_request+6]
    mov dx,[cs:vdd_request+8]
    cmp word [cs:vdd_request+14],0
    jne .fail
    clc
    ret
.fail:
    stc
    ret
%endif
int2f_handler:
    cmp ax,0d7a1h
    jne .chain
    cmp bx,134dh
    jne .chain
    push cs
    pop es
    mov di,log_data
    mov cx,[cs:used]
    mov ax,4d13h
    iret
.chain:
    jmp far [cs:old2f]
%ifdef VIRTUAL_BOOT_METADATA
; Entire disk = 129024 sectors; partition begins at LBA63, length128961.
; FAT16 geometry descriptor only: clusters32169, FAT126 sectors each.
virtual_mbr:
    times 446 db 0
    db 80h,1,1,0,06h,15,63,127
    dd 63,128961
    times 48 db 0
    dw 0aa55h
virtual_vbr:
    db 0ebh,3ch,90h,'I13TEST '
    dw 512
    db 4
    dw 1
    db 2
    dw 512,0
    db 0f8h
    dw 126,63,16
    dd 63,128961
    db 80h,0,29h
    dd 013a10001h
    db 'TEST VOLUME','FAT16   '
    ; No boot implementation. These bytes are a metadata experiment only.
    times 510-($-virtual_vbr) db 0
    dw 0aa55h
%endif
resident_end:
install:
    mov ax,0d7a1h
    mov bx,134dh
    int 2fh
    cmp ax,4d13h
    je .already
%ifdef ENABLE_FAT_VDD
    push cs
    pop es
    mov si,vdd_name
    mov di,vdd_init
    mov bx,vdd_dispatch
    db 0c4h,0c4h,58h,0
    jc .failed
    mov [vdd_handle],ax
%endif
    mov ax,3513h
    int 21h
    mov [old13],bx
    mov [old13+2],es
    mov ax,352fh
    int 21h
    mov [old2f],bx
    mov [old2f+2],es
%ifdef VIRTUAL_DOS_BOOT
    mov ax,3525h
    int 21h
    mov [old25],bx
    mov [old25+2],es
    mov dx,int25_handler
    mov ax,2525h
    int 21h
%endif
%ifdef ENABLE_FAT_VDD
%ifdef ENABLE_FILE_TRACE
    mov ax,3521h
    int 21h
    mov [old21_vdd],bx
    mov [old21_vdd+2],es
    mov dx,int21_vdd_handler
    mov ax,2521h
    int 21h
%endif
    mov ax,3526h
    int 21h
    mov [old26],bx
    mov [old26+2],es
    mov dx,int26_handler
    mov ax,2526h
    int 21h
%endif
    mov dx,int13_handler
    mov ax,2513h
    int 21h
    mov dx,int2f_handler
    mov ax,252fh
    int 21h
%ifdef FATADD_SYS
    clc
    ret
%else
    mov dx,(resident_end-$$+100h+15)/16
    mov ax,3100h
    int 21h
%endif
.already:
%ifdef FATADD_SYS
    ; Reject a second device load rather than retaining an unused header.
    stc
    ret
%else
    mov ax,4c00h
    int 21h
%endif
%ifdef ENABLE_FAT_VDD
.failed:
%ifdef FATADD_SYS
    stc
    ret
%else
    mov ax,4c62h
    int 21h
%endif
%endif
